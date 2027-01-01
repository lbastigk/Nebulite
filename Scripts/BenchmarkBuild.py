"""Isolated revision builds for BenchmarkComparison."""

import concurrent.futures
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import platform
import re
import shlex
import shutil
import subprocess
import tempfile


DRIVER = Path("src/Nebulite/Module/Domain/GlobalSpace/FeatureTest/Benchmark.cpp")
DRIVER_FILES = (DRIVER, Path("include/Nebulite/Module/Domain/GlobalSpace/FeatureTest/Benchmark.hpp"))
CONFIG_PATHS = ("CMakeLists.txt", "Tools/CMake", "src/External")


def git(root, *args):
    return subprocess.check_output(["git", "-C", str(root), *args], text=True).strip()


def resolve_commit(root, ref):
    return git(root, "rev-parse", "--verify", "--end-of-options", ref + "^{commit}")


def branch_divergence(root, main_ref="main", head=None):
    head = head or resolve_commit(root, "HEAD")
    main = resolve_commit(root, main_ref)
    bases = git(root, "merge-base", "--all", head, main).splitlines()
    if len(bases) != 1:
        raise ValueError(f"Expected a unique merge base between HEAD and {main_ref}, found {len(bases)}")
    return {"before": bases[0], "after": head, "main_ref": main_ref, "main_commit": main}


def snapshot_working_tree(root, head, excluded=()):
    """Freeze working files with a private index, without changing refs or stashing.

    The snapshot commit is deterministic and unreferenced. Generated campaign
    outputs are excluded so publishing results does not invalidate resume.
    """
    root = root.resolve()
    excluded_paths = []
    for path in excluded:
        path = Path(path).resolve()
        if path == root:
            raise ValueError("Campaign outputs cannot be the repository root")
        if path.is_relative_to(root):
            excluded_paths.append(path.relative_to(root).as_posix())
    with tempfile.TemporaryDirectory(prefix="nebulite-benchmark-index-") as temporary:
        environment = os.environ.copy()
        environment["GIT_INDEX_FILE"] = str(Path(temporary) / "index")
        command = ["git", "-c", "core.splitIndex=false", "-c", "commit.gpgsign=false", "-C", str(root)]

        def run(*args, input=None):
            return subprocess.check_output(
                [*command, *args],
                env=environment, input=input, text=True).strip()

        run("read-tree", head)
        ignored = set()
        if excluded_paths:
            result = subprocess.run([*command, "check-ignore", "--no-index", "-z", "--stdin"],
                                    env=environment, input="\0".join(excluded_paths) + "\0",
                                    text=True, stdout=subprocess.PIPE)
            if result.returncode not in (0, 1):
                raise subprocess.CalledProcessError(result.returncode, result.args, output=result.stdout)
            ignored = set(result.stdout.split("\0")) - {""}
        pathspecs = [".", *(f":(top,literal,exclude){path}" for path in excluded_paths if path not in ignored)]
        run("add", "--all", "--", *pathspecs)
        if ignored:
            # Restore tracked ignored outputs in the private index only; do not force-add ignored files.
            run("reset", "--quiet", head, "--", *(f":(top,literal){path}" for path in sorted(ignored)))
        for record in run("status", "--porcelain=v2", "--untracked-files=no").splitlines():
            if record.startswith(("1 ", "2 ")):
                submodule = record.split(" ", 3)[2]
                if submodule.startswith("S") and submodule[2:] != "..":
                    raise ValueError("Cannot snapshot uncommitted files inside a submodule; commit those files first")
        tree = run("write-tree")
        if tree == run("rev-parse", head + "^{tree}"):
            commit = head
        else:
            timestamp = run("show", "-s", "--format=%ct", head)
            for role in ("AUTHOR", "COMMITTER"):
                environment[f"GIT_{role}_NAME"] = "Nebulite benchmark snapshot"
                environment[f"GIT_{role}_EMAIL"] = "benchmark-snapshot@localhost"
                environment[f"GIT_{role}_DATE"] = f"@{timestamp} +0000"
            commit = run("commit-tree", tree, "-p", head, input=(
                "Snapshot current working tree for benchmarking\n\n"
                "Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>\n"))
    return {"head_commit": head, "tree": tree, "commit": commit}


def resolve_selection(root, before, after, benchmark_ref=None, main_ref="main", excluded=()):
    """Resolve both comparison sides and their shared workload source once."""
    head = resolve_commit(root, "HEAD")
    branch = None
    snapshot = None
    commits = {}

    def resolve(value):
        nonlocal branch, snapshot
        if value == "HEAD":
            return head
        if value == "branch-from-main":
            if branch is None:
                branch = branch_divergence(root, main_ref, head)
            return branch["before"]
        if value in ("current-state", "current state"):
            if snapshot is None:
                snapshot = snapshot_working_tree(root, head, excluded)
            return snapshot["commit"]
        if value not in commits:
            commits[value] = resolve_commit(root, value)
        return commits[value]

    resolved = {"before": resolve(before), "after": resolve(after)}
    resolved["benchmark"] = resolve(benchmark_ref) if benchmark_ref is not None else resolved["after"]
    return {"requested": {"before": before, "after": after, "benchmark": benchmark_ref},
            "resolved": resolved, "head_commit": head,
            "branch_divergence": branch, "working_tree": snapshot}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def compile_args(row):
    return list(row.get("arguments") or shlex.split(row["command"]))


def atomic_write(path, text):
    temporary = tempfile.NamedTemporaryFile(mode="w", dir=path.parent, prefix=path.name + ".", suffix=".tmp", delete=False)
    try:
        with temporary:
            temporary.write(text)
        Path(temporary.name).replace(path)
    finally:
        Path(temporary.name).unlink(missing_ok=True)


def run_logged(command, cwd, log):
    with log.open("w") as output:
        result = subprocess.run(command, cwd=cwd, stdout=output, stderr=subprocess.STDOUT)
    if result.returncode:
        raise RuntimeError(f"Command failed ({shlex.join(map(str, command))}); inspect {log}")


def compiler_version(build):
    matches = re.findall(r"^CMAKE_CXX_COMPILER:[^=]+=([^\n]+)", (build / "CMakeCache.txt").read_text(), re.MULTILINE)
    if len(matches) != 1:
        raise ValueError(f"Cannot identify the C++ compiler in {build}")
    return subprocess.check_output([matches[0], "--version"], text=True).splitlines()[0]


def template_compatible(root, source, build):
    required = ("compile_commands.json", "CMakeFiles/Nebulite.dir/link.txt",
                "CMakeFiles/Nebulite.dir/flags.make", "CMakeCache.txt")
    if not all((build / name).is_file() for name in required):
        return False
    cache = (build / "CMakeCache.txt").read_text()
    if f"CMAKE_HOME_DIRECTORY:INTERNAL={root}" not in cache or "CMAKE_BUILD_TYPE:STRING=Release" not in cache:
        return False
    if git(root, "status", "--porcelain", "--", *CONFIG_PATHS):
        return False
    if git(root, "ls-tree", "-r", "HEAD", "--", *CONFIG_PATHS) != git(source, "ls-tree", "-r", "HEAD", "--", *CONFIG_PATHS):
        return False
    rows = json.loads((build / "compile_commands.json").read_text())
    project_objects = set()
    for row in rows:
        if Path(row["file"]).is_relative_to(root / "src"):
            args = compile_args(row)
            project_objects.add(args[args.index("-o") + 1])
    for arg in shlex.split((build / "CMakeFiles/Nebulite.dir/link.txt").read_text()):
        if arg.endswith((".o", ".a")) and arg not in project_objects and not (build / arg).is_file():
            return False
    compiled = {Path(row["file"]).relative_to(root) for row in rows
                if Path(row["file"]).is_relative_to(root / "src")}
    selected = {path.relative_to(source) for path in (source / "src").rglob("*.cpp")}
    return compiled == selected


def overlay_driver(source, benchmark):
    """Copy the shared native driver and its header, which declares its members, into a revision."""
    overlay = {}
    for name in DRIVER_FILES:
        (source / name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(benchmark / name, source / name)
        overlay[str(name)] = digest(source / name)
    return overlay


def build_from_template(root, source, build, destination, jobs):
    rows = json.loads((build / "compile_commands.json").read_text())
    objects = destination / "objects"
    objects.mkdir(exist_ok=True)
    replacements = {}
    commands = []
    for row in rows:
        original = Path(row["file"])
        if not original.is_relative_to(root / "src"):
            continue
        relative = original.relative_to(root)
        actual = source / relative
        output = objects / relative.with_suffix(".cpp.o")
        output.parent.mkdir(parents=True, exist_ok=True)
        args = compile_args(row)
        replacements[args[args.index("-o") + 1]] = str(output)
        args[args.index("-o") + 1] = str(output)
        args = [str(actual) if arg == str(original) else
                arg.replace(str(root / "include"), str(source / "include")) for arg in args]
        commands.append((args, objects / (str(relative).replace("/", "_") + ".log")))

    def compile_unit(command):
        args, log = command
        run_logged(args, build, log)

    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        for _ in pool.map(compile_unit, commands):
            pass
    args = shlex.split((build / "CMakeFiles/Nebulite.dir/link.txt").read_text())
    args = [replacements.get(arg, str((build / arg).resolve()) if arg.endswith((".o", ".a")) else arg)
            for arg in args if not arg.startswith("-Wl,--dependency-file=")]
    binary = destination / "Nebulite"
    args[args.index("-o") + 1] = str(binary)
    dependencies = {arg: digest(Path(arg)) for arg in args if arg.endswith((".a", ".o"))
                    and not Path(arg).is_relative_to(objects)}
    run_logged(args, build, destination / "link.log")
    for command, _ in commands:
        Path(command[command.index("-o") + 1]).unlink()
    return binary, {"method": "matched release template; dependencies and external objects reused",
                    "compiler": compiler_version(build),
                    "flags": (build / "CMakeFiles/Nebulite.dir/flags.make").read_text(),
                    "compile_commands_sha256": digest(build / "compile_commands.json"),
                    "dependency_sha256": dependencies,
                    "project_compilation_units": len(commands)}


def build_with_cmake(source, destination, jobs):
    run_logged(["cmake", "--preset", "linux-release"], source, destination / "configure.log")
    run_logged(["cmake", "--build", "--preset", "linux-release", "--parallel", str(jobs)],
               source, destination / "build.log")
    binary = destination / "Nebulite"
    shutil.copy2(source / "bin/Nebulite", binary)
    build = source / "tmp/build_linux-release"
    return binary, {"method": "isolated native CMake linux-release build",
                    "compiler": compiler_version(build),
                    "flags": (build / "CMakeFiles/Nebulite.dir/flags.make").read_text(),
                    "compile_commands_sha256": digest(build / "compile_commands.json")}


def supplement_assets(root, benchmark, directory, saved=None):
    if saved is None:
        files = subprocess.check_output(
            ["git", "-C", str(root), "ls-files", "-z", "--others", "--ignored",
             "--exclude-standard", "--", "Resources"], text=True).split("\0")
        assets = {}
        for name in files:
            path = Path(name)
            if len(path.parts) < 3 or path.parts[1] not in ("Fonts", "Cursor", "Sprites", "Audio", "Editor"):
                continue
            if (benchmark / path).exists():
                continue
            destination = directory / "assets" / path
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / path, destination)
            assets[name] = digest(destination)
    else:
        assets = saved["sha256"]
    for name, checksum in assets.items():
        asset = directory / "assets" / name
        if digest(asset) != checksum:
            raise ValueError(f"Modified shared runtime asset: {asset}")
        destination = benchmark / name
        if not destination.exists():
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(asset, destination)
    if assets:
        print(f"Supplementing {len(assets)} ignored runtime assets from a frozen local snapshot.", flush=True)
    return {"source": "Benchmark-commit tracked resources plus frozen local ignored runtime assets.",
            "sha256": assets}


def owned_changes(path, allowed):
    records = subprocess.check_output(
        ["git", "-C", str(path), "status", "--porcelain", "-z", "--untracked-files=all"]).split(b"\0")
    changed = False
    for record in records:
        if not record:
            continue
        changed = True
        name = record[3:].decode()
        if record[:2] not in (b" M", b"??") or name not in allowed or digest(path / name) != allowed[name]:
            raise RuntimeError(f"Unexpected changes in temporary worktree; preserved {path}: {record!r}")
    return changed


@contextmanager
def revision_campaign(root, directory, refs, jobs, template, use_driver, resume=False, scripts=()):
    commits = {name: resolve_commit(root, ref) for name, ref in refs.items()}
    metadata_path = directory / "build-metadata.json"
    saved = json.loads(metadata_path.read_text()) if resume and metadata_path.exists() else None
    if saved and saved["commits"] != commits:
        raise ValueError("Cannot resume with different benchmark/before/after commits")
    worktrees = []
    paths = {}
    overlays = {}
    try:
        for name in ("benchmark",) if saved else ("benchmark", "before", "after"):
            path = directory / "worktrees" / name
            path.parent.mkdir(exist_ok=True)
            subprocess.run(["git", "-C", str(root), "worktree", "add", "--detach", str(path), commits[name]],
                           check=True, stdout=subprocess.DEVNULL)
            worktrees.append(path)
            paths[name] = path
        benchmark = paths["benchmark"]
        for script in scripts:
            if not (benchmark / "TaskFiles/Benchmarks" / script).is_file():
                raise ValueError(f"Benchmark script absent from {commits['benchmark']}: {script}")
        assets = supplement_assets(root, benchmark, directory, saved.get("assets") if saved else None)
        overlays[benchmark] = assets["sha256"]
        if saved:
            for binary in saved["executables"].values():
                if digest(Path(binary["path"])) != binary["sha256"]:
                    raise ValueError(f"Cannot resume with modified executable: {binary['path']}")
            saved["assets"] = assets
            atomic_write(metadata_path, json.dumps(saved, indent=2) + "\n")
            yield saved, benchmark
            return
        metadata = {"commits": commits, "assets": assets, "benchmark_commit": commits["benchmark"],
                    "baseline_commit": commits["before"], "current_commit": commits["after"],
                    "platform": platform.platform(), "builds": {}, "executables": {},
                    "baseline_instrumentation": (
                        "Benchmark.cpp and Benchmark.hpp from the benchmark commit are compiled into each application revision."
                        if use_driver else "Selected scripts do not require a shared native benchmark driver.")}
        if use_driver:
            metadata["driver_sha256"] = digest(benchmark / DRIVER)
        if use_driver:
            for revision in ("before", "after"):
                overlays[paths[revision]] = overlay_driver(paths[revision], benchmark)
        # Mixing build methods would skew the comparison, so the template is used for both or neither.
        use_template = all([template_compatible(root, paths[name], template) for name in ("before", "after")])
        for mode, revision in (("baseline", "before"), ("current", "after")):
            output = directory / "builds" / mode
            output.mkdir(parents=True, exist_ok=resume)
            source = paths[revision]
            print(f"Building {revision} {commits[revision]}...", flush=True)
            if use_template:
                binary, build_metadata = build_from_template(root, source, template, output, jobs)
            else:
                binary, build_metadata = build_with_cmake(source, output, jobs)
            metadata["builds"][mode] = build_metadata
            metadata["executables"][mode] = {"path": str(binary), "sha256": digest(binary)}
        metadata["compiler"] = "; ".join(f"{mode}: {build['compiler']}" for mode, build in metadata["builds"].items())
        before_dependencies = metadata["builds"]["baseline"].get("dependency_sha256")
        after_dependencies = metadata["builds"]["current"].get("dependency_sha256")
        if before_dependencies is not None and after_dependencies is not None and before_dependencies != after_dependencies:
            raise RuntimeError("Release-template dependencies changed between builds; comparison refused")
        atomic_write(metadata_path, json.dumps(metadata, indent=2) + "\n")
        yield metadata, benchmark
    finally:
        for path in reversed(worktrees):
            own_overlay = owned_changes(path, overlays.get(path, {}))
            command = ["git", "-C", str(root), "worktree", "remove"]
            if own_overlay:
                command.append("--force")
            subprocess.run([*command, str(path)], check=True)

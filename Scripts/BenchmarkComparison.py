#!/usr/bin/env python3
"""Build, run and report benchmark comparisons using the embedded TESTS registry.

--before and --after each accept a commit hash/ref, HEAD (the current branch tip),
branch-from-main (HEAD's merge base with main), or current-state (working files).
Defaults: --before branch-from-main --after current-state, all embedded tests,
three runs per revision.

Example:
  python Scripts/BenchmarkComparison.py --before HEAD --after current-state --scripts gravity_XL.nebs

Each Test defines engine commands to run before its script, a script path, a
group and a result regex. Workload settings, such as Gravity's object grid and
frame count, belong in those setup commands, not CLI options. Use named numeric
captures for metric names and an optional `label` capture for repeated named
cases. Declare units and any metrics
where higher is better. Every run also records Python perf_counter total time.

Scripts and native instrumentation come from --benchmark-commit; setup and result
definitions come from this analyzer. Tracked assets use that commit; ignored
runtime assets are frozen locally. Application revisions use their own headers.
current-state snapshots tracked changes and nonignored untracked files using a
private Git index, without stashing or changing your branch. Generated reports
and the results directory are excluded. Both sides share one frozen HEAD and
working-state snapshot. Scripts and native instrumentation default to --after;
--benchmark-commit independently overrides this shared workload source and
accepts the same selectors. Resume requires unchanged selectors and source state;
older sample formats require a fresh campaign.
"""

import argparse
from dataclasses import asdict, dataclass
from datetime import datetime, timezone
import hashlib
import json
import math
import os
from pathlib import Path
import re
import shlex
import shutil
import signal
import statistics
import subprocess
import sys
import threading
import time

if __package__:
    from .BenchmarkBuild import atomic_write, resolve_selection, revision_campaign
else:
    from BenchmarkBuild import atomic_write, resolve_selection, revision_campaign


ROOT = Path(__file__).resolve().parent.parent
BENCHMARKS = ROOT / "TaskFiles/Benchmarks"
NUMBER = r"[-+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?"
SCHEMA_VERSION = 3


@dataclass(frozen=True)
class Test:
    """An embedded workload definition; setup commands are Nebulite, not shell.

    Substitutions make unconditional historical defaults respect setup commands.
    They are checked exactly once and preserved in the workload manifest.
    """

    commands_to_run_before: str
    script: str
    group: str
    regex_for_result: str
    name: str = ""
    units: tuple[tuple[str, str], ...] = ()
    higher_is_better: tuple[str, ...] = ()
    substitutions: tuple[tuple[str, str], ...] = ()


TESTS = (
    Test("", "transformation.nebs", "transformation",
         r"Overall Benchmark:\s*Benchmark took\s+(?P<transformed_loop>" + NUMBER + r") seconds"
         r"|eval iterations:\s*(?P<nop_reference>" + NUMBER + r") seconds\):\s*Benchmark took\s+"
         r"(?P<adjusted_residual>" + NUMBER + r") seconds"
         r"|(?P<million_transformations_per_second>" + NUMBER + r") million transformations per second",
         units=(("transformed_loop", "s"), ("nop_reference", "s"), ("adjusted_residual", "s"),
                ("million_transformations_per_second", "Mtransformations/s")),
         higher_is_better=("million_transformations_per_second",)),
    Test("", "jsonCacheScaling.nebs", "json-cache",
         r"^json-cache,(?P<label>[^,\n]+,\d+,[^,\n]+),\d+,(?P<seconds>" + NUMBER + r")$",
         units=(("seconds", "s"),)),
    *(Test(f"set cacheFlush.settings.bucketCount {buckets}", "jsonFlushLargeScale.nebs", "json-flush",
           r"^(?P<label>Loop reference|Partial, clean dataset|Partial, target write|"
           r"Partial, unrelated dirty|Partial, mixed writes|Root, clean dataset):\s+"
           r"(?P<seconds>" + NUMBER + r")\s+",
           name=f"json-flush-{buckets * 256}", units=(("seconds", "s"),),
           substitutions=((r"^set cacheFlush.settings.bucketCount \d+$",
                           r"if $(leq({global:cacheFlush.settings.bucketCount},0)) \g<0>"),))
      for buckets in (4, 16, 64)),
    *(Test(f"set benchmark.N {size}", "map.nebs", "map",
           r"Benchmark took (?P<milliseconds>\d+) ms for N = \d+",
           name=f"map-{size}", units=(("milliseconds", "ms"),),
           substitutions=((r"^assign self:benchmark.N = \$i\(\d+\)$",
                           r"if $(leq({self:benchmark.N},0)) \g<0>"),))
      for size in (1000, 10000, 100000)),
    Test("", "largeArray.nebs", "large-array", r"Took (?P<seconds>" + NUMBER + r") seconds",
         units=(("seconds", "s"),)),
    Test("", "stringCompare.nebs", "strings",
         r"^(?P<label>equals|contains|startsWith|endsWith):\s*(?P<seconds>" + NUMBER + r") seconds",
         units=(("seconds", "s"),)),
    Test("", "stringCompareContainsStress.nebs", "strings",
         r"contains repeated characters:\s*(?P<seconds>" + NUMBER + r") seconds",
         units=(("seconds", "s"),)),
    Test("", "parsing.nebs", "parsing", r"Benchmark took\s+(?P<seconds>" + NUMBER + r") seconds",
         units=(("seconds", "s"),)),
    Test("", "segmentedStringView.nebs", "segmented",
         r"^(?P<label>.+) benchmark done\.\s*\nTook (?P<milliseconds>\d+)ms for \d+ iterations",
         units=(("milliseconds", "ms"),)),
    *(Test(f"set benchmark.size {size}", "fft.nebs", "fft",
           r"FFT of size \d+ computed\. Took (?P<native_fft>\d+) ms"
           r"|Pipeline FFT took (?P<pipeline_fft>\d+) ms for N=\d+",
           name=f"fft-{size}", units=(("native_fft", "ms"), ("pipeline_fft", "ms")),
           substitutions=((r"^assign self:benchmark.size = \$\(2\^24\)$",
                           r"if $(leq({self:benchmark.size},0)) \g<0>"),))
      for size in (4096, 65536)),
    Test("set settings.n 40\nset settings.frameCount 2000", "gravity_XL.nebs", "gravity-xl",
         r"Simulation done! Total runtime: (?P<simulation_runtime>" + NUMBER + r") Seconds\."
         r"|Average frame time: (?P<average_frame>" + NUMBER + r") seconds\.",
         units=(("simulation_runtime", "s"), ("average_frame", "s"))),
)
GROUPS = tuple(dict.fromkeys(test.group for test in TESTS))
SCRIPT_GROUPS = {test.script: test.group for test in TESTS}
NATIVE_SCRIPTS = {"jsonCacheScaling.nebs", "segmentedStringView.nebs", "fft.nebs"}


def selected_scripts(args):
    if args.scripts:
        return set(args.scripts)
    return {test.script for test in TESTS if test.group in args.only}


def configured_tests(args):
    selected = selected_scripts(args)
    return [test for test in TESTS if test.script in selected]


def test_definition(test):
    return json.loads(json.dumps(asdict(test)))


def extract_results(test, text):
    regex = re.compile(test.regex_for_result, re.MULTILINE)
    named = set(regex.groupindex) - {"label"}
    positional = [index for index in range(1, regex.groups + 1) if index not in regex.groupindex.values()]
    fields = named or {f"result_{index}" for index in positional}
    if not fields:
        raise ValueError(f"{test.script}: result regex must have numeric capture groups")
    declared_units = dict(test.units)
    if (set(declared_units) | set(test.higher_is_better)) - fields:
        raise ValueError(f"{test.script}: units/direction reference unknown regex fields")
    values = {}
    units = {}
    higher = []
    seen = set()
    for match in regex.finditer(text):
        captures = match.groupdict() if named else {
            **{f"result_{index}": match.group(index) for index in positional},
            "label": match.groupdict().get("label")}
        label = captures.pop("label", None)
        for field, raw in captures.items():
            if raw is None:
                continue
            value = float(raw)
            if not math.isfinite(value):
                raise ValueError(f"{test.script}: nonfinite result {field}={raw}")
            seen.add(field)
            metric = label if label and len(fields) == 1 else (
                f"{label} / {field}" if label else field)
            metric = metric.replace(",", " / ")
            base = metric
            occurrence = 2
            while metric in values:
                metric = f"{base} / occurrence {occurrence}"
                occurrence += 1
            values[metric] = value
            units[metric] = declared_units.get(field, "value")
            if field in test.higher_is_better:
                higher.append(metric)
    if seen != fields:
        raise ValueError(f"{test.script}: missing regex results: {', '.join(sorted(fields - seen))}")
    return values, units, higher


def make_fixtures(directory, args, benchmarks=BENCHMARKS):
    directory.mkdir(exist_ok=args.resume)
    fixtures = []
    for test in configured_tests(args):
        original = (benchmarks / test.script).read_text()
        script = original
        for pattern, replacement in test.substitutions:
            script, count = re.subn(pattern, replacement, script, flags=re.MULTILINE)
            if count != 1:
                raise ValueError(f"{test.script}: default substitution must match exactly once: {pattern}")
        name = test.name or Path(test.script).stem
        path = directory / (name + ".nebs")
        path.write_text(script)
        wrapper = directory / (name + "-call.nebs")
        wrapper.write_text(test.commands_to_run_before.rstrip() + "\n"
                           + "task " + json.dumps(str(path.resolve())) + "\n")
        fixtures.append({"name": name, "source": test.script, "group": test.group,
                         "path": str(wrapper), "script_path": str(path),
                         "sha256": hashlib.sha256(wrapper.read_bytes()).hexdigest(),
                         "script_sha256": hashlib.sha256(path.read_bytes()).hexdigest(),
                         "source_sha256": hashlib.sha256(original.encode()).hexdigest(),
                         "definition": test_definition(test),
                         "runs": args.script_runs.get(test.script, args.rounds)})
    names = [fixture["name"] for fixture in fixtures]
    if not names or len(names) != len(set(names)):
        raise ValueError("Embedded test names must be nonempty and unique")
    return fixtures


def summarize(baseline, current, higher_is_better=False, unit="value"):
    before = statistics.median(baseline)
    after = statistics.median(current)
    change = 100 * (after / before - 1) if before > 0 else None
    if unit == "ms" and min(before, after) < 10:
        change = None
        observation = "timer resolution"
    elif before <= 0:
        observation = "no positive baseline"
    elif min(current) <= max(baseline) and min(baseline) <= max(current):
        observation = "ranges overlap"
    elif (after > before) == higher_is_better:
        observation = "improved"
    else:
        observation = "regressed"
    return before, after, change, observation


def render_highlights(ranked):
    lines = ["", "Factor = how many times better or worse, so rates and durations rank alike. "
             "Only non-overlapping changes are ranked."]
    for title, observation in (("Biggest winners", "improved"), ("Biggest losers", "regressed")):
        rows = sorted((row for row in ranked if row[1] == observation), key=lambda row: row[0], reverse=True)[:5]
        lines.extend(["", f"## {title}", ""])
        if not rows:
            lines.append("None.")
            continue
        lines.extend(["| Test | Metric | Factor | Delta |", "|---|---|---:|---:|"])
        lines.extend(f"| {name} | {metric} | {factor:.2f}× | {change:+.1f}% |"
                     for factor, _, name, metric, change in rows)
    return lines


def render_report(data):
    lines = ["# Performance comparison", "", f"Started: {data['started']}.", "",
             "Each embedded test runs in a fresh headless process. Setup commands execute before "
             "the script call in that same process. Pair order alternates by round; processes "
             "never overlap. Sample ranges are descriptive, not confidence intervals.", "",
             "**Total elapsed** is measured by Python `time.perf_counter`, including process startup, "
             "setup commands, script execution and teardown, but excluding builds and result parsing. "
             "Script-reported durations and rates are separate metrics. Higher-is-better rates "
             "are marked explicitly; script baseline subtraction is not treated as isolated cost.", ""]
    if data.get("revision_selection"):
        selection = data["revision_selection"]
        for side in ("before", "after"):
            lines.append(f"**{side.capitalize()}**: `{selection['requested'][side]}` "
                         f"resolved to `{selection['resolved'][side]}`.")
        branch = selection["branch_divergence"]
        if branch:
            lines.append(f"Branch origin: merge base with `{branch['main_ref']}` "
                     f"(main snapshot `{branch['main_commit']}`), not its latest tip.")
        snapshot = selection["working_tree"]
        if snapshot:
            lines.extend(["", f"Working-state source: frozen working tree based on HEAD `{snapshot['head_commit']}` "
                          f"(tree `{snapshot['tree']}`). Includes tracked edits and nonignored untracked files, "
                          "excluding generated campaign outputs. The snapshot is not added to branch history."])
    metadata = data["metadata"]
    for key in ("benchmark_commit", "baseline_commit", "current_commit", "compiler", "driver_sha256"):
        if key in metadata:
            lines.append(f"- **{key}**: `{metadata[key]}`")
    for mode, binary in data["binaries"].items():
        lines.append(f"- **{mode} binary SHA-256**: `{binary['sha256']}`")
    if "baseline_instrumentation" in metadata:
        lines.extend(["", metadata["baseline_instrumentation"]])
    if "assets" in metadata:
        lines.extend(["", metadata["assets"]["source"]])
    for mode, build in metadata.get("builds", {}).items():
        flags = "\n".join(line for line in build["flags"].splitlines()
                          if line.startswith(("CXX_DEFINES =", "CXX_FLAGS =")))
        lines.extend(["", f"**{mode} build**: {build['method']}", "", "```text", flags, "```"])
    lines.extend(["", "## Embedded workloads", "",
                  "| Test | Script | Group | Runs per revision |", "|---|---|---|---:|"])
    for fixture in data["fixtures"]:
        lines.append(f"| {fixture['name']} | `{fixture['source']}` | {fixture['group']} | {fixture['runs']} |")
    complete = True
    ranked = []
    highlights_index = len(lines)
    for fixture in data["fixtures"]:
        lines.extend(["", f"## {fixture['name']}", "", "Setup commands:", "", "```text",
                      fixture["definition"]["commands_to_run_before"] or "(none)", "```", "",
                      "Result regex:", "", "```text", fixture["definition"]["regex_for_result"], "```", ""])
        samples = [sample for sample in data["samples"] if sample["fixture"] == fixture["name"]]
        by_mode = {mode: [sample for sample in samples if sample["mode"] == mode]
                   for mode in ("baseline", "current")}
        if any(len(values) != fixture["runs"] for values in by_mode.values()):
            complete = False
            lines.append("**Incomplete: see retained logs and samples.**")
            continue
        lines.extend(["Values: median [minimum, maximum]. Delta = (current / baseline - 1) * 100%.", "",
                      "| Metric | Unit | Better | Baseline | Current | Delta | Observation |",
                      "|---|---|---|---:|---:|---:|---|"])
        first = by_mode["baseline"][0]
        for metric, unit in first["units"].items():
            before = [sample["metrics"][metric] for sample in by_mode["baseline"]]
            after = [sample["metrics"][metric] for sample in by_mode["current"]]
            higher = metric in first["higher_is_better"]
            _, _, change, observation = summarize(before, after, higher, unit)
            cells = [f"{statistics.median(values):.6g} [{min(values):.6g}, {max(values):.6g}]"
                     for values in (before, after)]
            delta = f"{change:+.1f}%" if change is not None else "-"
            label = metric.replace("|", "\\|")
            if change is not None and change > -100 and observation in ("improved", "regressed"):
                ratio = 1 + change / 100
                ranked.append((max(ratio, 1 / ratio), observation, fixture["name"], label, change))
            lines.append(f"| {label} | {unit} | {'higher' if higher else 'lower'} | "
                         f"{cells[0]} | {cells[1]} | {delta} | {observation} |")
    lines[highlights_index:highlights_index] = render_highlights(ranked)
    lines.extend(["", f"Campaign status: **{'complete' if complete else 'incomplete'}**.", "",
                  "All runs require a zero exit status, no reported errors and all regex fields. "
                  "Metric names/units must match between revisions. Script assertions remain active. "
                  "Raw samples, definitions, setup wrappers, source hashes and logs: "
                  f"`{data['results_directory']}`.", "", "## Reproduction", "", "```bash", data["command"], "```",
                  "", "To start fresh, use a new results directory and omit `--resume`. "
                  "Resume verifies binaries, definitions, setup commands, source files and run counts.", ""])
    return "\n".join(lines)


def run_process(command, runtime_root, log_path, timeout):
    start = time.perf_counter()
    expired = threading.Event()
    with log_path.open("w") as log:
        with subprocess.Popen(command, cwd=runtime_root, stdout=log, stderr=subprocess.STDOUT,
                              start_new_session=True) as process:
            def terminate():
                if process.poll() is None:
                    try:
                        os.killpg(process.pid, signal.SIGKILL)
                    except ProcessLookupError:
                        return
                    expired.set()

            timer = threading.Timer(timeout, terminate)
            timer.daemon = True
            timer.start()
            try:
                process.wait()
            finally:
                timer.cancel()
                timer.join()
    elapsed = time.perf_counter() - start
    if expired.is_set():
        raise RuntimeError(f"Process exceeded {timeout}s; inspect {log_path}")
    if process.returncode != 0:
        raise RuntimeError(f"Process failed ({process.returncode}); inspect {log_path}")
    return elapsed


def run_campaign(args, directory, metadata, benchmarks, runtime_root):
    for executable in (args.baseline, args.current):
        if not executable.is_file() or not os.access(executable, os.X_OK):
            raise ValueError(f"Not an executable file: {executable}")
    time_tool = shutil.which("time")
    if time_tool is None:
        raise RuntimeError("GNU time is required for per-process CPU time and peak RSS")
    tests = {test.name or Path(test.script).stem: test for test in configured_tests(args)}
    data = {"schema_version": SCHEMA_VERSION, "started": datetime.now(timezone.utc).isoformat(),
            "rounds": args.rounds, "metadata": metadata, "revision_selection": args.revision_selection,
            "results_directory": str(directory), "samples": [],
            "binaries": {mode: {"path": str(path.resolve()), "sha256": hashlib.sha256(path.read_bytes()).hexdigest()}
                         for mode, path in (("baseline", args.baseline), ("current", args.current))}}
    if args.resume and (directory / "samples.json").exists():
        saved = json.loads((directory / "samples.json").read_text())
        if saved.get("schema_version") != SCHEMA_VERSION:
            raise ValueError("Cannot resume an incompatible sample format; start a new results directory")
        for key in ("rounds", "metadata", "revision_selection", "binaries"):
            if saved[key] != data[key]:
                raise ValueError(f"Cannot resume with changed {key}")
        if {fixture["name"] for fixture in saved["fixtures"]} != set(tests):
            raise ValueError("Cannot resume with different embedded tests")
        for fixture in saved["fixtures"]:
            test = tests[fixture["name"]]
            if fixture["definition"] != test_definition(test):
                raise ValueError(f"Cannot resume with changed setup/regex/definition: {fixture['name']}")
            if fixture["runs"] != args.script_runs.get(test.script, args.rounds):
                raise ValueError(f"Cannot resume with changed run count: {fixture['name']}")
            for path_key, hash_key in (("path", "sha256"), ("script_path", "script_sha256")):
                if hashlib.sha256(Path(fixture[path_key]).read_bytes()).hexdigest() != fixture[hash_key]:
                    raise ValueError(f"Modified workload: {fixture[path_key]}")
            if hashlib.sha256((benchmarks / test.script).read_bytes()).hexdigest() != fixture["source_sha256"]:
                raise ValueError(f"Changed script source: {test.script}")
        data = saved
    else:
        data["fixtures"] = make_fixtures(directory / "fixtures", args, benchmarks)
    data["command"] = shlex.join([sys.executable, *sys.argv])

    def save():
        atomic_write(directory / "samples.json", json.dumps(data, indent=2) + "\n")
        args.report.parent.mkdir(parents=True, exist_ok=True)
        atomic_write(args.report, render_report(data))

    save()
    for round_number in range(max(fixture["runs"] for fixture in data["fixtures"])):
        order = ("baseline", "current") if round_number % 2 == 0 else ("current", "baseline")
        for fixture in data["fixtures"]:
            if round_number >= fixture["runs"]:
                continue
            for mode in order:
                if any(sample["fixture"] == fixture["name"] and sample["mode"] == mode
                       and sample["round"] == round_number + 1 for sample in data["samples"]):
                    continue
                stem = f"{round_number + 1}-{fixture['name']}-{mode}"
                log_path = directory / (stem + ".log")
                resource_path = directory / (stem + ".resources")
                command = [time_tool, "-f", "%e %U %S %M", "-o", str(resource_path),
                           data["binaries"][mode]["path"], "--headless", "task", fixture["path"]]
                timestamp = datetime.now(timezone.utc).isoformat()
                elapsed = run_process(command, runtime_root, log_path, args.timeout)
                text = log_path.read_text()
                if re.search(r"(?im)^.*(?:\berror:|assertion failed|terminate called)", text):
                    raise RuntimeError(f"{stem} reported an error; inspect {log_path}")
                metrics, units, higher = extract_results(tests[fixture["name"]], text)
                if metrics.keys() & {"total elapsed", "peak RSS"}:
                    raise ValueError(f"{stem}: extracted result uses a reserved measurement name")
                resources = resource_path.read_text().split()
                if len(resources) != 4:
                    raise ValueError(f"Invalid GNU time measurements: {resource_path}")
                metrics["total elapsed"] = elapsed
                units["total elapsed"] = "s"
                metrics["peak RSS"] = int(resources[3]) / 1024
                units["peak RSS"] = "MiB"
                previous = [sample for sample in data["samples"] if sample["fixture"] == fixture["name"]]
                if previous and (metrics.keys() != previous[0]["metrics"].keys() or units != previous[0]["units"]):
                    raise ValueError(f"Result shape/units mismatch: {stem}")
                data["samples"].append({"fixture": fixture["name"], "mode": mode, "round": round_number + 1,
                                        "started": timestamp, "metrics": metrics, "units": units,
                                        "higher_is_better": higher, "command": command, "log": str(log_path),
                                        "total_elapsed_seconds": elapsed, "user_seconds": float(resources[1]),
                                        "system_seconds": float(resources[2])})
                save()
                print(f"{stem}: total elapsed {elapsed:.6f}s, {len(metrics) - 2} extracted results", flush=True)
    data.setdefault("finished", datetime.now(timezone.utc).isoformat())
    save()
    print(f"Report: {args.report}", flush=True)


def positive(value):
    number = int(value)
    if number <= 0:
        raise argparse.ArgumentTypeError("must be positive")
    return number


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    revision_help = "commit/ref, HEAD, branch-from-main, or current-state"
    parser.add_argument("--before", default="branch-from-main", metavar="REVISION", help=revision_help)
    parser.add_argument("--after", default="current-state", metavar="REVISION", help=revision_help)
    parser.add_argument("--benchmark-commit", metavar="REVISION",
                        help="shared scripts/native driver source; same selectors, defaults to --after")
    parser.add_argument("--main-ref", default="main", help="main reference for branch-from-main selectors")
    parser.add_argument("--build-dir", type=Path, default=ROOT / "tmp/build_linux-release")
    parser.add_argument("--jobs", type=positive, default=min(6, os.cpu_count() or 1))
    parser.add_argument("--runs", dest="rounds", metavar="COUNT", type=positive, default=3)
    parser.add_argument("--script-runs", action="append", default=[], metavar="SCRIPT=COUNT")
    selection = parser.add_mutually_exclusive_group()
    selection.add_argument("--scripts", nargs="+", help="select embedded tests by script filename")
    selection.add_argument("--only", nargs="+", choices=GROUPS, default=GROUPS)
    parser.add_argument("--timeout", type=positive, default=3600)
    parser.add_argument("--report", type=Path, default=ROOT / "tmp" / "performance-comparison.md")
    parser.add_argument("--results-dir", type=Path)
    parser.add_argument("--resume", action="store_true")
    args = parser.parse_args()
    if args.main_ref != "main" and "branch-from-main" not in (args.before, args.after, args.benchmark_commit):
        parser.error("--main-ref requires a branch-from-main revision selector")
    if args.resume and args.results_dir is None:
        parser.error("--resume requires --results-dir")
    if args.scripts:
        args.scripts = [Path(source).name for source in args.scripts]
        unknown = set(args.scripts) - SCRIPT_GROUPS.keys()
        if unknown:
            parser.error(f"No embedded tests for scripts: {', '.join(sorted(unknown))}")
    overrides = {}
    for override in args.script_runs:
        source, separator, count = override.partition("=")
        source = Path(source).name
        if not separator or source not in selected_scripts(args):
            parser.error(f"--script-runs must name a selected SCRIPT=COUNT: {override}")
        try:
            overrides[source] = positive(count)
        except (ValueError, argparse.ArgumentTypeError) as error:
            parser.error(f"Invalid run count: {override}: {error}")
    args.script_runs = overrides
    directory = (args.results_dir or ROOT / "tmp" /
                 ("benchmark-comparison-" + datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%f"))).resolve()
    if not args.resume:
        directory.mkdir(parents=True, exist_ok=False)
    args.revision_selection = resolve_selection(
        ROOT, args.before, args.after, args.benchmark_commit, args.main_ref, (directory, args.report))
    refs = args.revision_selection["resolved"]
    selected = selected_scripts(args)
    native = bool(selected & NATIVE_SCRIPTS)
    context = revision_campaign(ROOT, directory, refs, args.jobs, args.build_dir.resolve(), native, args.resume, selected)
    with context as (metadata, source_root):
        args.baseline = Path(metadata["executables"]["baseline"]["path"])
        args.current = Path(metadata["executables"]["current"]["path"])
        run_campaign(args, directory, metadata, source_root / "TaskFiles/Benchmarks", source_root)


if __name__ == "__main__":
    main()

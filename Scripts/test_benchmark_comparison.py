from argparse import Namespace
from contextlib import nullcontext, redirect_stderr
from dataclasses import replace
import io
import json
from pathlib import Path
import shutil
import tempfile
import unittest
from unittest.mock import patch

from Scripts.BenchmarkComparison import Test, extract_results, make_fixtures, render_report, summarize, test_definition
from Scripts import BenchmarkBuild, BenchmarkComparison


class BenchmarkComparisonTests(unittest.TestCase):
    @staticmethod
    def create_repository(root, files):
        root.mkdir()
        BenchmarkBuild.git(root, "init", "-q", "-b", "main")
        BenchmarkBuild.git(root, "config", "user.name", "Benchmark tests")
        BenchmarkBuild.git(root, "config", "user.email", "benchmark-test@localhost")
        BenchmarkBuild.git(root, "config", "commit.gpgsign", "false")
        BenchmarkBuild.git(root, "config", "core.splitIndex", "false")
        for name, text in files.items():
            path = root / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(text)
        BenchmarkBuild.git(root, "add", "--all")
        BenchmarkBuild.git(root, "-c", "core.hooksPath=/dev/null", "commit", "-q", "-m",
                           "Benchmark fixture\n\n"
                           "Co-authored-by: Copilot <223556219+Copilot@users.noreply.github.com>")
        return BenchmarkBuild.resolve_commit(root, "HEAD")

    def test_snapshot_includes_working_changes_without_touching_index_or_refs(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "repo"
            head = self.create_repository(root, {
                ".gitignore": "ignored/\n", "tracked.txt": "original", "deleted.txt": "delete",
                "renamed-from.txt": "rename", "executable.sh": "script", "report.md": "original report"})
            (root / "tracked.txt").write_text("staged")
            BenchmarkBuild.git(root, "add", "tracked.txt")
            (root / "tracked.txt").write_text("unstaged")
            (root / "deleted.txt").unlink()
            (root / "renamed-from.txt").rename(root / "renamed-to.txt")
            (root / "executable.sh").chmod(0o755)
            (root / "new.hpp").write_text("new header")
            (root / "ignored").mkdir()
            (root / "ignored/new.hpp").write_text("ignored header")
            (root / "report.md").write_text("generated report")
            results = root / "results"
            results.mkdir()
            (results / "samples.json").write_text("generated samples")
            index = (root / ".git/index").read_bytes()
            refs = BenchmarkBuild.git(root, "show-ref")
            snapshot = BenchmarkBuild.snapshot_working_tree(root, head, (results, root / "report.md"))
            self.assertEqual((root / ".git/index").read_bytes(), index)
            self.assertEqual(BenchmarkBuild.git(root, "show-ref"), refs)
            self.assertEqual(BenchmarkBuild.resolve_commit(root, "HEAD"), head)
            self.assertEqual(BenchmarkBuild.git(root, "show", f"{snapshot['commit']}:tracked.txt"), "unstaged")
            self.assertEqual(BenchmarkBuild.git(root, "show", f"{snapshot['commit']}:new.hpp"), "new header")
            self.assertEqual(BenchmarkBuild.git(root, "show", f"{snapshot['commit']}:report.md"), "original report")
            names = BenchmarkBuild.git(root, "ls-tree", "-r", "--name-only", snapshot["commit"]).splitlines()
            self.assertIn("renamed-to.txt", names)
            for name in ("deleted.txt", "renamed-from.txt", "ignored/new.hpp", "results/samples.json"):
                self.assertNotIn(name, names)
            self.assertTrue(BenchmarkBuild.git(root, "ls-tree", snapshot["commit"], "executable.sh").startswith("100755"))
            self.assertEqual((root / "tracked.txt").read_text(), "unstaged")
            self.assertFalse((root / "deleted.txt").exists())
            (root / "report.md").write_text("another generated report")
            self.assertEqual(BenchmarkBuild.snapshot_working_tree(root, head, (results, root / "report.md")), snapshot)
            self.assertEqual((root / ".git/index").read_bytes(), index)

    def test_clean_snapshot_reuses_head_and_excludes_untracked_outputs(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "repo"
            head = self.create_repository(root, {"source.cpp": "source"})
            report = root / "report.md"
            report.write_text("generated report")
            snapshot = BenchmarkBuild.snapshot_working_tree(root, head, (report,))
            self.assertEqual(snapshot["commit"], head)

    def test_snapshot_handles_results_inside_an_ignored_directory(self):
        for tracked_outputs in (False, True):
            with self.subTest(tracked_outputs=tracked_outputs), tempfile.TemporaryDirectory() as temporary:
                root = Path(temporary) / "repo"
                files = {".gitignore": "" if tracked_outputs else "tmp/\n", "source.cpp": "original"}
                if tracked_outputs:
                    files.update({"tmp/campaign/tracked.txt": "original output", "tmp/keep.cpp": "original"})
                head = self.create_repository(root, files)
                (root / ".gitignore").write_text("tmp/\n")
                (root / "source.cpp").write_text("working source")
                results = root / "tmp/campaign"
                results.mkdir(parents=True, exist_ok=True)
                (results / "samples.json").write_text("generated samples")
                report = root / "report.md"
                report.write_text("generated report")
                if tracked_outputs:
                    (results / "tracked.txt").unlink()
                    (root / "tmp/keep.cpp").write_text("working tracked source")
                index = (root / ".git/index").read_bytes()
                snapshot = BenchmarkBuild.snapshot_working_tree(root, head, (results, report))
                self.assertEqual((root / ".git/index").read_bytes(), index)
                self.assertEqual(BenchmarkBuild.resolve_commit(root, "HEAD"), head)
                self.assertEqual(BenchmarkBuild.git(root, "show", f"{snapshot['commit']}:source.cpp"), "working source")
                names = BenchmarkBuild.git(root, "ls-tree", "-r", "--name-only", snapshot["commit"]).splitlines()
                self.assertNotIn("tmp/campaign/samples.json", names)
                self.assertNotIn("report.md", names)
                if tracked_outputs:
                    self.assertEqual(BenchmarkBuild.git(root, "show", f"{snapshot['commit']}:tmp/campaign/tracked.txt"),
                                     "original output")
                    self.assertEqual(BenchmarkBuild.git(root, "show", f"{snapshot['commit']}:tmp/keep.cpp"),
                                     "working tracked source")
                    self.assertFalse((results / "tracked.txt").exists())

    def test_revision_selectors_work_on_either_side_and_share_frozen_state(self):
        root = Path("/repo")
        snapshot = {"head_commit": "tip", "tree": "tree", "commit": "working"}
        branch = {"before": "origin", "after": "tip", "main_ref": "origin/main", "main_commit": "main-tip"}
        cases = (
            ("branch-from-main", "current-state", None, ("origin", "working", "working")),
            ("HEAD", "current-state", None, ("tip", "working", "working")),
            ("current-state", "HEAD", None, ("working", "tip", "tip")),
            ("abc123", "branch-from-main", "HEAD", ("hash", "origin", "tip")),
            ("current-state", "current-state", None, ("working", "working", "working")),
            ("HEAD", "HEAD", "current state", ("tip", "tip", "working")),
            ("abc123", "abc123", None, ("hash", "hash", "hash")),
        )
        for before, after, benchmark, expected in cases:
            with self.subTest(before=before, after=after, benchmark=benchmark), \
                    patch.object(BenchmarkBuild, "resolve_commit",
                                 side_effect=lambda root, ref: {"HEAD": "tip", "abc123": "hash"}[ref]) as commits, \
                    patch.object(BenchmarkBuild, "branch_divergence", return_value=branch) as divergence, \
                    patch.object(BenchmarkBuild, "snapshot_working_tree", return_value=snapshot) as freeze:
                selection = BenchmarkBuild.resolve_selection(root, before, after, benchmark, "origin/main", (root / "output",))
                self.assertEqual(tuple(selection["resolved"][side] for side in ("before", "after", "benchmark")), expected)
                self.assertEqual(sum(call.args[1] == "HEAD" for call in commits.call_args_list), 1)
                self.assertLessEqual(freeze.call_count, 1)
                self.assertLessEqual(divergence.call_count, 1)
                if "working" in expected:
                    freeze.assert_called_once_with(root, "tip", (root / "output",))
                if "origin" in expected:
                    divergence.assert_called_once_with(root, "origin/main", "tip")
                if before == "abc123":
                    self.assertEqual(sum(call.args[1] == "abc123" for call in commits.call_args_list), 1)

    def test_campaign_never_mixes_build_methods(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            root = directory / "repo"
            head = self.create_repository(root, {"tracked.txt": "content"})
            output = directory / "output"
            output.mkdir()

            def build(source, destination, jobs):
                binary = destination / "Nebulite"
                binary.write_text("compiled")
                return binary, {"compiler": "test compiler"}

            with patch.object(BenchmarkBuild, "template_compatible", side_effect=[False, True]), \
                    patch.object(BenchmarkBuild, "build_from_template") as template_build, \
                    patch.object(BenchmarkBuild, "build_with_cmake", side_effect=build) as native_build, \
                    patch("builtins.print"), \
                    BenchmarkBuild.revision_campaign(root, output, {name: head for name in ("benchmark", "before", "after")},
                                                     1, root / "build", False):
                pass
            template_build.assert_not_called()
            self.assertEqual(native_build.call_count, 2)

    @unittest.skipUnless(all(shutil.which(tool) for tool in ("git", "cmake", "g++", "time")),
                         "requires the existing native build tools and GNU time")
    def test_branch_mode_builds_current_state_and_resumes_only_matching_snapshots(self):
        with tempfile.TemporaryDirectory() as temporary:
            directory = Path(temporary)
            root = directory / "repo"
            head = self.create_repository(root, {
                ".gitignore": "bin/\ntmp/\n",
                "CMakeLists.txt": 'cmake_minimum_required(VERSION 3.16)\n'
                                  'project(BenchmarkSnapshot LANGUAGES CXX)\n'
                                  'set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")\n'
                                  'add_executable(Nebulite src/main.cpp)\n',
                "CMakePresets.json": json.dumps({
                    "version": 3, "configurePresets": [{
                        "name": "linux-release", "generator": "Unix Makefiles",
                        "binaryDir": "${sourceDir}/tmp/build_linux-release",
                        "cacheVariables": {"CMAKE_BUILD_TYPE": "Release", "CMAKE_EXPORT_COMPILE_COMMANDS": True}}],
                    "buildPresets": [{"name": "linux-release", "configurePreset": "linux-release"}]}),
                "src/main.cpp": '#include <iostream>\nint main() { std::cout << "rate 1\\n"; }\n',
                "TaskFiles/Benchmarks/custom.nebs": "echo custom benchmark\n"})
            source = '#include <iostream>\n#include "extra.hpp"\n' \
                     'int main() { std::cout << "rate " << extra << "\\n"; }\n'
            (root / "src/main.cpp").write_text(source)
            header = root / "src/extra.hpp"
            header.write_text("constexpr int extra = 8;\n")
            index = (root / ".git/index").read_bytes()
            test = Test("", "custom.nebs", "custom", r"rate (?P<rate>\d+)",
                        units=(("rate", "items/s"),), higher_is_better=("rate",))
            results = root / "tmp/results"
            arguments = ["analyzer", "--before", "branch-from-main", "--after", "current-state",
                         "--scripts", "custom.nebs", "--runs", "1",
                         "--jobs", "1", "--results-dir", str(results), "--report", str(directory / "report.md")]
            with patch.object(BenchmarkComparison, "ROOT", root), \
                    patch.object(BenchmarkComparison, "TESTS", (test,)), \
                    patch.object(BenchmarkComparison, "GROUPS", ("custom",)), \
                    patch.object(BenchmarkComparison, "SCRIPT_GROUPS", {"custom.nebs": "custom"}), \
                    patch("sys.argv", arguments), patch("builtins.print"):
                BenchmarkComparison.main()
                data = json.loads((results / "samples.json").read_text())
                self.assertEqual({sample["mode"]: sample["metrics"]["rate"] for sample in data["samples"]},
                                 {"baseline": 1, "current": 8})
                self.assertEqual(data["metadata"]["baseline_commit"], head)
                self.assertNotEqual(data["metadata"]["current_commit"], head)
                self.assertEqual(data["metadata"]["benchmark_commit"], data["metadata"]["current_commit"])
                self.assertEqual(data["revision_selection"]["requested"]["after"], "current-state")
                self.assertIn("frozen working tree", (directory / "report.md").read_text())
                self.assertEqual((root / ".git/index").read_bytes(), index)
                with patch("sys.argv", [*arguments, "--resume"]):
                    BenchmarkComparison.main()
                    self.assertEqual(len(json.loads((results / "samples.json").read_text())["samples"]), 2)
                    header.write_text("constexpr int extra = 9;\n")
                    with self.assertRaisesRegex(ValueError, "different benchmark/before/after commits"):
                        BenchmarkComparison.main()
            self.assertEqual(BenchmarkBuild.resolve_commit(root, "HEAD"), head)
            self.assertEqual((root / "src/main.cpp").read_text(), source)
            self.assertEqual((root / ".git/index").read_bytes(), index)
            self.assertEqual(BenchmarkBuild.git(root, "worktree", "list", "--porcelain").count("worktree "), 1)

    def test_no_arguments_compare_branch_and_run_all_tests_three_times(self):
        branch = {"before": "base", "after": "head", "main_ref": "main", "main_commit": "main-tip"}
        snapshot = {"head_commit": "head", "tree": "working-tree", "commit": "working-snapshot"}
        metadata = {"executables": {"baseline": {"path": "/before"}, "current": {"path": "/after"}}}
        with tempfile.TemporaryDirectory() as temporary, \
                patch("sys.argv", ["analyzer"]), \
                patch.object(BenchmarkComparison, "ROOT", Path(temporary)), \
                patch.object(BenchmarkBuild, "resolve_commit", return_value="head"), \
                patch.object(BenchmarkBuild, "branch_divergence", return_value=branch) as resolve, \
                patch.object(BenchmarkBuild, "snapshot_working_tree", return_value=snapshot) as freeze, \
                patch.object(BenchmarkComparison, "revision_campaign", return_value=nullcontext(
                    (metadata, Path(temporary)))) as campaign, \
                patch.object(BenchmarkComparison, "run_campaign") as run:
            BenchmarkComparison.main()
            resolve.assert_called_once_with(Path(temporary), "main", "head")
            freeze.assert_called_once()
            self.assertEqual(freeze.call_args.args[:2], (Path(temporary), "head"))
            self.assertEqual(campaign.call_args.args[2], {
                "benchmark": "working-snapshot", "before": "base", "after": "working-snapshot"})
            self.assertEqual(campaign.call_args.args[7], set(BenchmarkComparison.SCRIPT_GROUPS))
            args = run.call_args.args[0]
            self.assertEqual(args.rounds, 3)
            tests = BenchmarkComparison.configured_tests(args)
            self.assertEqual(tests, list(BenchmarkComparison.TESTS))
            self.assertTrue(all(args.script_runs.get(test.script, args.rounds) == 3 for test in tests))

    def test_branch_mode_uses_merge_base_not_main_tip(self):
        with patch.object(BenchmarkBuild, "resolve_commit", side_effect=["head-sha", "main-tip"]), \
                patch.object(BenchmarkBuild, "git", return_value="branch-base") as git:
            result = BenchmarkBuild.branch_divergence(Path("/repo"), "origin/main")
        self.assertEqual(result, {"before": "branch-base", "after": "head-sha",
                                  "main_ref": "origin/main", "main_commit": "main-tip"})
        git.assert_called_once_with(Path("/repo"), "merge-base", "--all", "head-sha", "main-tip")

    def test_branch_mode_rejects_ambiguous_merge_bases(self):
        with patch.object(BenchmarkBuild, "resolve_commit", side_effect=["head", "main"]), \
                patch.object(BenchmarkBuild, "git", return_value="base-one\nbase-two"):
            with self.assertRaisesRegex(ValueError, "unique merge base"):
                BenchmarkBuild.branch_divergence(Path("/repo"))

    def test_branch_cli_preserves_explicit_benchmark_commit(self):
        branch = {"before": "base", "after": "head", "main_ref": "main", "main_commit": "main-tip"}
        snapshot = {"head_commit": "head", "tree": "working-tree", "commit": "working-snapshot"}
        metadata = {"executables": {"baseline": {"path": "/before"}, "current": {"path": "/after"}}}
        with tempfile.TemporaryDirectory() as temporary, \
                patch("sys.argv", ["analyzer", "--before", "branch-from-main", "--after", "current-state",
                                   "--scripts", "fft.nebs",
                                   "--runs", "2", "--benchmark-commit", "fixtures",
                                   "--results-dir", str(Path(temporary) / "results")]), \
                patch.object(BenchmarkBuild, "resolve_commit", side_effect=lambda root, ref: "head" if ref == "HEAD" else ref), \
                patch.object(BenchmarkBuild, "branch_divergence", return_value=branch), \
                patch.object(BenchmarkBuild, "snapshot_working_tree", return_value=snapshot), \
                patch.object(BenchmarkComparison, "revision_campaign", return_value=nullcontext(
                    (metadata, BenchmarkComparison.ROOT))) as campaign, \
                patch.object(BenchmarkComparison, "run_campaign") as run:
            BenchmarkComparison.main()
            self.assertEqual(campaign.call_args.args[2], {
                "benchmark": "fixtures", "before": "base", "after": "working-snapshot"})
            self.assertEqual(run.call_args.args[0].revision_selection["branch_divergence"], branch)
            self.assertEqual(run.call_args.args[0].rounds, 2)

    def test_explicit_commit_mode_does_not_snapshot_working_files(self):
        metadata = {"executables": {"baseline": {"path": "/before"}, "current": {"path": "/after"}}}
        with tempfile.TemporaryDirectory() as temporary, \
                patch("sys.argv", ["analyzer", "--before", "before", "--after", "after",
                                   "--benchmark-commit", "fixtures", "--scripts", "fft.nebs",
                                   "--results-dir", str(Path(temporary) / "results")]), \
                patch.object(BenchmarkBuild, "resolve_commit", side_effect=lambda root, ref: ref), \
                patch.object(BenchmarkBuild, "snapshot_working_tree") as freeze, \
                patch.object(BenchmarkComparison, "revision_campaign", return_value=nullcontext(
                    (metadata, Path(temporary)))) as campaign, \
                patch.object(BenchmarkComparison, "run_campaign"):
            BenchmarkComparison.main()
            freeze.assert_not_called()
            self.assertEqual(campaign.call_args.args[2], {
                "benchmark": "fixtures", "before": "before", "after": "after"})

    def test_main_ref_requires_a_branch_origin_selector(self):
        with patch("sys.argv", ["analyzer", "--before", "HEAD", "--after", "HEAD", "--main-ref", "origin/main"]), \
                redirect_stderr(io.StringIO()), \
                patch.object(BenchmarkComparison, "resolve_selection") as resolve:
            with self.assertRaises(SystemExit) as error:
                BenchmarkComparison.main()
        self.assertEqual(error.exception.code, 2)
        resolve.assert_not_called()

    def test_cli_rejects_removed_workload_options_and_rounds_alias(self):
        for option in ("--gravity-size", "--gravity-frames", "--rounds",
                       "--branch-from-main", "--baseline", "--current", "--metadata"):
            with self.subTest(option=option), \
                    patch("sys.argv", ["analyzer", option, "4"]), \
                    redirect_stderr(io.StringIO()) as stderr, \
                    patch.object(BenchmarkComparison, "resolve_selection") as resolve:
                with self.assertRaises(SystemExit) as error:
                    BenchmarkComparison.main()
                self.assertEqual(error.exception.code, 2)
                self.assertIn("unrecognized arguments", stderr.getvalue())
                resolve.assert_not_called()

    def test_regex_extracts_multiple_results_with_units_and_direction(self):
        test = Test("", "custom.nebs", "custom", r"time (?P<seconds>[\d.]+)|rate (?P<tps>[\d.]+)",
                    units=(("seconds", "s"), ("tps", "transformations/s")), higher_is_better=("tps",))
        metrics, units, higher = extract_results(test, "time 1.25\nrate 1500")
        self.assertEqual(metrics, {"seconds": 1.25, "tps": 1500})
        self.assertEqual(units, {"seconds": "s", "tps": "transformations/s"})
        self.assertEqual(higher, ["tps"])
        self.assertEqual(summarize([1000], [1500], True, "transformations/s")[3], "improved")

    def test_regex_requires_all_fields_and_rejects_nonfinite_results(self):
        test = Test("", "custom.nebs", "custom", r"time (?P<seconds>[\d.]+)|rate (?P<tps>[\d.]+)")
        with self.assertRaisesRegex(ValueError, "missing regex results: tps"):
            extract_results(test, "time 1.25")
        with self.assertRaisesRegex(ValueError, "nonfinite"):
            extract_results(Test("", "custom.nebs", "custom", r"rate (?P<tps>\S+)"), "rate nan")

    def test_repeated_labeled_results_are_not_discarded(self):
        test = Test("", "custom.nebs", "custom", r"(?P<label>case): (?P<seconds>[\d.]+)",
                    units=(("seconds", "s"),))
        metrics, units, _ = extract_results(test, "case: 1.5\ncase: 2.5")
        self.assertEqual(metrics, {"case": 1.5, "case / occurrence 2": 2.5})
        self.assertEqual(set(units.values()), {"s"})

    def test_unnamed_numeric_regex_captures_are_supported(self):
        metrics, units, _ = extract_results(
            Test("", "custom.nebs", "custom", r"Elapsed: ([\d.]+)", units=(("result_1", "s"),)), "Elapsed: 0.25")
        self.assertEqual(metrics, {"result_1": 0.25})
        self.assertEqual(units, {"result_1": "s"})
        metrics, _, _ = extract_results(
            Test("", "custom.nebs", "custom", r"(?P<label>Elapsed): ([\d.]+)"), "Elapsed: 0.25")
        self.assertEqual(metrics, {"Elapsed": 0.25})

    def test_selected_scripts_do_not_require_unselected_files(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source"
            source.mkdir()
            (source / "stringCompare.nebs").write_text("echo Selected commit fixture\n")
            args = Namespace(scripts=["stringCompare.nebs"], only=("strings",), rounds=1,
                             script_runs={"stringCompare.nebs": 2}, resume=False)
            fixtures = make_fixtures(root / "fixtures", args, source)
            self.assertEqual(len(fixtures), 1)
            self.assertEqual(fixtures[0]["runs"], 2)
            self.assertEqual(Path(fixtures[0]["script_path"]).read_text(), "echo Selected commit fixture\n")
            self.assertIn("task ", Path(fixtures[0]["path"]).read_text())

    def test_setup_commands_run_before_task_and_defaults_respect_them(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source"
            source.mkdir()
            (source / "map.nebs").write_text("assign self:benchmark.N = $i(1000000)\n")
            args = Namespace(scripts=["map.nebs"], only=("map",), rounds=1, script_runs={},
                             resume=False)
            fixtures = make_fixtures(root / "fixtures", args, source)
            self.assertEqual(len(fixtures), 3)
            wrapper = Path(fixtures[0]["path"]).read_text()
            self.assertTrue(wrapper.startswith("set benchmark.N 1000\ntask "))
            self.assertIn("if $(leq({self:benchmark.N},0)) assign",
                          Path(fixtures[0]["script_path"]).read_text())

    def test_report_completeness_uses_per_script_run_counts(self):
        definition = Test("", "map.nebs", "map", r"(?P<milliseconds>\d+)")
        data = {"started": "now", "rounds": 3, "metadata": {},
                "results_directory": "results", "command": "runner", "binaries": {},
                "fixtures": [{"name": "map", "group": "map", "source": "map.nebs",
                              "definition": test_definition(definition), "runs": 1}],
                "samples": [{"fixture": "map", "mode": mode,
                             "metrics": {"milliseconds": 1, "tps": 1 if mode == "baseline" else 2},
                             "units": {"milliseconds": "ms", "tps": "Mtransformations/s"},
                             "higher_is_better": ["tps"]}
                            for mode in ("baseline", "current")]}
        report = render_report(data)
        self.assertIn("Campaign status: **complete**", report)
        self.assertIn("map.nebs` | map | 1 |", report)
        self.assertIn("| tps | Mtransformations/s | higher |", report)
        self.assertIn("+100.0% | improved", report)

    def test_report_ranks_top_five_winners_and_losers_by_direction_adjusted_factor(self):
        definition = Test("", "map.nebs", "map", r"(?P<seconds>\d+)")
        values = {f"time{index}": (100, 100 - index * 10) for index in range(1, 7)}
        values.update({"rate": (1, 4), "slower": (10, 30), "noise": (10, 10)})
        data = {"started": "now", "metadata": {}, "results_directory": "results", "command": "runner",
                "binaries": {},
                "fixtures": [{"name": "map", "group": "map", "source": "map.nebs",
                              "definition": test_definition(definition), "runs": 1}],
                "samples": [{"fixture": "map", "mode": mode,
                             "metrics": {name: pair[index] for name, pair in values.items()},
                             "units": {name: "s" for name in values}, "higher_is_better": ["rate"]}
                            for index, mode in enumerate(("baseline", "current"))]}
        report = render_report(data)
        winners = report.split("## Biggest winners")[1].split("## Biggest losers")[0]
        losers = report.split("## Biggest losers")[1].split("## map")[0]
        self.assertEqual([line.split("|")[2].strip() for line in winners.splitlines()[4:] if line],
                         ["rate", "time6", "time5", "time4", "time3"])
        self.assertIn("| map | slower | 3.00× | +200.0% |", losers)
        self.assertNotIn("noise", winners + losers)

    def test_total_elapsed_uses_python_clock_without_polling_wait(self):
        with tempfile.TemporaryDirectory() as temporary, \
                patch.object(BenchmarkComparison.time, "perf_counter", side_effect=[10, 10.123456]), \
                patch.object(BenchmarkComparison.subprocess, "Popen") as popen, \
                patch.object(BenchmarkComparison.threading, "Timer") as timer:
            process = popen.return_value.__enter__.return_value
            process.returncode = 0
            elapsed = BenchmarkComparison.run_process(["binary"], Path(temporary), Path(temporary) / "run.log", 10)
            self.assertAlmostEqual(elapsed, 0.123456)
            process.wait.assert_called_once_with()
            timer.return_value.cancel.assert_called_once_with()

    def test_timeout_kills_only_the_benchmark_process_group(self):
        with tempfile.TemporaryDirectory() as temporary, \
                patch.object(BenchmarkComparison.subprocess, "Popen") as popen, \
                patch.object(BenchmarkComparison.threading, "Timer") as timer, \
                patch.object(BenchmarkComparison.os, "killpg") as kill:
            process = popen.return_value.__enter__.return_value
            process.pid = 1234
            process.poll.return_value = None
            process.returncode = -9
            timer.return_value.start.side_effect = lambda: timer.call_args.args[1]()
            with self.assertRaisesRegex(RuntimeError, "exceeded"):
                BenchmarkComparison.run_process(["binary"], Path(temporary), Path(temporary) / "run.log", 10)
            kill.assert_called_once_with(1234, BenchmarkComparison.signal.SIGKILL)

    def test_campaign_records_python_time_and_rejects_changed_resume_definitions(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "source"
            source.mkdir()
            (source / "custom.nebs").write_text("echo rate 2.5\n")
            executable = root / "binary"
            executable.write_text("test binary")
            executable.chmod(0o700)
            results = root / "results"
            results.mkdir()
            args = Namespace(baseline=executable, current=executable, scripts=["custom.nebs"],
                             only=("custom",), rounds=1, script_runs={}, timeout=5, resume=False,
                             revision_selection=None,
                             report=root / "report.md")
            test = Test("set custom.n 10", "custom.nebs", "custom", r"rate (?P<tps>[\d.]+)",
                        units=(("tps", "transformations/s"),), higher_is_better=("tps",))

            def run(command, cwd, log, timeout):
                Path(command[command.index("-o") + 1]).write_text("999.0 0.0 0.0 1024\n")
                log.write_text("rate 2.5\n")
                return 0.123456

            with patch.object(BenchmarkComparison, "TESTS", (test,)), \
                    patch.object(BenchmarkComparison, "run_process", side_effect=run), patch("builtins.print"):
                BenchmarkComparison.run_campaign(args, results, {}, source, root)
                samples = json.loads((results / "samples.json").read_text())["samples"]
                self.assertEqual(len(samples), 2)
                self.assertTrue(all(sample["metrics"]["total elapsed"] == 0.123456 for sample in samples))
                self.assertIn("| total elapsed | s |", args.report.read_text())
                args.resume = True
                for changed in (replace(test, commands_to_run_before="set custom.n 20"),
                                replace(test, regex_for_result=r"rate (?P<tps>\d+)")):
                    with patch.object(BenchmarkComparison, "TESTS", (changed,)):
                        with self.assertRaisesRegex(ValueError, "changed setup/regex/definition"):
                            BenchmarkComparison.run_campaign(args, results, {}, source, root)
                saved = json.loads((results / "samples.json").read_text())
                saved["schema_version"] = 1
                (results / "samples.json").write_text(json.dumps(saved))
                with self.assertRaisesRegex(ValueError, "incompatible sample format"):
                    BenchmarkComparison.run_campaign(args, results, {}, source, root)

    def test_template_compiles_revision_sources_against_revision_headers(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "root"
            source = Path(temporary) / "before"
            build = root / "build"
            output = Path(temporary) / "output"
            target = build / "CMakeFiles/Nebulite.dir"
            target.mkdir(parents=True)
            output.mkdir()
            original = root / BenchmarkBuild.DRIVER
            row = {"file": str(original), "arguments": [
                "g++", "-I" + str(root / "include"), "-O3", "-c", str(original), "-o", "driver.o"]}
            (build / "compile_commands.json").write_text(json.dumps([row]))
            (target / "flags.make").write_text("CXX_FLAGS = -O3\n")
            (target / "link.txt").write_text("g++ driver.o -o Nebulite")
            calls = []

            def run(args, cwd, log):
                calls.append(args)
                if "-c" in args:
                    Path(args[args.index("-o") + 1]).write_text("compiled")

            with patch.object(BenchmarkBuild, "run_logged", side_effect=run), \
                    patch.object(BenchmarkBuild, "compiler_version", return_value="test compiler"):
                BenchmarkBuild.build_from_template(root, source, build, output, 1)
            self.assertIn(str(source / BenchmarkBuild.DRIVER), calls[0])
            self.assertIn("-I" + str(source / "include"), calls[0])
            self.assertNotIn(str(original), calls[0])
            self.assertEqual(calls[-1][calls[-1].index("-o") + 1], str(output / "Nebulite"))
            self.assertFalse(list((output / "objects").rglob("*.o")))

    def test_driver_overlay_includes_the_header_declaring_its_members(self):
        with tempfile.TemporaryDirectory() as temporary:
            source = Path(temporary) / "before"
            benchmark = Path(temporary) / "benchmark"
            for name in BenchmarkBuild.DRIVER_FILES:
                (benchmark / name).parent.mkdir(parents=True, exist_ok=True)
                (benchmark / name).write_text("selected " + name.suffix)
            overlay = BenchmarkBuild.overlay_driver(source, benchmark)
            self.assertEqual({Path(name).suffix for name in overlay}, {".cpp", ".hpp"})
            for name in overlay:
                self.assertEqual((source / name).read_text(), "selected " + Path(name).suffix)

    def test_native_cmake_build_is_isolated(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "before"
            output = root / "output"
            output.mkdir()
            build = source / "tmp/build_linux-release"
            (build / "CMakeFiles/Nebulite.dir").mkdir(parents=True)
            (build / "CMakeFiles/Nebulite.dir/flags.make").write_text("CXX_FLAGS = -O3\n")
            (build / "compile_commands.json").write_text("[]")
            (source / "bin").mkdir()
            (source / "bin/Nebulite").write_text("compiled executable")
            with patch.object(BenchmarkBuild, "run_logged") as commands, \
                    patch.object(BenchmarkBuild, "compiler_version", return_value="test compiler"):
                binary, metadata = BenchmarkBuild.build_with_cmake(source, output, 2)
            self.assertEqual(binary.read_text(), "compiled executable")
            self.assertEqual(metadata["compiler"], "test compiler")
            self.assertTrue(all(call.args[1] == source for call in commands.call_args_list))

    def test_shared_assets_are_frozen_and_snapshots_are_not_copied(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary) / "root"
            benchmark = Path(temporary) / "benchmark"
            directory = Path(temporary) / "results"
            asset = root / "Resources/Fonts/test.ttf"
            asset.parent.mkdir(parents=True)
            asset.write_text("original")
            listing = "Resources/Fonts/test.ttf\0Resources/Snapshots/private.png\0"
            with patch.object(BenchmarkBuild.subprocess, "check_output", return_value=listing):
                metadata = BenchmarkBuild.supplement_assets(root, benchmark, directory)
            self.assertEqual(list(metadata["sha256"]), ["Resources/Fonts/test.ttf"])
            asset.write_text("changed local asset")
            second = Path(temporary) / "second"
            BenchmarkBuild.supplement_assets(root, second, directory, metadata)
            self.assertEqual((second / "Resources/Fonts/test.ttf").read_text(), "original")
            (directory / "assets/Resources/Fonts/test.ttf").write_text("tampered")
            with self.assertRaisesRegex(ValueError, "Modified shared"):
                BenchmarkBuild.supplement_assets(root, second, directory, metadata)

    def test_cleanup_preserves_unexpected_worktree_changes(self):
        with patch.object(BenchmarkBuild.subprocess, "check_output", return_value=b" M unrelated.cpp\0"):
            with self.assertRaisesRegex(RuntimeError, "Unexpected changes"):
                BenchmarkBuild.owned_changes(Path("/temporary-worktree"), {})

    def test_atomic_report_write_keeps_previous_report_on_failure(self):
        with tempfile.TemporaryDirectory() as temporary:
            path = Path(temporary) / "report.md"
            path.write_text("previous report")
            with patch.object(Path, "replace", side_effect=OSError("publication failed")):
                with self.assertRaisesRegex(OSError, "publication failed"):
                    BenchmarkBuild.atomic_write(path, "new report")
            self.assertEqual(path.read_text(), "previous report")
            self.assertEqual(list(path.parent.iterdir()), [path])


if __name__ == "__main__":
    unittest.main()

#!/usr/bin/env python3
"""Check C/C++ declarations for east-const, constexpr, consteval and constinit style.

Run from any directory; by default the project's src and include trees are
checked. Pass files or directories to restrict the scan. Constructors and
other declarations without a type before the declarator are not checked.
Use --fix to move reported qualifiers after their types in place.
Suppress an intentional exception with a same-line // NOLINT(const-correctness).
Tree-sitter analyzes unexpanded source, so macro-generated declarations and
syntax it cannot parse may not be checked.
"""

from __future__ import annotations

import argparse
import sys
from dataclasses import dataclass
from pathlib import Path

try:
    from tree_sitter import Language, Parser
    import tree_sitter_cpp
except ImportError as error:
    print(
        "error: install dependencies with `python -m pip install -r requirements.txt`",
        file=sys.stderr,
    )
    raise SystemExit(2) from error


ROOT = Path(__file__).resolve().parents[2]
SOURCE_SUFFIXES = {".c", ".cc", ".cpp", ".cxx", ".h", ".hh", ".hpp", ".hxx", ".tpp"}
SUPPRESSION = b"NOLINT(const-correctness)"
SPECIFIERS = {b"const", b"constexpr", b"consteval", b"constinit"}


@dataclass(frozen=True)
class Violation:
    start: int
    end: int
    type_end: int
    line: int
    column: int
    qualifier: str
    safe_to_fix: bool

    @property
    def message(self) -> str:
        return f"use east-{self.qualifier}: place {self.qualifier} after the type"


def make_parser() -> Parser:
    language = Language(tree_sitter_cpp.language())
    try:
        return Parser(language)
    except TypeError:
        parser = Parser()
        parser.language = language
        return parser


def source_files(paths: list[Path]) -> list[Path]:
    files = set()
    for path in paths:
        if path.is_file():
            if path.suffix.lower() not in SOURCE_SUFFIXES:
                raise ValueError(f"{path}: unsupported source file")
            files.add(path)
        elif path.is_dir():
            files.update(
                child for child in path.rglob("*")
                if child.is_file() and child.suffix.lower() in SOURCE_SUFFIXES
            )
        else:
            raise ValueError(f"{path}: path does not exist or is not accessible")
    return sorted(files)


def read_source(path: Path) -> bytes:
    try:
        source = path.read_bytes()
        source.decode("utf-8")
    except (OSError, UnicodeError) as error:
        raise ValueError(f"{path}: {error}") from error
    return source


def analyze_source(source: bytes, parser: Parser) -> list[Violation]:
    tree = parser.parse(source)
    qualifiers = []
    suppressed_lines = set()
    stack = [tree.root_node]
    while stack:
        node = stack.pop()
        stack.extend(reversed(node.children))
        if node.type == "comment":
            suppressed_lines.update(
                node.start_point.row + offset
                for offset, line in enumerate(source[node.start_byte:node.end_byte].splitlines())
                if SUPPRESSION in line
            )
        elif node.type == "type_qualifier" and node.parent is not None:
            qualifier = source[node.start_byte:node.end_byte]
            type_node = node.parent.child_by_field_name("type")
            if qualifier in SPECIFIERS and type_node is not None:
                if node.end_byte <= type_node.start_byte:
                    qualifiers.append(
                        Violation(
                            node.start_byte,
                            node.end_byte,
                            type_node.end_byte,
                            node.start_point.row + 1,
                            node.start_point.column + 1,
                            qualifier.decode("ascii"),
                            not node.parent.has_error,
                        )
                    )

    return [item for item in qualifiers if item.line - 1 not in suppressed_lines]


def find_violations(path: Path, parser: Parser | None = None) -> list[tuple[int, int, str]]:
    return [
        (item.line, item.column, item.message)
        for item in analyze_source(read_source(path), parser or make_parser())
    ]


def fix_source(source: bytes, violations: list[Violation]) -> tuple[bytes, int]:
    insertions: dict[int, list[str]] = {}
    edits: list[tuple[int, int, bytes]] = []
    for item in violations:
        if not item.safe_to_fix:
            continue
        end = item.end
        while end < len(source) and source[end] in b" \t":
            end += 1
        edits.append((item.start, end, b""))
        insertions.setdefault(item.type_end, []).append(item.qualifier)

    for position, qualifiers in insertions.items():
        edits.append((position, position, b" " + " ".join(qualifiers).encode("ascii")))
    for start, end, replacement in sorted(edits, reverse=True):
        source = source[:start] + replacement + source[end:]
    return source, sum(len(qualifiers) for qualifiers in insertions.values())


def syntax_error_count(source: bytes, parser: Parser) -> int:
    stack = [parser.parse(source).root_node]
    count = 0
    while stack:
        node = stack.pop()
        count += node.is_error or node.is_missing
        stack.extend(node.children)
    return count


def main() -> int:
    argument_parser = argparse.ArgumentParser(description=__doc__)
    argument_parser.add_argument(
        "paths", nargs="*", type=Path,
        help="C/C++ files or directories (default: project src and include)",
    )
    argument_parser.add_argument("-v", "--verbose", action="store_true", help="show progress")
    argument_parser.add_argument(
        "--fix", action="store_true",
        help="rewrite safe violations in place; report any remaining violations",
    )
    args = argument_parser.parse_args()

    try:
        files = source_files(args.paths or [ROOT / "src", ROOT / "include"])
        parser = make_parser()
        findings = []
        fixed_count = 0
        for path in files:
            source = read_source(path)
            violations = analyze_source(source, parser)
            if args.fix:
                updated, count = fix_source(source, violations)
                if count:
                    if syntax_error_count(updated, parser) > syntax_error_count(source, parser):
                        raise ValueError(f"{path}: fix introduced syntax errors; file not modified")
                    try:
                        path.write_bytes(updated)
                    except OSError as error:
                        raise ValueError(f"{path}: {error}") from error
                    fixed_count += count
                    violations = analyze_source(updated, parser)
            findings.extend(
                (
                    path, item.line, item.column,
                    item.message + (
                        " (not fixed: declaration contains a syntax error)"
                        if args.fix and not item.safe_to_fix else ""
                    ),
                )
                for item in violations
            )
    except ValueError as error:
        print(f"error: {error}", file=sys.stderr)
        return 2

    for path, line, column, message in findings:
        print(f"{path}:{line}:{column}: error: {message}")
    if args.fix:
        print(f"Fixed {fixed_count} violation(s).")
    if args.verbose:
        print(f"Checked {len(files)} files; found {len(findings)} violation(s)")
    return 1 if findings else 0


if __name__ == "__main__":
    raise SystemExit(main())

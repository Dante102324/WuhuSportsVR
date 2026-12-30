#!/usr/bin/env python3
"""Check the repository's required docs, sections and hygiene."""

from __future__ import annotations

import re
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent

REQUIRED_FILES = [
    "AGENTS.md",
    "CLAUDE.md",
    "README.md",
    "LICENSE",
    "THIRD-PARTY.md",
    ".gitignore",
    "docs/README.md",
    "docs/state.md",
    "docs/roadmap.md",
    "docs/architecture.md",
    "docs/formats.md",
    "docs/code-map.md",
    "docs/tools.md",
    "docs/data-and-licences.md",
    "docs/clean-room.md",
    "docs/reports.md",
    "docs/handoff-prompt.md",
    "reports/README.md",
]

FACTUAL_DOCS = [
    "docs/architecture.md",
    "docs/formats.md",
    "docs/code-map.md",
    "docs/tools.md",
    "docs/data-and-licences.md",
    "docs/clean-room.md",
]

STATE_HEADINGS = ["## Done", "## In progress", "## Open questions", "## Next step"]
ROADMAP_CLOSING = (
    "The app's task panel is not visible to the PC agents, "
    "so a finished task is recorded here and the owner ticks it in the app."
)

FORBIDDEN_SUFFIXES = (
    ".iso",
    ".rvz",
    ".wbfs",
    ".wia",
    ".gcz",
    ".ciso",
    ".gcm",
    ".dol",
    ".rel",
    ".brres",
    ".pul",
    ".rso",
    ".mii",
    ".apk",
    ".aab",
    ".keystore",
    ".jks",
    ".p12",
    ".pfx",
    ".pem",
    ".key",
    ".log",
)
FORBIDDEN_NAMES = {
    ".env",
    "keystore.properties",
    "signing.properties",
    "local.properties",
    "RFL_DB.dat",
    "RFL_Res.dat",
    "FFLResHigh.dat",
    "font_western.bin",
    "font_japanese.bin",
}
SKIP_DIRS = {
    ".git",
    "build",
    "out",
    "dist",
    "node_modules",
    "__pycache__",
    ".cache",
    ".gradle",
    ".tools",
    ".pytest_cache",
    "local",
    "private",
    "data",
    "roms",
    "disc",
    "dumps",
    "extracted",
}


def is_artefact_name(name: str) -> bool:
    lower = name.lower()
    return lower.endswith(FORBIDDEN_SUFFIXES) or name in FORBIDDEN_NAMES


def _text(root: Path, relative: str) -> str | None:
    path = root / relative
    if not path.is_file():
        return None
    return path.read_text(encoding="utf-8")


def check_repository(root: Path) -> list[str]:
    root = Path(root)
    errors: list[str] = []

    for relative in REQUIRED_FILES:
        if not (root / relative).is_file():
            errors.append(f"missing required file: {relative}")

    state = _text(root, "docs/state.md")
    if state is not None:
        for heading in STATE_HEADINGS:
            if not re.search(rf"^{re.escape(heading)}$", state, re.MULTILINE):
                errors.append(f"docs/state.md is missing heading: {heading}")

    roadmap = _text(root, "docs/roadmap.md")
    if roadmap is not None and ROADMAP_CLOSING not in roadmap:
        errors.append("docs/roadmap.md is missing the task-panel closing line")

    for relative in FACTUAL_DOCS:
        text = _text(root, relative)
        if text is None:
            continue
        for heading in ("## Known", "## Unknown"):
            if not re.search(rf"^{re.escape(heading)}$", text, re.MULTILINE):
                errors.append(f"{relative} is missing heading: {heading}")

    index_text = _text(root, "docs/README.md")
    if index_text is not None:
        docs_dir = root / "docs"
        if docs_dir.is_dir():
            for doc in sorted(docs_dir.glob("*.md")):
                if doc.name == "README.md":
                    continue
                if doc.name not in index_text:
                    errors.append(f"docs/README.md does not list: docs/{doc.name}")

    agents = _text(root, "AGENTS.md")
    if agents is not None:
        for heading in ("## The rules", "## On my PC", "## Before you commit", "## Where things stand"):
            if heading not in agents:
                errors.append(f"AGENTS.md is missing section: {heading}")
        for required_phrase in (
            "Docs are part of every change and every finished task",
            "Prove the unmodified case before changing anything",
        ):
            if required_phrase not in agents:
                errors.append(f"AGENTS.md is missing required rule text: {required_phrase}")

    claude = _text(root, "CLAUDE.md")
    if claude is not None:
        non_empty = [line for line in claude.splitlines() if line.strip()]
        if len(non_empty) != 5:
            errors.append(f"CLAUDE.md must have five non-empty lines (found {len(non_empty)})")

    licence = _text(root, "LICENSE")
    if licence is not None:
        if "GNU GENERAL PUBLIC LICENSE" not in licence or "Version 3" not in licence:
            errors.append("LICENSE does not look like GPL-3.0 text")

    for path in sorted(root.rglob("*")):
        relative = path.relative_to(root)
        if any(part in SKIP_DIRS for part in relative.parts):
            continue
        if path.is_file() and is_artefact_name(path.name):
            errors.append(f"artefact-like file should not be tracked: {relative.as_posix()}")

    return errors


def main() -> int:
    errors = check_repository(REPO_ROOT)
    if errors:
        for error in errors:
            print(f"error: {error}", file=sys.stderr)
        return 1
    print("repo check passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

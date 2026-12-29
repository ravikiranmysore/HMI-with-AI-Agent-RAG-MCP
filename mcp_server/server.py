"""MCP server: exposes RAG knowledge search, grounded AI assistant, and SIL harness.

The C++ harness decides scenario PASS/FAIL (REQ-11).
Filename validation blocks access outside scenarios/ (REQ-13).
RAG responses cite approved docs or abstain (REQ-14).
"""
from __future__ import annotations

import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from mcp.server import MCPServer

from agent.assistant import AssistantAgent
from rag.retriever import KnowledgeRetriever

SCENARIOS = ROOT / "scenarios"
REQUIREMENTS = ROOT / "docs" / "02-requirements.md"
KNOWLEDGE = ROOT / "knowledge"

_RETRIEVER = KnowledgeRetriever(KNOWLEDGE)

mcp = MCPServer("hmi-assistant")


def find_harness() -> Path:
    found = [
        p
        for name in ("hmi_harness.exe", "hmi_harness")
        for p in (ROOT / "build").rglob(name)
        if p.is_file()
    ]
    if not found:
        raise FileNotFoundError("hmi_harness not found. Build the project first.")
    return max(found, key=lambda p: p.stat().st_mtime)


def run_harness(folder: Path) -> str:
    env = dict(os.environ)
    if env.get("MINGW_BIN"):  # Windows: optional folder containing MinGW runtime DLLs
        env["PATH"] = env["MINGW_BIN"] + os.pathsep + env.get("PATH", "")
    with tempfile.TemporaryDirectory() as work:
        done = subprocess.run(
            [str(find_harness()), str(folder)],
            cwd=work,
            env=env,
            stdin=subprocess.DEVNULL,
            capture_output=True,
            text=True,
            timeout=30,
        )
    return done.stdout + done.stderr + f"exit code: {done.returncode}"


_AGENT = AssistantAgent(_RETRIEVER, harness_runner=lambda: run_harness(SCENARIOS))


@mcp.tool()
def list_requirements() -> str:
    """Return the software requirements of the HMI controller."""
    return REQUIREMENTS.read_text(encoding="utf-8")


@mcp.tool()
def search_knowledge(query: str, top_k: int = 3) -> str:
    """Search vehicle manuals and safety policies using offline BM25 RAG (REQ-14)."""
    safe_k = max(1, min(int(top_k), 5))
    hits = _RETRIEVER.search(query, top_k=safe_k)
    payload = [
        {
            "citation": h.citation,
            "score": h.score,
            "excerpt": h.excerpt,
        }
        for h in hits
    ]
    return json.dumps(payload, indent=2)


@mcp.tool()
def ask_assistant(question: str) -> str:
    """Ask the grounded HMI assistant (uses RAG + tool trace, REQ-14)."""
    resp = _AGENT.ask(question)
    return json.dumps(
        {
            "answer": resp.answer,
            "citations": resp.citations,
            "abstained": resp.abstained,
            "tool_trace": resp.tool_trace,
        },
        indent=2,
    )


@mcp.tool()
def run_scenario(name: str) -> str:
    """Run one CSV scenario from scenarios/, e.g. 'driving_lockout.csv' (REQ-13)."""
    if not re.fullmatch(r"[A-Za-z0-9_-]+\.csv", name):
        raise ValueError("Use a plain file name such as 'driving_lockout.csv'.")
    source = SCENARIOS / name
    if not source.is_file() or source.resolve().parent != SCENARIOS.resolve():
        raise ValueError(f"No scenario called {name} in the scenarios folder.")
    with tempfile.TemporaryDirectory() as single:
        shutil.copy(source, single)
        return run_harness(Path(single))


@mcp.tool()
def get_report() -> str:
    """Run all scenarios in the C++ SIL harness and return PASS/FAIL (REQ-11)."""
    return run_harness(SCENARIOS)


if __name__ == "__main__":
    mcp.run()

"""Grounded HMI assistant agent with explicit tool trace (REQ-11, REQ-14).

Default mode runs fully offline using KnowledgeRetriever (BM25 over
knowledge/*.md) and an optional deterministic harness callback. No external
API key is required.
"""
from __future__ import annotations

import json
import os
import re
import subprocess
import sys
from dataclasses import dataclass, field
from pathlib import Path
from typing import Callable

from rag.retriever import KnowledgeRetriever

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_KNOWLEDGE = ROOT / "knowledge"

TEST_INTENT_RE = re.compile(
    r"\b(run\s+scenarios?|test\s+report|get_report|harness\s+report|all\s+scenarios?|tests?\s+pass)\b",
    re.IGNORECASE,
)


@dataclass
class AgentResponse:
    answer: str
    citations: list[str] = field(default_factory=list)
    abstained: bool = False
    tool_trace: list[dict[str, str]] = field(default_factory=list)


class AssistantAgent:
    def __init__(
        self,
        retriever: KnowledgeRetriever,
        harness_runner: Callable[[], str] | None = None,
    ) -> None:
        self.retriever = retriever
        self.harness_runner = harness_runner

    def ask(self, question: str) -> AgentResponse:
        trace: list[dict[str, str]] = []
        cleaned = (question or "").strip()
        if not cleaned:
            return AgentResponse(
                answer="Please provide a question about the vehicle HMI, warnings, or tests.",
                abstained=True,
                tool_trace=[{"tool": "input_check", "result": "empty_question"}],
            )

        # Route 1: Deterministic verification via C++ SIL harness (REQ-11).
        if TEST_INTENT_RE.search(cleaned):
            trace.append({"tool": "classify_intent", "result": "verification_report"})
            if self.harness_runner is None:
                return AgentResponse(
                    answer=(
                        "Verification report requested, but no C++ harness runner is attached. "
                        "Run hmi_harness or call the MCP get_report tool."
                    ),
                    abstained=True,
                    tool_trace=trace,
                )
            output = self.harness_runner()
            trace.append({"tool": "run_harness", "result": "completed"})
            return AgentResponse(
                answer=(
                    "Deterministic C++ SIL harness result (REQ-11 — not graded by AI):\n\n"
                    f"{output}"
                ),
                citations=["[hmi_harness]"],
                abstained=False,
                tool_trace=trace,
            )

        # Route 2: Grounded RAG Q&A over approved vehicle docs (REQ-14).
        trace.append({"tool": "classify_intent", "result": "knowledge_qa"})
        hits = self.retriever.search(cleaned, top_k=2)
        trace.append({"tool": "search_knowledge", "result": f"{len(hits)} hit(s)"})

        if not hits:
            trace.append({"tool": "grounding_check", "result": "abstain_below_threshold"})
            return AgentResponse(
                answer=(
                    "I cannot answer that from the approved vehicle documentation "
                    "(no relevant section met the confidence threshold)."
                ),
                citations=[],
                abstained=True,
                tool_trace=trace,
            )

        trace.append({"tool": "grounding_check", "result": "grounded"})
        citations = [h.citation for h in hits]
        top = hits[0]
        parts = [f"Based on {top.citation}:\n{top.excerpt}"]
        if len(hits) > 1:
            second = hits[1]
            parts.append(f"Related reference {second.citation}:\n{second.excerpt}")
        parts.append("Sources: " + ", ".join(citations))

        return AgentResponse(
            answer="\n\n".join(parts),
            citations=citations,
            abstained=False,
            tool_trace=trace,
        )


def main() -> int:
    args = sys.argv[1:]
    json_mode = False
    harness_path: str | None = None
    query_parts: list[str] = []

    i = 0
    while i < len(args):
        if args[i] == "--json":
            json_mode = True
            i += 1
        elif args[i] == "--harness" and i + 1 < len(args):
            harness_path = args[i + 1]
            i += 2
        else:
            query_parts.append(args[i])
            i += 1

    if not query_parts:
        print('Usage: python -m agent.assistant [--json] [--harness PATH] "Your question here"')
        return 2

    def run_h() -> str:
        if not harness_path or not Path(harness_path).is_file():
            return "hmi_harness binary not found. Build target hmi_harness first."
        env = dict(os.environ)
        if env.get("MINGW_BIN"):
            env["PATH"] = env["MINGW_BIN"] + os.pathsep + env.get("PATH", "")
        done = subprocess.run(
            [harness_path, str(ROOT / "scenarios")],
            env=env,
            capture_output=True,
            text=True,
            timeout=15,
        )
        return done.stdout + done.stderr + f"exit code: {done.returncode}"

    query = " ".join(query_parts)
    agent = AssistantAgent(KnowledgeRetriever(DEFAULT_KNOWLEDGE), harness_runner=run_h)
    resp = agent.ask(query)
    if json_mode:
        print(
            json.dumps(
                {
                    "answer": resp.answer,
                    "citations": resp.citations,
                    "abstained": resp.abstained,
                    "tool_trace": resp.tool_trace,
                }
            )
        )
    else:
        print(resp.answer)
        print("\n--- Tool trace ---")
        for step in resp.tool_trace:
            print(f"- {step['tool']}: {step['result']}")
        print(f"abstained: {resp.abstained}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

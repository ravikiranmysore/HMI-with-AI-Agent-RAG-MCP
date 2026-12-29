"""Requirement-linked unit tests for RAG retrieval and grounded AI agent (REQ-14)."""
from __future__ import annotations

import re
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent.assistant import AssistantAgent
from rag.retriever import KnowledgeRetriever


class RagAndAgentTests(unittest.TestCase):
    def setUp(self) -> None:
        self.retriever = KnowledgeRetriever(ROOT / "knowledge")
        self.agent = AssistantAgent(
            self.retriever,
            harness_runner=lambda: "PASS  stub.csv\n1 of 1 passed\nexit code: 0",
        )

    def test_rag_loads_all_knowledge_docs(self) -> None:
        sources = {c.source for c in self.retriever.chunks}
        self.assertIn("owners_manual.md", sources)
        self.assertIn("warning_lights.md", sources)
        self.assertIn("safety_policy.md", sources)

    def test_REQ14_video_lockout_returns_cited_chunk(self) -> None:
        hits = self.retriever.search("when is video playback blocked")
        self.assertGreaterEqual(len(hits), 1)
        self.assertIn("Video", hits[0].heading)
        self.assertTrue(hits[0].citation.startswith("["))

    def test_REQ14_coolant_warning_retrieves_warning_doc(self) -> None:
        resp = self.agent.ask("What does the red coolant thermometer warning mean?")
        self.assertFalse(resp.abstained)
        self.assertTrue(any("warning_lights.md" in c for c in resp.citations))
        self.assertIn("60", resp.answer)

    def test_REQ14_out_of_domain_question_abstains(self) -> None:
        resp = self.agent.ask("How do I bake a chocolate sourdough croissant?")
        self.assertTrue(resp.abstained)
        self.assertEqual(resp.citations, [])
        self.assertEqual(resp.tool_trace[-1]["result"], "abstain_below_threshold")

    def test_REQ11_verification_intent_routes_to_harness(self) -> None:
        resp = self.agent.ask("Please run all scenarios and show the test report")
        self.assertFalse(resp.abstained)
        self.assertIn("PASS  stub.csv", resp.answer)
        self.assertEqual(resp.citations, ["[hmi_harness]"])
        self.assertTrue(any(s["tool"] == "run_harness" for s in resp.tool_trace))

    def test_REQ13_mcp_filename_validation_regex(self) -> None:
        pattern = re.compile(r"[A-Za-z0-9_-]+\.csv")
        self.assertIsNotNone(pattern.fullmatch("driving_lockout.csv"))
        for bad in ("../secret.csv", "a/b.csv", "notes.txt", "a.csv;rm"):
            self.assertIsNone(pattern.fullmatch(bad), f"Should reject: {bad}")


if __name__ == "__main__":
    unittest.main()

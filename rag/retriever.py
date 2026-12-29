"""Offline BM25 RAG retriever over Markdown vehicle documentation.

Chunks every *.md file in knowledge/ by '##' headings and returns ranked
passages with source citations. Uses only the Python standard library so
results are reproducible and CI-friendly without API keys.
"""
from __future__ import annotations

import math
import re
from collections import Counter
from dataclasses import dataclass
from pathlib import Path

STOPWORDS = frozenset({
    "a", "an", "and", "are", "as", "at", "be", "by", "can", "do", "does",
    "for", "from", "how", "i", "in", "is", "it", "me", "my", "of", "on",
    "or", "should", "that", "the", "this", "to", "what", "when", "where",
    "which", "while", "who", "why", "with", "you",
})

TOKEN_RE = re.compile(r"[a-z0-9]+")


def tokenize(text: str) -> list[str]:
    return [t for t in TOKEN_RE.findall(text.lower()) if t not in STOPWORDS]


@dataclass(frozen=True)
class Chunk:
    source: str
    heading: str
    text: str
    tokens: tuple[str, ...]

    @property
    def citation(self) -> str:
        return f"[{self.source} > {self.heading}]"


@dataclass(frozen=True)
class SearchResult:
    source: str
    heading: str
    citation: str
    score: float
    excerpt: str


def _split_markdown(path: Path) -> list[Chunk]:
    content = path.read_text(encoding="utf-8")
    chunks: list[Chunk] = []
    heading = path.stem.replace("_", " ").title()
    body_lines: list[str] = []

    def flush() -> None:
        body = "\n".join(body_lines).strip()
        if not body:
            return
        # Weight heading terms higher so section titles strongly boost recall.
        tokens = tuple(tokenize(heading) * 2 + tokenize(body))
        if tokens:
            chunks.append(Chunk(path.name, heading, body, tokens))

    for line in content.splitlines():
        if line.startswith("## "):
            flush()
            heading = line[3:].strip()
            body_lines = []
        elif line.startswith("# "):
            continue
        else:
            body_lines.append(line)
    flush()
    return chunks


class KnowledgeRetriever:
    def __init__(
        self,
        knowledge_dir: Path,
        *,
        k1: float = 1.5,
        b: float = 0.75,
        min_score: float = 1.0,
    ) -> None:
        self.knowledge_dir = Path(knowledge_dir)
        self.k1 = k1
        self.b = b
        self.min_score = min_score

        self.chunks: list[Chunk] = []
        for md in sorted(self.knowledge_dir.glob("*.md")):
            self.chunks.extend(_split_markdown(md))

        self._doc_freqs: Counter[str] = Counter()
        self._term_freqs: list[Counter[str]] = []
        for chunk in self.chunks:
            tf = Counter(chunk.tokens)
            self._term_freqs.append(tf)
            for term in tf:
                self._doc_freqs[term] += 1

        self._avg_len = (
            sum(len(c.tokens) for c in self.chunks) / len(self.chunks)
            if self.chunks
            else 1.0
        )

    def _bm25(self, query_tokens: list[str], doc_index: int) -> float:
        n_docs = len(self.chunks)
        if n_docs == 0:
            return 0.0
        tf = self._term_freqs[doc_index]
        doc_len = len(self.chunks[doc_index].tokens)
        score = 0.0
        for term in query_tokens:
            freq = tf.get(term, 0)
            if freq == 0:
                continue
            df = self._doc_freqs[term]
            idf = math.log((n_docs - df + 0.5) / (df + 0.5) + 1.0)
            denom = freq + self.k1 * (1.0 - self.b + self.b * doc_len / self._avg_len)
            score += idf * (freq * (self.k1 + 1.0)) / denom
        return score

    def search(
        self,
        query: str,
        *,
        top_k: int = 3,
        min_score: float | None = None,
    ) -> list[SearchResult]:
        if not query or not query.strip():
            return []
        threshold = self.min_score if min_score is None else min_score
        q_tokens = tokenize(query)
        if not q_tokens:
            return []

        scored: list[tuple[float, int]] = []
        for idx in range(len(self.chunks)):
            s = self._bm25(q_tokens, idx)
            if s >= threshold:
                scored.append((s, idx))
        scored.sort(key=lambda pair: pair[0], reverse=True)

        results: list[SearchResult] = []
        for score, idx in scored[: max(1, top_k)]:
            chunk = self.chunks[idx]
            results.append(
                SearchResult(
                    source=chunk.source,
                    heading=chunk.heading,
                    citation=chunk.citation,
                    score=round(score, 3),
                    excerpt=chunk.text,
                )
            )
        return results

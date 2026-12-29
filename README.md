# Car HMI / Infotainment Demo - RAG, AI Agent, MCP & C++17

Built a simulated Car HMI / Infotainment system in C++17 and Qt 6 Quick (QML) featuring an offline BM25 RAG knowledge base with citation/abstention guardrails, a tool-using AI assistant agent with trace logging, a scoped Python MCP server for Antigravity IDE, requirement-linked GoogleTest unit tests, a deterministic SIL-style CSV harness, and GitHub Actions CI on every push.

[![CI](https://github.com/ravikiranmysore/HMI-with-AI-Agent-RAG-MCP/actions/workflows/ci.yml/badge.svg)](https://github.com/ravikiranmysore/HMI-with-AI-Agent-RAG-MCP/actions/workflows/ci.yml)

![Car HMI dashboard — Grounded RAG](docs/screenshots/hmi_grounded.png)
![Car HMI safety lockout and abstention](docs/screenshots/hmi_safety.png)

Think of this project as a **mini smart car dashboard** running on your computer instead of a real car — built to show how **C++ safety code**, **offline RAG**, **AI agents**, **MCP**, **automated testing**, and **CI** all work together safely.

---

## The big picture (ELI5)

This project has **four teammates**, and each has one clear job:

1. **The Safety Guard (C++17 — `src/`):**
   Watches the car's speed, gear, and health every `0.1 s`. If you're driving (`> 5 km/h`) or not in **Park**, it **locks distracting screens** (like Video). If a warning lights up or the sensor bus breaks, it **caps volume at 60**, disables **Sport mode**, and shows a clear alert until 3 healthy readings arrive in a row.
2. **The Librarian (Offline RAG — `knowledge/` + `rag/`):**
   Reads the car's Markdown manuals (`owners_manual.md`, `warning_lights.md`, `safety_policy.md`) and finds the **exact paragraphs** that answer your question — with source citations and **no internet or API key**. If nothing matches (like *"How to bake a croissant?"*), it honestly says **"I don't know"** instead of guessing.
3. **The Helper (AI Agent — `agent/`):**
   Listens to what you ask and picks the right tool — either **ask the Librarian** (RAG docs) or **call the Referee** (run the C++ tests) — and prints a step-by-step **Tool Trace** so you can see exactly what it did.
4. **The Referee (C++ SIL Harness — `harness/` + CI):**
   Feeds fake driving trips (`scenarios/*.csv`) into the C++ Safety Guard and prints **`PASS`** or **`FAIL`**. **The AI never grades its own homework** — deterministic C++ code decides, a human reviews AI-suggested tests, and **GitHub Actions CI** re-runs everything on every push.

And sitting on top are **two ways to use it**:
- **Qt 6 Quick Dashboard (`gui/`):** a visual dark/light car screen you can click, slide, and test live (`QProcess` + JSON).
- **MCP Remote Control (`mcp_server/`):** connects the requirements, RAG search, agent, and C++ referee to **Antigravity IDE** using the full **MCP protocol** (JSON-RPC over `stdio`).

---

## Full end-to-end flow

```mermaid
flowchart TD
    SN["1. Stakeholder Needs (SN-01 to SN-06)<br/>docs/01-stakeholder-needs.md"]
    REQ["2. Software Requirements (REQ-01 to REQ-14)<br/>docs/02-requirements.md"]
    ARCH["3. Architecture & C++17 HMI Core<br/>docs/03-architecture.md, src/"]
    GUI["Qt 6 Quick Cockpit GUI<br/>gui/ (7 screens + Dark/Light)"]
    KB["Car Manuals (Markdown)<br/>knowledge/*.md"]
    RAG["Offline BM25 RAG<br/>rag/retriever.py"]
    AG["AI Assistant Agent<br/>agent/assistant.py"]
    MCP["MCP Server (stdio)<br/>mcp_server/server.py (REQ-13)"]
    IDE["Antigravity IDE"]
    CSV["CSV Driving Scenarios<br/>scenarios/*.csv"]
    HAR["C++ SIL Harness (hmi_harness)<br/>Deterministic verdict (REQ-11)"]
    UT["Unit Tests (GoogleTest + unittest)<br/>tests/"]
    CI["GitHub Actions CI<br/>.github/workflows/ci.yml"]
    HUM["Human Reviewer (REQ-12)"]
    RES["Result: PASS / FAIL, Cited Answer & report.html"]

    SN --> REQ
    REQ --> ARCH
    REQ --> KB
    REQ --> CSV
    REQ --> UT
    ARCH --> GUI
    ARCH --> HAR
    ARCH --> UT
    KB --> RAG
    RAG --> AG
    AG -->|"QProcess JSON"| GUI
    AG --> MCP
    REQ -->|"list_requirements()"| MCP
    MCP -->|"REQ-13 validated"| HAR
    MCP <-->|"MCP (stdio)"| IDE
    CSV --> HAR
    HAR --> RES
    UT --> CI
    HAR --> CI
    CI --> RES
    HUM -->|"asks & reviews"| IDE
    IDE -.->|"proposes new CSV"| HUM
    HUM -->|"merges"| CSV
```

---

## What you see in the Qt Quick GUI (`hmi_gui`)

- **7 graphical screens:**
  - **Home** — 4 live tiles (Speed/Gear, Nav ETA, Climate, Media).
  - **Navigation** — vector city map with glowing route, moving car marker, and turn banner (follows Dark/Light theme & `km/h`/`mph`).
  - **Climate** — color-coded temperature ring dial (`16–30 °C`) showing requested vs clamped values.
  - **Media** — animated equalizer bars + volume bar with a red **60 safety cap** line.
  - **Settings** — live toggles for **Speed Units** (`km/h` ↔ `mph`), **Theme** (`Dark` ↔ `Light` across the whole dashboard + map), and **Voice Chimes** (visual `[CHIME ON]` / `[MUTED]` banner indicator — no audio library needed).
  - **Pairing** — pulsing Bluetooth radar + 6-digit PIN (`482 917`).
  - **Video** — widescreen retro horizon demo reel (allowed **only** in `Park` and `<= 5 km/h`).
- **Vehicle Bus Simulator:** sliders for speed (`-5..315 km/h`), temp (`10..36 °C`), volume (`0..120`), gear buttons (`P/R/N/D`), `Warning` & `Bus OK` fault toggles (watch **`SafeMode` count 3 valid readings to recover** live), and **`Run C++ SIL Harness (REQ-11)`**.
- **AI Agent + Offline RAG panel:** quick-ask prompt chips (including *"How to bake a croissant?"* to test abstention), **`GROUNDED` / `ABSTAINED`** badge, **RAG Citations**, and live **Agent Tool Trace**.

---

## Core rules at a glance (`REQ-01`–`REQ-14`)

Full traceability lives in [docs/01-stakeholder-needs.md](docs/01-stakeholder-needs.md), [docs/02-requirements.md](docs/02-requirements.md), and [docs/03-architecture.md](docs/03-architecture.md).

- **Speed `> 5 km/h`:** locks `Video`, `Settings`, and `Pairing` → falls back to `Home` (`REQ-02`).
- **Gear ≠ `Park`:** locks `Video` even at `0 km/h` (`REQ-03`).
- **Temperature:** clamped to `16.0–30.0 °C` (`REQ-04`).
- **Volume:** clamped to `0–100`, capped at `60` during warnings or `SafeMode` (`REQ-05`).
- **Warning active:** shows alert banner, caps volume, overrides `Sport` → `Normal` (`REQ-06`).
- **Invalid bus / speed (`< 0`, `> 300`, `NaN`, or `bus_ok = 0`):** enters `SafeMode` (`REQ-07`) until **3 consecutive valid readings** (`REQ-08`).
- **No AI grading (`REQ-11`):** C++ `hmi_harness` decides `PASS`/`FAIL`.
- **Human review (`REQ-12`):** AI-generated scenarios are reviewed before merge.
- **Scoped MCP (`REQ-13`):** only plain `.csv` files inside `scenarios/` are allowed.
- **Grounded RAG (`REQ-14`):** cites headings or abstains when confidence is below threshold.

---

## Project layout

| Folder / File | What it is |
|---------------|------------|
| `docs/` | Stakeholder needs, requirements (`REQ-01`–`REQ-14`), architecture & state machine |
| `src/` | C++17 `IVehicleBus`, `IHmiDisplay`, and `HmiController` (zero dynamic alloc in `step()`) |
| `gui/` | Optional Qt 6 Quick (QML) dashboard (`hmi_gui`) — skipped automatically in headless CI |
| `demo/` | Simple console trace executable (`hmi_demo`) |
| `knowledge/` | Markdown manuals & safety policy searched by offline RAG |
| `rag/` | Zero-dependency BM25 retriever (`retriever.py`) |
| `agent/` | Tool-using assistant agent with `--json` / `--harness` CLI (`assistant.py`) |
| `scenarios/` | CSV driving trips (`parked_normal`, `driving_lockout`, `warning_and_safemode`, `boundary_clamping`) |
| `harness/` | Deterministic C++ SIL runner (`hmi_harness`) generating `report.html` |
| `tests/` | C++ unit tests (`test_hmi_controller.cpp`, `mini_gtest.h` fallback) & Python RAG/Agent tests (`test_rag_and_agent.py`) |
| `mcp_server/` | Python stdio MCP server (`server.py`, `requirements.txt`) for Antigravity IDE |
| `.github/workflows/ci.yml` | GitHub Actions CI building & testing on every push |

---

## How to build and run

### Build & run tests (CMake)

```sh
cmake -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

- **Linux / macOS / GitHub Actions CI:** automatically uses **GoogleTest** (`USE_GTEST=ON`).
- **Windows / Qt Creator:** defaults to the lightweight `tests/mini_gtest.h` runner (`USE_GTEST=OFF`) to avoid low-RAM out-of-memory errors compiling `gtest-all.cc`. Pass `-DUSE_GTEST=ON` if you want full GoogleTest.
- **GUI:** auto-built when Qt 6 Quick is found (`hmi_gui`). In Qt Creator, open `CMakeLists.txt`, choose **`MinSizeRel`** or **`Release`** (lighter on RAM than `Debug`), select target **`hmi_gui`**, and click **Run**.

### Try the AI Agent CLI directly

```sh
python -m agent.assistant "When is video blocked?"
python -m agent.assistant "How to bake a croissant?"
```

### Connect the MCP server to Antigravity IDE

```sh
python -m venv .venv
# Windows PowerShell:
.venv\Scripts\pip install -r mcp_server\requirements.txt
# Linux/macOS:
# .venv/bin/pip install -r mcp_server/requirements.txt
```

Register `hmi-assistant` in your Antigravity MCP config (replace `<repo>` with your absolute path):

```json
{
  "mcpServers": {
    "hmi-assistant": {
      "command": "<repo>/.venv/Scripts/python.exe",
      "args": ["<repo>/mcp_server/server.py"],
      "env": {
        "MINGW_BIN": "<optional-path-to-mingw-bin-on-windows>"
      }
    }
  }
}
```

Exposed MCP tools: `list_requirements`, `search_knowledge(query, top_k=3)`, `ask_assistant(question)`, `run_scenario(name)`, and `get_report`.

---

## Continuous Integration (GitHub Actions)

On every push/PR to `main`, `.github/workflows/ci.yml` configures with `-DUSE_GTEST=ON -DBUILD_GUI=OFF`, compiles all C++ targets, runs GoogleTest unit tests + C++ SIL scenarios + Python RAG/Agent tests via `ctest`, and uploads `report.html` as a workflow artifact.

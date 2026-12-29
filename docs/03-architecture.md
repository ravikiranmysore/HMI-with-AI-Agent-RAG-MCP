# Architecture

## System Overview (HMI + RAG + AI Agent + MCP)

```mermaid
flowchart LR
    KB["knowledge/*.md<br/>(Manual, Warnings, Policy)"]
    RAG["RAG Retriever<br/>(rag/retriever.py)"]
    AG["AI Assistant Agent<br/>(agent/assistant.py)"]
    MCP["MCP Server<br/>(mcp_server/server.py)"]
    IDE["Antigravity IDE / User"]
    BUS["IVehicleBus"]
    CTRL["HmiController (C++17)"]
    DISP["IHmiDisplay"]
    HAR["SIL Harness (hmi_harness)"]

    KB --> RAG
    RAG --> AG
    AG --> MCP
    MCP <--> IDE
    MCP -->|"REQ-13 validated"| HAR
    BUS --> CTRL
    CTRL --> DISP
    HAR --> CTRL
```

## C++ HMI Core Components

| Component | Responsibility | Requirements |
|-----------|----------------|--------------|
| `IVehicleBus` | Provides speed, gear, warning flags, requested screen/temp/volume/mode, and `bus_ok` flag | `REQ-10` |
| `HmiController` | Applies distraction lockouts, clamps values, manages `SafeMode` recovery | `REQ-01`–`REQ-09` |
| `IHmiDisplay` | Receives active screen, cabin temp, volume, drive mode, alert banner, and `SafeMode` | `REQ-10` |

## Safety State Machine

```mermaid
stateDiagram-v2
    [*] --> Normal
    Normal --> Warning: warning flag active
    Warning --> Normal: warning cleared
    Normal --> SafeMode: invalid bus reading
    Warning --> SafeMode: invalid bus reading
    SafeMode --> Normal: 3rd valid reading, no warning
    SafeMode --> Warning: 3rd valid reading, warning active
```

In `SafeMode`:
- Volume is capped at **60** (`REQ-05`).
- `Video`, `Settings`, and `Pairing` screens are blocked and fall back to `Home`.
- `Sport` mode is overridden to `Normal`.
- Any invalid reading resets the consecutive valid-reading recovery counter to `0` (`REQ-08`).

## RAG & Agent Pipeline

1. **Ingest & chunk:** `rag/retriever.py` splits `knowledge/*.md` by Markdown heading (`##`).
2. **Retrieve:** Scores chunks with offline BM25 (`k1=1.5`, `b=0.75`) — zero API keys, deterministic in CI.
3. **Abstain gate (`REQ-14`):** If the top chunk score is below the minimum threshold, the agent refuses to guess.
4. **Agent routing (`agent/assistant.py`):** Classifies the prompt into either a *manual/safety Q&A* (returns grounded excerpt + citations), a *vehicle policy check* (runs deterministic rule check), or a *scenario verification* (invokes the C++ SIL harness via MCP).

## Design Decisions

| Decision | Reason | Trade-off |
|----------|--------|-----------|
| Qt-free C++17 core | Runs fast in CI without GPU or display server | No graphical dashboard in this repo |
| Offline BM25 RAG | Zero external keys, reproducible CI tests | Lexical matching rather than dense embeddings |
| Explicit abstention threshold | Prevents hallucinated car safety advice (`REQ-14`) | Some oddly phrased queries may abstain |
| Deterministic C++ SIL harness | AI never decides PASS/FAIL (`REQ-11`) | New scenario files need human review (`REQ-12`) |

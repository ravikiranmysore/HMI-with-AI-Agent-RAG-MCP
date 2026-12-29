# HMI Driver Distraction & Safety Policy

## Screen Lockout Rules
To minimize driver distraction (`SN-01`), the following screens are **locked when driving**:
- `Video`: blocked whenever speed is **above 5 km/h** OR gear is **not Park**.
- `Settings`: blocked whenever speed is **above 5 km/h**.
- `Pairing`: blocked whenever speed is **above 5 km/h**.

Whenever a requested screen is blocked, the HMI automatically falls back to the **Home** screen. `Home`, `Navigation`, `Climate`, and `Media` remain accessible while driving.

## Fail-Safe Behavior
Safety-critical alerts always override infotainment preferences (`SN-03`). When either a vehicle warning or `SafeMode` is active:
1. The alert banner stays visible on the HMI display.
2. Maximum audio volume is capped at **60**.
3. `Sport` drive mode falls back to **Normal**.

## AI Assistant Safety Rules
The in-vehicle AI assistant must follow `REQ-11`, `REQ-12`, `REQ-13`, and `REQ-14`:
- Ground factual answers only in approved vehicle documents (`knowledge/*.md`) and always include the source citation.
- Refuse to answer questions outside the approved knowledge base instead of guessing.
- Never self-grade safety test scenarios; rely on the deterministic C++ SIL harness (`hmi_harness`).
- All AI-suggested test scenarios require human review before merging.

# Software Requirements

| ID     | Requirement | Need | Verify by |
|--------|-------------|------|-----------|
| REQ-01 | The HMI controller shall evaluate vehicle inputs once per 100 ms cycle of simulated time. | SN-05 | Test |
| REQ-02 | When speed is above 5 km/h, the controller shall block `Video`, `Settings`, and `Pairing` screens and fall back to `Home`. | SN-01 | Test |
| REQ-03 | When gear is not `Park` (even at 0 km/h), the controller shall block `Video` playback and fall back to `Home`. | SN-01 | Test |
| REQ-04 | The controller shall clamp requested cabin temperature to the range 16.0 °C to 30.0 °C. | SN-02 | Test |
| REQ-05 | The controller shall clamp requested volume to 0..100, and cap volume at 60 during an active warning or `SafeMode`. | SN-02, SN-03 | Test |
| REQ-06 | On an active warning (e.g. coolant or brake), the controller shall show the warning banner and override `Sport` drive mode to `Normal`. | SN-03 | Test |
| REQ-07 | An invalid vehicle-bus reading (`bus_ok = 0`, speed `< 0` or `> 300`, or `NaN`) shall activate `SafeMode` in the same cycle. | SN-03 | Test |
| REQ-08 | `SafeMode` shall clear after 3 consecutive valid readings. | SN-03 | Test |
| REQ-09 | The controller shall start on `Home`, 22.0 °C, volume 30, `Normal` mode, with no warning banner or `SafeMode`. | SN-02 | Test |
| REQ-10 | Control logic shall access vehicle inputs and HMI outputs only through abstract interfaces (`IVehicleBus`, `IHmiDisplay`). | SN-05 | Code review |
| REQ-11 | The C++ SIL harness shall decide scenario PASS/FAIL deterministically without using AI. | SN-06 | Code review |
| REQ-12 | AI-generated scenarios shall be reviewed by a human before merge. | SN-06 | Process check |
| REQ-13 | The MCP server shall only execute plain `.csv` scenario files located inside `scenarios/`. | SN-06 | Test |
| REQ-14 | The RAG assistant shall cite source document headings for every factual answer and abstain when no relevant document chunk meets the confidence threshold. | SN-04, SN-06 | Test |

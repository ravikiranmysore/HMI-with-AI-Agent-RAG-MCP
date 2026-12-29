# Warning Lights and Alerts

## Coolant Temperature Warning
A red thermometer icon indicates engine coolant overheating. Safely pull over as soon as traffic allows, switch off the engine, and allow it to cool before opening the hood. The HMI displays the alert banner, caps audio volume at **60**, and overrides `Sport` mode to `Normal`.

## Brake System Warning
A red brake icon indicates low brake fluid, worn pads, or a braking fault. Reduce speed gently and avoid hard braking. Stop in a safe location and contact roadside assistance before continuing. The HMI activates the alert banner and limits volume to **60**.

## Tire Pressure Monitoring (TPMS)
A yellow tire icon means one or more tires are significantly underinflated. Reduce speed, check tire pressures with a gauge when safe, and inflate to the placard value printed on the driver-side door jamb.

## Battery and Charging Warning
A red battery icon while driving means the alternator or 12V charging system is not supplying power. Turn off non-essential accessories such as heated seats and high-power audio, and drive directly to a service center.

## Vehicle Bus SafeMode
If the vehicle communication bus reports an error (`bus_ok = 0`) or an implausible speed (below `0 km/h`, above `300 km/h`, or `NaN`), the HMI enters **SafeMode**. In `SafeMode`, distracting screens are locked, volume is capped at **60**, `Sport` mode is disabled, and the alert banner is shown until **3 consecutive valid bus readings** are received.

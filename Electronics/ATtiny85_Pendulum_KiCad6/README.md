# ATtiny85 Electromagnetic Pendulum — KiCad 6 project

Open `ATtiny85_Pendulum.kicad_pro` in KiCad 6.0 or later.

## Circuit choices

- **Coil sense/drive:** PB3 / ADC3 (physical pin 2), through R1=100 Ω to the external ~1 kΩ coil. This deliberately avoids all ISP lines.
- **ISP:** standard AVR 6-pin: 1=MISO/PB1, 2=VCC, 3=SCK/PB2, 4=MOSI/PB0, 5=RESET/PB5, 6=GND.
- **RESET:** R4=10 kΩ pull-up to 3.3 V; never hard-tied to VCC.
- **Threshold:** R2=3.3 MΩ / R3=100 kΩ gives about 97 mV at 3.3 V. The threshold node is also PB0/MOSI/AIN0. The high-value divider is intentionally light enough for ISP use.
- **External wake:** MCP6541 SOT-23-5, OUT=1, VSS=2, IN+=3, IN-=4, VDD=5. IN+ sees COIL_NODE; IN- sees threshold; OUT reaches PB4 through SJ1.
- **Internal wake alternative:** DNP U2/C4 and leave SJ1 open. Firmware uses PB0 AIN0 vs PB3/ADC3 through ACME and waits in IDLE.
- **VCC monitoring:** no external divider; firmware reads the internal ~1.1 V bandgap against VCC.
- **AUX/debug:** PB1 is exposed as TP_AUX; keep external loading high impedance during ISP. PB4 can be CLKO only when SJ1 is open.

## PCB

No board outline/layout is included because dimensions, connector style, and placement were not specified. Footprints are assigned in the schematic; in KiCad use **Tools → Update PCB from Schematic** once you choose the board form factor.

## Notes

The schematic is a native KiCad 6 (`20211123`) file and includes cached project symbols plus `Pendulum_symbols.kicad_sym`.

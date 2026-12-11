# 50 mV threshold -> ~500 us pulse -> positive-only feedback

This is a KiCad **legacy Eeschema project**. It is deliberately supplied in the legacy `.sch` + `.pro` format because it is compact and self-contained; current KiCad versions can open/import it and then save it as the modern `.kicad_sch` / `.kicad_pro` format.

## Circuit

- Supply: 3.3 V
- U1: MCP6022 dual rail-to-rail op-amp
- A1 threshold: about 50.1 mV
- A2 one-shot: about 499 us nominal
- D1: BAT54 negative clamp on RC_NODE
- D2: BAT54 positive-only feedback diode
- R5 / Rinj: 100 kOhm starting value
- R2: optional 1 MOhm hysteresis resistor, DNP by default
- C2: 100 nF local supply decoupling

## Important diode orientation

D2 is wired with its **anode toward R5 / PULSE_OUT** and its **cathode toward SIG_IN**. This allows the pulse to source current into the signal node but prevents the pulse output from pulling that node low.

D1 is wired with its **anode at GND** and **cathode at RC_NODE**, clamping the negative transient created when A1_OUT falls.

## Timing

The nominal one-shot time is:

`t = R1 * C1 * ln(2)`

With R1 = 72 kOhm and C1 = 10 nF:

`t ~= 499 us`

Actual timing also depends slightly on op-amp output swing and component tolerances. Use a C0G/NP0 capacitor if timing stability matters.

## Input injection

R5 = 100 kOhm is only a starting value. The voltage added to SIG_IN depends strongly on the impedance of the signal source. Adjust R5 after measuring the source impedance / desired injected amplitude.

## Opening in KiCad

Open `pulse_conditioner.sch` in Eeschema/KiCad. On a recent KiCad release, accept the conversion prompt and then save the project in the current format.

## Revision 1.1 parser fix
The original generated legacy schematic contained empty records. KiCad's legacy schematic parser expects each record line to start with a recognized token, so those empty lines could produce an "unrecognized token" error (reported at line 22). Revision 1.1 removes all blank records and adds the standard `encoding utf-8` descriptor line.

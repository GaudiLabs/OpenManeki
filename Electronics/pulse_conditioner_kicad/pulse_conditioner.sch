EESchema Schematic File Version 4
LIBS:pulse_conditioner-cache
EELAYER 29 0
EELAYER END
$Descr A4 11693 8268
encoding utf-8
Sheet 1 1
Title "50 mV Threshold to 500 us Pulse with Positive-Only Feedback"
Date "2026-09-23"
Rev "1.0"
Comp "GaudiLabs"
Comment1 "Dual op-amp pulse conditioner, 3.3 V"
Comment2 "D2 permits positive-only pulse injection into SIG_IN"
Comment3 "Rinj sets injection strength according to source impedance"
Comment4 "RHYS is optional / DNP"
$EndDescr
Text Notes 900 950 0 100 ~ 20
50 mV THRESHOLD -> 500 us ONE-SHOT -> POSITIVE-ONLY FEEDBACK
Text Notes 900 1200 0 60 ~ 12
U1 = MCP6022 dual rail-to-rail op-amp. A1 detects SIG_IN > 50 mV; A2 generates ~500 us pulse.
Text Notes 900 1350 0 50 ~ 0
D2 is oriented ANODE at PULSE_OUT side, CATHODE at SIG_IN side, so a low PULSE_OUT cannot pull SIG_IN down.
$Comp
L Conn_01x01 J1
U 1 1 66000001
P 1150 2900
F 0 "J1" H 1070 2675 50  0000 C CNN
F 1 "INPUT" H 1070 2766 50  0000 C CNN
F 2 "Connector_PinHeader_1x01_P2.54mm_Vertical" H 1150 2900 50  0001 C CNN
F 3 "" H 1150 2900 50  0001 C CNN
	1    1150 2900
	-1   0 0 1
$EndComp
Wire Wire Line
	1350 2900 3300 2900
Text Label 1500 2900 0 50 ~ 0
SIG_IN
$Comp
L MCP6022 U1
U 1 1 66000002
P 3600 3000
F 0 "U1" H 3700 3250 50  0000 C CNN
F 1 "MCP6022" H 3800 2800 50  0000 C CNN
F 2 "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm" H 3800 3100 50  0001 C CNN
F 3 "" H 3600 3000 50  0001 C CNN
	1    3600 3000
	1    0 0 -1
$EndComp
Wire Wire Line
	3300 3100 2850 3100
Text Label 2925 3100 0 50 ~ 0
VREF
Wire Wire Line
	3900 3000 4450 3000
Text Label 4000 3000 0 50 ~ 0
A1_OUT
$Comp
L R R3
U 1 1 66000003
P 2450 3600
F 0 "R3" H 2520 3646 50  0000 L CNN
F 1 "64.9k" H 2520 3555 50  0000 L CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 2380 3600 50  0001 C CNN
F 3 "" H 2450 3600 50  0001 C CNN
	1    2450 3600
	1    0 0 -1
$EndComp
$Comp
L R R4
U 1 1 66000004
P 2450 4100
F 0 "R4" H 2520 4146 50  0000 L CNN
F 1 "1.00k" H 2520 4055 50  0000 L CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 2380 4100 50  0001 C CNN
F 3 "" H 2450 4100 50  0001 C CNN
	1    2450 4100
	1    0 0 -1
$EndComp
Wire Wire Line
	2450 3750 2450 3950
Wire Wire Line
	2450 3850 2850 3850
Wire Wire Line
	2850 3850 2850 3100
Connection ~ 2450 3850
Text Label 2525 3850 0 50 ~ 0
VREF
Wire Wire Line
	2450 3450 2450 3300
Text Label 2450 3300 1 50 ~ 0
+3V3
Wire Wire Line
	2450 4250 2450 4400
Text Label 2450 4400 3 50 ~ 0
GND
Text Notes 2025 3875 2 45 ~ 0
~50.1 mV
$Comp
L R R2
U 1 1 66000005
P 3600 2450
F 0 "R2" V 3393 2450 50  0000 C CNN
F 1 "1M DNP" V 3484 2450 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 3530 2450 50  0001 C CNN
F 3 "" H 3600 2450 50  0001 C CNN
	1    3600 2450
	0    1 1 0
$EndComp
Wire Wire Line
	3450 2450 3150 2450
Wire Wire Line
	3150 2450 3150 2900
Wire Wire Line
	3150 2900 3300 2900
Connection ~ 3150 2900
Wire Wire Line
	3750 2450 4200 2450
Wire Wire Line
	4200 2450 4200 3000
Wire Wire Line
	4200 3000 3900 3000
Connection ~ 4200 3000
Text Notes 3325 2250 0 45 ~ 0
Optional hysteresis
$Comp
L C C1
U 1 1 66000006
P 4800 3000
F 0 "C1" V 4548 3000 50  0000 C CNN
F 1 "10nF" V 4639 3000 50  0000 C CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 4838 2850 50  0001 C CNN
F 3 "" H 4800 3000 50  0001 C CNN
	1    4800 3000
	0    1 1 0
$EndComp
Wire Wire Line
	4450 3000 4650 3000
Wire Wire Line
	4950 3000 5700 3000
Text Label 5100 3000 0 50 ~ 0
RC_NODE
$Comp
L R R1
U 1 1 66000007
P 5250 3550
F 0 "R1" H 5320 3596 50  0000 L CNN
F 1 "72k" H 5320 3505 50  0000 L CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 5180 3550 50  0001 C CNN
F 3 "" H 5250 3550 50  0001 C CNN
	1    5250 3550
	1    0 0 -1
$EndComp
Wire Wire Line
	5250 3400 5250 3000
Connection ~ 5250 3000
Wire Wire Line
	5250 3700 5250 3900
Text Label 5250 3900 3 50 ~ 0
GND
$Comp
L D_Schottky D1
U 1 1 66000008
P 5650 3550
F 0 "D1" V 5604 3629 50  0000 L CNN
F 1 "BAT54" V 5695 3629 50  0000 L CNN
F 2 "Package_TO_SOT_SMD:SOT-23" H 5650 3550 50  0001 C CNN
F 3 "" H 5650 3550 50  0001 C CNN
	1    5650 3550
	0    1 1 0
$EndComp
Wire Wire Line
	5650 3400 5650 3000
Connection ~ 5650 3000
Wire Wire Line
	5650 3700 5650 3900
Text Label 5650 3900 3 50 ~ 0
GND
Text Notes 5750 3650 0 45 ~ 0
Negative clamp\nK at RC_NODE, A at GND
$Comp
L MCP6022 U1
U 2 1 66000009
P 6900 3000
F 0 "U1" H 7000 3250 50  0000 C CNN
F 1 "MCP6022" H 7100 2800 50  0000 C CNN
F 2 "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm" H 7100 3100 50  0001 C CNN
F 3 "" H 6900 3000 50  0001 C CNN
	2    6900 3000
	1    0 0 -1
$EndComp
Wire Wire Line
	5700 3000 6600 2900
Text Label 6000 2900 0 50 ~ 0
RC_NODE
Wire Wire Line
	6600 3100 6250 3100
Text Label 6275 3100 0 50 ~ 0
VBIAS
Wire Wire Line
	7200 3000 7850 3000
Text Label 7350 3000 0 50 ~ 0
PULSE_OUT
$Comp
L R R6
U 1 1 6600000A
P 6100 3650
F 0 "R6" H 6170 3696 50  0000 L CNN
F 1 "10k" H 6170 3605 50  0000 L CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 6030 3650 50  0001 C CNN
F 3 "" H 6100 3650 50  0001 C CNN
	1    6100 3650
	1    0 0 -1
$EndComp
$Comp
L R R7
U 1 1 6600000B
P 6100 4150
F 0 "R7" H 6170 4196 50  0000 L CNN
F 1 "10k" H 6170 4105 50  0000 L CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 6030 4150 50  0001 C CNN
F 3 "" H 6100 4150 50  0001 C CNN
	1    6100 4150
	1    0 0 -1
$EndComp
Wire Wire Line
	6100 3800 6100 4000
Wire Wire Line
	6100 3900 6250 3900
Wire Wire Line
	6250 3900 6250 3100
Connection ~ 6100 3900
Text Label 6125 3900 0 50 ~ 0
VBIAS
Wire Wire Line
	6100 3500 6100 3350
Text Label 6100 3350 1 50 ~ 0
+3V3
Wire Wire Line
	6100 4300 6100 4450
Text Label 6100 4450 3 50 ~ 0
GND
Text Notes 6200 4250 0 45 ~ 0
1.65 V
$Comp
L Conn_01x01 J2
U 1 1 6600000C
P 8350 3000
F 0 "J2" H 8430 3042 50  0000 L CNN
F 1 "PULSE_OUT" H 8430 2951 50  0000 L CNN
F 2 "Connector_PinHeader_1x01_P2.54mm_Vertical" H 8350 3000 50  0001 C CNN
F 3 "" H 8350 3000 50  0001 C CNN
	1    8350 3000
	1    0 0 -1
$EndComp
Wire Wire Line
	7850 3000 8150 3000
$Comp
L R R5
U 1 1 6600000D
P 6500 2050
F 0 "R5" V 6293 2050 50  0000 C CNN
F 1 "100k Rinj" V 6384 2050 50  0000 C CNN
F 2 "Resistor_SMD:R_0603_1608Metric" V 6430 2050 50  0001 C CNN
F 3 "" H 6500 2050 50  0001 C CNN
	1    6500 2050
	0    1 1 0
$EndComp
$Comp
L D_Schottky D2
U 1 1 6600000E
P 5400 2050
F 0 "D2" H 5400 1833 50  0000 C CNN
F 1 "BAT54" H 5400 1924 50  0000 C CNN
F 2 "Package_TO_SOT_SMD:SOT-23" H 5400 2050 50  0001 C CNN
F 3 "" H 5400 2050 50  0001 C CNN
	1    5400 2050
	1    0 0 -1
$EndComp
Wire Wire Line
	6650 2050 7600 2050
Wire Wire Line
	7600 2050 7600 3000
Connection ~ 7600 3000
Wire Wire Line
	6350 2050 5550 2050
Wire Wire Line
	5250 2050 1900 2050
Wire Wire Line
	1900 2050 1900 2900
Connection ~ 1900 2900
Text Label 6800 2050 0 50 ~ 0
PULSE_OUT
Text Label 2050 2050 0 50 ~ 0
SIG_IN
Text Notes 4700 1850 0 50 ~ 12
Positive-only feedback injection
Text Notes 4700 2200 0 45 ~ 0
D2 cathode -> SIG_IN, anode -> Rinj/PULSE_OUT
$Comp
L MCP6022 U1
U 3 1 6600000F
P 8850 3900
F 0 "U1" H 8808 3946 50  0000 L CNN
F 1 "MCP6022" H 8808 3855 50  0000 L CNN
F 2 "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm" H 9050 4000 50  0001 C CNN
F 3 "" H 8850 3900 50  0001 C CNN
	3    8850 3900
	1    0 0 -1
$EndComp
Wire Wire Line
	8850 3700 8850 3450
Text Label 8850 3450 1 50 ~ 0
+3V3
Wire Wire Line
	8850 4100 8850 4350
Text Label 8850 4350 3 50 ~ 0
GND
$Comp
L C C2
U 1 1 66000010
P 9400 3900
F 0 "C2" H 9515 3946 50  0000 L CNN
F 1 "100nF" H 9515 3855 50  0000 L CNN
F 2 "Capacitor_SMD:C_0603_1608Metric" H 9438 3750 50  0001 C CNN
F 3 "" H 9400 3900 50  0001 C CNN
	1    9400 3900
	1    0 0 -1
$EndComp
Wire Wire Line
	9400 3750 9400 3500
Text Label 9400 3500 1 50 ~ 0
+3V3
Wire Wire Line
	9400 4050 9400 4300
Text Label 9400 4300 3 50 ~ 0
GND
Text Notes 9225 4550 0 45 ~ 0
Place C2 close to U1 pins 8/4
$Comp
L Conn_01x02 J3
U 1 1 66000011
P 10100 3950
F 0 "J3" H 10180 3892 50  0000 L CNN
F 1 "POWER" H 10180 3801 50  0000 L CNN
F 2 "Connector_PinHeader_1x02_P2.54mm_Vertical" H 10100 3900 50  0001 C CNN
F 3 "" H 10100 3900 50  0001 C CNN
	1    10100 3950
	1    0 0 -1
$EndComp
Wire Wire Line
	9900 3900 9700 3900
Text Label 9700 3900 2 50 ~ 0
+3V3
Wire Wire Line
	9900 4000 9700 4000
Text Label 9700 4000 2 50 ~ 0
GND
Text Notes 900 5050 0 60 ~ 12
Design equations / notes
Text Notes 900 5250 0 50 ~ 0
VREF = 3.3 V * 1.00k / (64.9k + 1.00k) = 50.1 mV.
Text Notes 900 5400 0 50 ~ 0
VBIAS = 1.65 V. With an ~3.3 V A1 step, A2 switches when RC_NODE decays through 1.65 V.
Text Notes 900 5550 0 50 ~ 0
t = -R1*C1*ln(VBIAS/VSTEP) ~= R1*C1*ln(2) = 0.693*72k*10nF ~= 499 us.
Text Notes 900 5700 0 50 ~ 0
R5 (Rinj) = 100k is a starting value only: the actual upward injection depends on the source impedance driving SIG_IN.
Text Notes 900 5850 0 50 ~ 0
R2 hysteresis is marked DNP because its effect also depends on the source impedance. Fit only if needed for noisy threshold crossings.
Text Notes 900 6000 0 50 ~ 0
MCP6022 is used as requested (two op-amps, not dedicated comparators). Keep input/output within the device data-sheet limits.
$EndSCHEMATC

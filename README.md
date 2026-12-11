# OpenManeki

<p align="center">
  <img src="images/OpenManeki_Logo.webp" alt="OpenManeki logo" width="220">
</p>

**An open-source, ultra-low-power electromagnetic pendulum driver for the next generation of beckoning cats.**

<p align="center">
  <img src="images/FriendlyArrival.webp" alt="Friendly Arrival – OpenManeki alien figurine with a moving arm" width="420">
</p>

## The idea

OpenManeki emerged from the GaudiLabs research project [Zero-Power-Indicator (ZPI)](https://github.com/GaudiLabs/Zero-Power-Indicator-ZPI), exploring low- and zero-power indicators, and from research into the origins of anarchism in the early Swiss watchmaking industry.

An estimated 100 million or more *maneki-neko* (literally "beckoning cats") have been produced worldwide. These traditional Japanese figurines with a raised paw are commonly displayed in shops and homes as good luck charms to attract wealth, customers and prosperity.

**Time to make it open-source.**

## How it works

OpenManeki uses an ATtiny85 to sense and drive an electromagnetic pendulum using a single coil connected to PB3.

- **Low-power wake-up:** Sleeps in `PWR_DOWN` until an external comparator on PB4 (`PCINT4`) detects an incoming coil induction pulse. A compile-time option allows the use of the internal analog comparator instead.
- **Peak-timed kick:** Samples the coil waveform via `ADC3` and applies a short drive pulse just after the induction peak.
- **Watchdog dead-time:** Returns to `PWR_DOWN` for approximately 125 ms after each pulse to ignore coil ringing and the departing magnet.
- **Auto-adaptation:** After a warm-up period, gradually reduces the drive pulse width over pairs of swings until the amplitude starts to drop, then locks in the setting. Includes anti-stall recovery and resets after idle.

## Electronics

![OpenManeki ATtiny85 pendulum driver schematic](images/Schematic.png)

## From mechanism to figurine

I developed a SolidWorks model to test the pendulum mechanism and electronics, followed by a Blender toolset and workflow for creating custom OpenManeki figurines.

<p align="center">
  <img src="images/TestStage.webp" alt="Electromagnetic pendulum mechanism on the development test stand" width="340">
</p>

## Low Power consumption

The current circuit consumes approximately **100 µA** on average. Clocking the microcontroller down to 128 kHz could potentially reduce this to **below 20 µA**.

That is 200 times less current than a conventional LED running at 20 mA, or more than 1,000 times less at the projected current consumption.

At 10 µA per figurine, **2,000 beckoning cats could run on the same current as a single glowing LED.**

## Related research

[GaudiLabs – Zero-Power-Indicator (ZPI)](https://github.com/GaudiLabs/Zero-Power-Indicator-ZPI)

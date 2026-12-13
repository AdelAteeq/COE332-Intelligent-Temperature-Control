# Intelligent Temperature Control — ATmega328P

**Domain:** Embedded Systems · **Status:** Academic simulation

An AVR C temperature controller that reads an LM35 through ADC0, displays temperature and target values on an LCD, and controls fan and heater outputs using hysteresis.

> [Report](COE332_Report.pdf) · [Circuit schematic](Circuit_Schematic.pdf) · [Complete project](COE332_Proteus.zip)

## Technologies

ATmega328P · AVR C · LM35 · ADC · LCD · Proteus 8.13

## Architecture

```text
LM35 → ADC0 (internal 1.1 V reference) → Temperature calculation
                                      → Hysteresis control → Fan / Heater
Buttons → Target adjustment           → LCD status
```

The control logic retains its previous state within the configured hysteresis band, avoiding repeated switching near the target.

## Repository Contents

| File | Purpose |
| --- | --- |
| [main.c](main.c) | AVR firmware and peripheral control |
| [control.h](control.h) | Temperature control logic |
| [temperature.hex](temperature.hex) | Compiled firmware |
| [Climate.pdsprj](Climate.pdsprj) | Proteus project |
| [COE332_Proteus.zip](COE332_Proteus.zip) | Complete archive including build scripts, traces and 12 screenshots |

## Getting Started

1. Download and extract the complete project archive.
2. Open `Climate.pdsprj` in Proteus 8.13 with `temperature.hex` in the same folder.
3. Start the simulation and adjust the LM35.
4. Buttons from top to bottom are MODE, UP and DOWN. Press MODE to edit the target and again to exit.

## Results & Validation

Observed simulation behavior at a 20 °C target:

| LM35 setting | Fan | Heater |
| --- | --- | --- |
| 17 °C | Off | On |
| 20 °C rising | Off | On |
| 23 °C (23.1 °C displayed) | On | Off |
| 20 °C falling | On | Off |
| 17 °C on return | Off | On |

The previous state is retained from 18 through 22 °C inclusive.

## Limitations & Next Steps

Results are from simulation only. Physical hardware calibration, electrical verification and long-duration operation remain unverified. Refer to the schematic for the circuit implementation; driver terminology in the source comments should be reconciled with the schematic before hardware deployment.

## Author

[Adel Bin Ateeq](https://github.com/AdelAteeq) · COE332, Qassim University

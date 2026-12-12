# COE332 · Intelligent Temperature Control

An ATmega328P reads an LM35 through ADC0 using the internal 1.1 V reference. The LCD shows the temperature, target and output states. A ULN2003A drives the fan and heater lamp.

## Run the simulation

Download and extract [the complete project](COE332_Proteus.zip). Open Climate.pdsprj in Proteus 8.13 with temperature.hex in the same folder. Start the simulation and adjust the LM35. The buttons from top to bottom are MODE, UP and DOWN. Press MODE to edit the target and again to exit.

## Observed behavior at a 20 °C target

| LM35 setting | Fan | Heater |
|---|---|---|
| 17 °C | Off | On |
| 20 °C rising | Off | On |
| 23 °C (23.1 °C displayed) | On | Off |
| 20 °C falling | On | Off |
| 17 °C on return | Off | On |

The controller retains its previous state from 18 through 22 °C inclusive. The archive includes the firmware, build scripts, test traces, 12 screenshots, schematic and report. Results are from simulation only.

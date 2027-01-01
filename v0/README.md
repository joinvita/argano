# Argano version 0

The first complete design. **Nobody has built it**, so every number is a calculation. Read [SAFETY.md](../SAFETY.md) and
[KNOWN_ISSUES.md](KNOWN_ISSUES.md) before you spend money.

- **Motor:** StepperOnline A6 servo, 1 kW, with its drive, through a 5:1 planetary gearbox.
- **Drum:** 43 mm, grooved, one layer of 3 mm rope. It slides along its shaft as it turns, because its groove runs through a fixed bronze nut.
- **Exit:** two steel rollers in a nose that turns through 360 degrees.
- **Frame:** four aluminium plates, clamped to a 75 mm rack upright with four M10 bolts and a pin.
- **Control:** ESP32-S3 over RS485, used from a 2.8 inch touch screen or a phone.

| Path | What |
|---|---|
| [BUILD.md](BUILD.md) | Buying, making and assembling |
| [WIRING.md](WIRING.md) | Connections and the enable circuit |
| [COMMISSIONING.md](COMMISSIONING.md) | First power-up, in stages |
| [KNOWN_ISSUES.md](KNOWN_ISSUES.md) | What is assumed, missing or unproven |
| [BOM.md](BOM.md), [bom.csv](bom.csv) | Parts and prices |
| [assembly/](assembly/) | The whole machine as one STEP file |
| [preliminary/](preliminary/) | Review drawings and cabinet layout |
| [made-parts/](made-parts/) | STEP files of the metal parts, with materials and fits |
| [printed-parts/](printed-parts/) | STL and STEP files of the covers |
| [print-plates/](print-plates/) | The covers laid out for printing (3MF) |
| [cad/](cad/) | Editable source of the model |
| [firmware/](firmware/) | The program, the phone page and the tests |
| [display/](display/) | The touch screen's program and its tests |

![Section through the machine: motor, gearbox, shaft, drum and controller in one line](../docs/img/section.webp)

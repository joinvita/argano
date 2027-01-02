<p align="center"><img src="docs/img/hero.webp" alt="Argano: a dark, slim box with a screen, a swivelling rope exit, a bar handle and a red stop button. CAD picture" width="100%"></p>

<h1 align="center">Argano</h1>
<p align="center"><b>An open-source digital cable machine: 100 kg in sets, for about €1,070 in parts.</b><br>
<a href="v0/BUILD.md">Build</a> · <a href="v0/BOM.md">Parts &amp; cost</a> · <a href="v0/firmware/">Firmware</a> · <a href="docs/mechanics.md">Mechanics</a> · <a href="docs/roadmap.md">Roadmap</a> · <a href="SAFETY.md">Safety</a></p>

An industrial servo motor turns a rope drum through a gearbox, and software sets the resistance. It hangs on a rack upright and
is controlled from its own touch screen or a phone. *Argano* is Italian for winch.

> **Status: a design that nobody has built.** The CAD is complete, the firmware compiles and passes its tests against a
> simulated motor and rope, and the parts that carry load pass hand calculations or a simulated load test. Nothing has been made, wired or load-tested, so every
> number here is a calculation and not a rating.
>
> **This machine runs on mains voltage and can pull hard enough to injure you badly.** Read [SAFETY.md](SAFETY.md) first, and
> have someone qualified check the mechanical design and the mains wiring before you build it.

## Version 0 files

| What | Where |
|---|---|
| Build instructions | [v0/BUILD.md](v0/BUILD.md): the order to buy, make and assemble |
| Wiring | [v0/WIRING.md](v0/WIRING.md): data, the enable circuit, emergency stops, brake resistor |
| First power-up | [v0/COMMISSIONING.md](v0/COMMISSIONING.md): in stages, from locked to 100 kg |
| Full 3D model | [argano_full_assembly.step](v0/assembly/argano_full_assembly.step): opens in most CAD programs |
| Preliminary drawings | [14 workshop review sheets and drive cabinet layout](v0/preliminary/) |
| Cheaper first step | [5 kg test rig](v0/test-rig/): the real motor and electronics on a board, to try the feel and a two-layer drum |
| Metal parts | [v0/made-parts/](v0/made-parts/): a STEP of each, with materials and proposed fits |
| Printed covers | [v0/printed-parts/](v0/printed-parts/): STL and STEP, and [ready print plates](v0/print-plates/) (3MF) |
| Firmware | [v0/firmware/](v0/firmware/): for the ESP32-S3, with the phone page and tests |
| Screen | [v0/display/](v0/display/): the program for the touch screen |
| Parts list | [v0/BOM.md](v0/BOM.md) ([CSV](v0/bom.csv)) |
| Known issues | [v0/KNOWN_ISSUES.md](v0/KNOWN_ISSUES.md): what is assumed, missing or unproven |

## Build it in this order

1. **Read the warnings.** [SAFETY.md](SAFETY.md) and [v0/KNOWN_ISSUES.md](v0/KNOWN_ISSUES.md).
2. **Buy the electronics only.** Confirm that the servo kit is the RS485 version, 220 V, without brake.
3. **Test on a table.** Flash the [firmware](v0/firmware/) and do stage 0 of [commissioning](v0/COMMISSIONING.md). In this stage the firmware asks the motor for no torque.
4. **Measure the real motor and gearbox.** Compare them with the model before you pay for metal: they follow the maker's drawings, but nobody has measured the parts.
5. **Order the metal and print the covers.** [v0/made-parts/](v0/made-parts/) and [v0/printed-parts/](v0/printed-parts/).
6. **Assemble and wire it.** [v0/BUILD.md](v0/BUILD.md) and [v0/WIRING.md](v0/WIRING.md).
7. **Raise the weight in stages.** 5, 20, 45, then 100 kg, with the checks at each stage.

<p align="center"><img src="docs/img/inside.webp" alt="CAD picture without the covers: motor and gearbox on the left, drum in an aluminium frame, rope exit in front, controller on the right" width="100%"></p>

| | |
|---|---|
| ![The drum on its shaft, the bronze nut that guides it and the rope exit in front](docs/img/drum-and-exit.webp) | ![Front, back, underside and end view](docs/img/views.webp) |

<sub>All pictures are CAD renders. The screen is optional: the phone page includes additional controls for curves, damping, saved profiles and analysis.</sub>

## The screen

<p align="center"><img src="docs/img/screen.webp" alt="Six pages of the touch screen: choosing a weight, holding start, a set with reps and weight, a heavier weight waiting, the resistance modes, and rowing" width="90%"></p>

A 2.8 inch touch screen on the front sets the weight (swipe, tap or one of three presets), the mode and a rep limit, and shows the set.
Starting needs a held press. STOP works the moment you touch it. These pictures come from the real screen program, run on a computer.

## What it does

- **Up to 100 kg in software.** About 75 kg for as long as you like, 100 kg for sets. Held still, 100 kg eases to about 68 kg after some 30 s to protect the motor.
- **Resistance modes.** Constant, eccentric (heavier on the way back), chain, band, reverse chain, mountain, lighter return, rowing, ski, sled pull, damper and custom curves, with a separate curve for the way back if you like. Chain and band add weight towards the top and reverse chain takes it away, over your own range: the first rep measures it. See [modes](v0/firmware/README.md#modes).
- **Training tools on the phone.** Plan workouts with a rest timer, share them as files, keep several users apart, and follow your progress and speed zones. Save exercise profiles locally, review range, speed, estimated power and speed loss per rep, and simulate assistance without changing the pull.
- **A rope that always leaves from the middle.** The groove in the drum is also the screw that slides it along its shaft, so there is no separate rope guide to drive.
- **Adjustable position.** It mounts level or upright on a 75 mm rack upright, and the exit turns to follow the pull.
- **Local control.** Use the screen, or your phone: the machine makes its own Wi-Fi network and serves the page. There is no account, app or cloud.
- **A motor that needs a heartbeat.** If the controller stops for any reason, its pulses stop and the motor switches off.

## The numbers

| | |
|---|---|
| Resistance | 75 kg continuous, 100 kg in sets (calculated) |
| Rope travel | 2.35 m default software trip, adjustable down to 0.8 m. Allow for overrun |
| Size | 563 x 129 x 130 mm, without the rope exit and stop button |
| Weight | About 16 kg, without the drive box and handle |
| Motor | 1 kW StepperOnline A6 servo, 5:1 planetary gearbox |
| Controller | ESP32-S3, RS485 to the drive |
| Power | 230 V single phase |
| Parts cost | About €1,070, mostly estimates; about €455 of that is machined metal |

## Three projects, one machine

Argano combines ideas from three open projects. This is what each contributed:

| | [Joulvo Open](https://github.com/TrentIndeed/Joulvo-Open) | [Open Workout System](https://github.com/openworkoutsystem/digital_weight_device) | [DIY electric cable machine](https://github.com/ChrGri/DIY_ELECTRIC_CABLE_MACHINE) | **Argano** |
|---|---|---|---|---|
| Motor and drive | Hobby motor, ODrive Pro | 2 motors, 2 ODrives | Industrial A6 servo kit | **A6 servo kit, 1 kW** |
| Gearing | None | Planetary on one motor | None | **5:1 planetary** |
| Power | Battery | Battery | Mains | **Mains** |
| Controller | Raspberry Pi and ESP32 | 2 x ESP32 | ESP32 | **One ESP32**, and one in the screen |
| What Argano uses | The control core, and its slim look as a guide | Rowing, and easing into a heavier weight | The idea of an industrial servo with an ESP32 | |

The comparison describes those projects as they were on January 1, 2027. Argano is a separate project, and none of their makers
has checked or endorsed it. Credits and licences are in [CREDITS.md](CREDITS.md).

## In this repository

| Path | What |
|---|---|
| [v0/](v0/) | Everything for building version 0 |
| [docs/](docs/) | [Mechanics](docs/mechanics.md), [firmware setup](docs/firmware-setup.md), [printing](docs/printing.md), [modifying](docs/modifying.md), [roadmap](docs/roadmap.md) and the pictures |
| [tools/sizing.py](tools/sizing.py) | Calculates force and speed for other gear ratios and drums |
| [tools/strength.py](tools/strength.py) | Hand calculations of the parts that carry load |
| [SAFETY.md](SAFETY.md) | Read before building or powering anything |
| [CONTRIBUTING.md](CONTRIBUTING.md) | How to help |
| [CREDITS.md](CREDITS.md), [LICENSE.md](LICENSE.md), [LICENSES/](LICENSES/) | Sources and licences |

## Licence

Hardware under CERN-OHL-S-2.0, documentation under CC BY-SA 4.0, firmware under GPL-3.0 with two MIT files
and one font under the OFL. Details are in
[LICENSE.md](LICENSE.md).

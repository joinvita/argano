# Mechanics

The [3D model](../v0/assembly/argano_full_assembly.step) holds every size. This page says why, and what is not proven.

![The drum on its shaft, with the follower behind it and the rope exit in front](img/drum-and-exit.webp)

| | |
|---|---|
| Body | 563 x 129 x 130 mm without rope exit and stop button; about 16 kg without the drive box and handle |
| Motor | 80 mm frame, 1 kW, 3.18 N·m rated, 11.13 N·m peak |
| Gearbox | 5:1, 90 mm, 22 mm shaft, 75 N·m max permissible (21 N·m at 100 kg, 56 N·m at the motor's peak) |
| Drum | 40 mm outside, grooved 3.5 mm pitch for 3 mm rope, **one layer only** |
| Rope on the drum | 2.5 m = 18.5 turns, plus about 2 that never unwind, and a knot in the right flange |
| Shaft | 20 mm, in its own 6007 and 6203 bearings, so the gearbox does not carry the rope's pull |
| Rope exit | Turns through 360 degrees in two 6812 bearings; two 32 mm rollers |
| Mount | 75 x 75 mm upright, four M10 bolts and a 15.5 mm pin in the rack's own hole. The bolts form a square, so it also mounts vertically |

## Load tests (simulated, one part at a time)

Both use the motor's peak, 264 kg at the rope (2590 N), which is what it could do if the firmware's limit failed. Target: at least 1.5 times before the metal yields.

| Part | Estimated margin | Note |
|---|---|---|
| Drum shaft | 2.1 | Weakest at the middle, under the drum. A hand calculation agrees (181 against 194 MPa) |
| Rope exit, pulled 90 degrees sideways | 7.8 | |

Not tested: plates, bolts, keys, the clamp on your rack, wear, metal fatigue over years, and the blow of a dropped handle on the exit. Have someone qualified check the design before it is built.

## Rules

- **The drum slides on its key under load.** Grease it, and look at the key, the follower's teeth and the groove after every few sessions at first.
- **No printed parts in the load path.** Printed covers are fine. The motor cover is ASA, because PETG softens too close to a hot motor's temperature.
- **Lock the roller pins** with their two M5 set screws.
- **Earth the back plate** at its M5 hole.
- **Bolt the rack down.** At 100 kg the machine pulls the rack over as hard as it pulls you.
- **The machine is heavy.** Two people hang it: pin first, then the four bolts. Keep the bolts in while the pin carries it.

Other sizes: `python3 tools/sizing.py --ratio 4`. Change `GEAR_RATIO` and `DRUM_RADIUS_M` in [machine_config.h](../v0/firmware/include/machine_config.h) to match.

## Why these parts

1. **The servo kit is the bargain.** About €165 buys the motor, drive, encoder and cables.
2. **The gearbox makes it a 100 kg machine.** For about €115 it multiplies the force by five, and it keeps the body slim because motor, gearbox and drum share one line.
3. **The drum moves, and the rope exit stays put.** That saves a second screw, a carriage and its drive.
4. **Left out to save money:** battery, charger, Raspberry Pi and a second motor.

The machined metal is now the largest cost. A lathe and a mill would cut most of it.

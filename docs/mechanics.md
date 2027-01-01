# Mechanics

The [3D model](../v0/assembly/argano_full_assembly.step) holds every size. This page says why, and what is not proven.

![The drum on its shaft, with its bronze nut, the nut's bracket and the rope exit](img/drum-and-exit.webp)

| | |
|---|---|
| Body | 563 x 129 x 130 mm without rope exit and stop button; about 16 kg without the drive box and handle |
| Motor | 80 mm frame, 1 kW, 3.18 N·m rated, 11.13 N·m peak |
| Gearbox | 5:1, 90 mm, 22 mm shaft, 75 N·m max permissible (21 N·m at 100 kg, 56 N·m at the motor's peak) |
| Drum | 43 mm outside, grooved 3.5 mm pitch for 3 mm rope, so the rope's middle runs at 21.5 mm. **One layer only** |
| Drum guide | A fixed bronze nut, 3.6 turns, in the empty groove beside the rope. The drum screws itself sideways through it |
| Rope on the drum | 2.5 m = 18.5 turns, plus about 2 that never unwind, and a knot in the right flange |
| Shaft | 20 mm, in its own 6007 and 6203 bearings, so the gearbox does not carry the rope's pull |
| Rope exit | Turns through 360 degrees in two 6812 bearings; two 32 mm rollers |
| Mount | 75 x 75 mm upright, four M10 bolts and a 15.5 mm pin in the rack's own hole. The bolts form a square, so it also mounts vertically |

## Strength

`python3 tools/strength.py` does these hand calculations. "100 kg" is the firmware's limit. "264 kg" is the motor's peak, in case that
limit fails. The numbers say how many times stronger a part is than it needs to be: 1.5 or more is the target.

| Part | 100 kg | 264 kg |
|---|---:|---:|
| Shaft, one pull | 5.6 | 2.1 |
| Shaft, metal fatigue after millions of turns | 1.9 | does not last |
| Groove walls of the drum | 110 | 42 |
| Nut bracket's two M6 screws | 11 | 4.3 |
| Shaft bearings: 6203 / 6007 | 8.2 / 25 | 3.1 / 9.6 |
| Exit bearings, rope pulled 90 degrees sideways | 3.1 | 1.2: they would dent |
| Clamp plate, bolts at 25 N·m | 2.7 | 2.7 |
| Clamp bolts, sideways pull | 41 | 16 |
| Grip on the upright against sliding | 15 | 5.8 |
| Rope with a knot, which costs half its strength | 5.1 | 1.9 |

Three parts also went through a simulated load test, one at a time, at the motor's peak:

| Part | Margin | Note |
|---|---:|---|
| Drum shaft | 3.2 | 200 MPa at most, against 650 MPa for 42CrMo4 +QT. The simulation leaves out part of the keyways' effect, so trust the 2.1 above |
| Rope exit, pulled 90 degrees sideways | 7.8 | |
| Nut bracket | 6.2 | With 1,200 N of side thrust; the calculation gives 900 N |

**Friction of the sliding drum.** The keys and nut must move the drum under load. With grease that costs about 5% of the pull, as an
estimate: a 100 kg setting would feel like 105 kg on the way out and 95 kg on the way back, before gearbox friction. Nobody has measured it.

**A dropped handle.** The motor's rotor feels like about 12 kg at the rope. Let go 10 cm from the exit, it used to arrive at 1.2 m/s,
with a blow of about 4,000 N in the rope. The firmware now lowers the drive's speed limit near the exit, so it arrives at 0.3 to 0.4 m/s
in the simulation: about 1,000 to 1,400 N. This relies on the real drive braking as its manual describes.

Not calculated: wear, your rack, and the welds or castings of bought parts. Have someone qualified check the design before it is built.

## Rules

- **The drum slides on its keys under load.** Grease the keys and the nut, and look at them and the groove after every few sessions at first. Have the drum hard-anodised.
- **Tighten the clamp bolts to 25 N·m.** The full torque of a grade 8.8 bolt would bend the clamp plate almost to its limit.
- **No printed parts in the load path.** Printed covers are fine. The motor cover is ASA, because PETG softens too close to a hot motor's temperature.
- **Lock the roller pins** with their two M5 set screws.
- **Earth the back plate** at its M5 hole.
- **Bolt the rack down.** At 100 kg the machine pulls the rack over as hard as it pulls you.
- **The machine is heavy.** Two people hang it: pin first, then the four bolts. Keep the bolts in while the pin carries it.

Other sizes: `python3 tools/sizing.py --ratio 4`. Change `GEAR_RATIO` and `DRUM_RADIUS_M` in [machine_config.h](../v0/firmware/include/machine_config.h) to match.

## Why these parts

1. **The servo kit is the bargain.** About €165 buys the motor, drive, encoder and cables.
2. **The gearbox makes it a 100 kg machine.** For about €115 it multiplies the force by five, and it keeps the body slim because motor, gearbox and drum share one line.
3. **The drum moves, and the rope exit stays put.** The rope's own groove is the screw, which saves a second one, a carriage and its drive.
4. **Left out to save money:** battery, charger, Raspberry Pi and a second motor.

The machined metal is now the largest cost. A lathe and a mill would cut most of it.

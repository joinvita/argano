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
| Rope on the drum | 2.35 m default trip, about 3.35 nominal turns left at the trip, knot in right flange |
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
| Exit bearings, rope pulled 90 degrees sideways | 3.1 | 1.2: below target |
| Clamp plate, bolts at 25 N·m | 2.7 | 2.7 |
| Clamp bolts, sideways pull | 41 | 16 |
| M10 threads, 11 mm nominal engagement | 36.7 | 13.9 |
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
with a blow of about 4,000 N in the rope. The firmware now reduces the speed limit over the last 36 cm.
At 100 kg, the simulator adds 1 ms to each reply and halves available payout braking. Across seven release distances
(6 to 50 cm), four bus timings and both motor directions, the highest arrival speed was 0.375 m/s.
A separate 22 ms delay test checks shutdown, with no speed guarantee once communication fails.
The model assumes immediate speed regulation and a 12.5 kg equivalent mass. Measure actual response before relying on it.

Not calculated: wear, your rack, and the welds or castings of bought parts. Have someone qualified check the design before it is built.

## Thermal model

The firmware counts the fraction of an estimated overload allowance used. At or below rated torque the estimate
cools in proportion to the unused torque, reaching zero cooling at rated torque. Above rated and through 115%,
it charges 1/300 per second, using the first available estimate throughout the unknown range. Above 115% it
interpolates rates between the drive graph points. The cooling time of 240 s at idle remains unmeasured.
Every boot assumes 100% used. Cooling requires recent torque readings. Heavy requests stay locked until
the estimate falls to 35% or less, about 156 s at zero load. The model cannot establish actual motor temperature.
During recovery lighter sets are allowed subject to the normal sensor checks. Above 85%, an overload stops them.
The peak of each resistance curve counts for admission and heavier settings. During thermal easing the ceiling
falls by up to 12.5 kg/s toward 68 kg and constrains the curve output including friction compensation.

After initial recovery, heavy sets ease above 65% and stop above 85%. Run `python3 tools/sizing.py --set-kg 80` for constant-torque
estimates. Starting heat, the ramp, friction, motion and drive feedback all affect elapsed time.
The 300 s allowance is a firmware assumption, not a measured trip time.

## Exit bearing option

Run `python3 tools/exit_and_rope.py` to compare the current 6812 pair with an opposed **back-to-back**
angular-contact pair. The candidate uses two [Schaeffler 71812-TN bearings](https://www.industrial.cz/documents/16uj000101/cs/71812-tn.pdf)
(60 × 78 × 10 mm, 40°). The envelope fits the nominal seats. The CAD and parts list still describe the 6812 design.

| Dimension along the exit axis | Current | Candidate |
|---|---:|---:|
| Rear and front bearing seats, mm | 42–52 and 56–66 | 42–52 and 56–66 |
| Effective support positions, mm | 47 and 61 | 18.1 and 89.9 |
| Effective span, mm | 14 | 71.8 |
| Front radial reaction at peak side pull | 9.71 kN | 2.93 kN |
| Rear radial reaction, opposite direction | 7.12 kN | 0.35 kN |

The roller puts the transverse load at 99.5 mm. The idealized pressure centres are 33.9 mm outward from each
inward face (52 and 56 mm), consistent with 5 + 34.5 × tan(40°). The longer moment arm reduces radial
reactions. The axial component of the rope force still acts on the assembly. These numbers **do not establish
a combined-load margin**. Even the current 11.4 kN static rating is an assumption. For example,
[ZKL lists 8.8 kN for its 61812-2RS](https://www.zkl.cz/en/p/61812-2RS).

**Do not substitute these bearings in the build instructions.** Before releasing a revision, have the supplier
verify the pressure centres, equivalent loads, life, alignment and [preload arrangement](https://www.skf.com/uk/products/thin-section-bearings/introduction-thin-section/selecting-the-bearing-type).
Check the 65 mm inner shoulders and 72 mm housing shoulder against the bearing drawing, including fillets.
Resolve the 0.1 mm nominal gap between the spigot end and retaining ring, specify spacer tolerances and retention,
and provide grease and dust protection for the open pair. Verify swivel torque, end play and side loading on a fixture.

## Rope retention

The model starts the drum at 79.1 mm. Its last groove centre is at −102.725 + 27.5 × 3.5 = −6.475 mm
relative to the drum. That gives about 20.75 turns to the exit at home. Using the assembly's 135.09 mm per
turn leaves **3.35 nominal turns at the default 2.35 m trip** and about 183 mm before two turns.
At the CAD motion endpoint of 2.5 m there are 2.24 turns and just 33 mm before two turns.
The drawing shows the kinematic range. Set the [software trip](firmware-setup.md#settings) to suit measured travel.
Actual seating, the flange transition, stretch and packing can consume that reserve. A travel fault releases
torque and cannot stop a person pulling farther. Check actual wraps over the full stroke and expected overrun
before powered use. Do not count the partial turn into the flange as a full wrap.

The [capstan relation](https://engineeringstatics.org/pdf/statics.pdf#page=348) gives the minimum tail tension at
impending slip, T × exp(−2πμN), for N turns. These friction values are examples, not measurements of greased UHMWPE.

| Assumed friction μ | Minimum tail force at peak, two turns | Whole turns for a 2:1 tension ratio |
|---:|---:|---:|
| 0 | 2,588 N | Impossible |
| 0.02 | 2,013 N | 6 |
| 0.05 | 1,381 N | 3 |
| 0.08 | 947 N | 2 |
| 0.10 | 737 N | 2 |

A 2:1 ratio is an illustration, not a design requirement. Actual tail tension can be higher. Take no friction
credit in the strength check. Verify the termination for the full load, including shock, with the rope supplier.
Check for pull-through, creep, abrasion and clearance in the 10 mm diameter, 6 mm deep recess. The assumed
50% knot efficiency still needs testing.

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
   The [5 kg test rig](../v0/test-rig/) tries a simpler drum with two rope layers, fixed to the gearbox. If it winds well close to the exit, the nut, its bracket and the long shaft could go.
4. **Left out to save money:** battery, charger, Raspberry Pi and a second motor.

The machined metal is now the largest cost. A lathe and a mill would cut most of it.

## Rack-unit mass budget

The 16 kg figure excludes the drive box and handle and has not been verified on a scale.
Run `uv run --with cadquery-ocp-novtk tools/mass.py` to integrate nominal STEP solids
using the quantities and materials in the parts lists. Bought components are excluded.
Use weighed or sliced prints and actual motor and gearbox masses before setting a final target.

| Group | Calculated kg |
|---|---:|
| Back and front plates | 3.738 |
| Shaft, drum, bronze nut and nut bracket | 1.422 |
| Other machined parts | 2.271 |
| All machined parts | 7.431 |
| Printed shells and bracket at solid density | 0.784 |

A first design target is 14 kg. Two changes worth investigating are:

- A 20% mass reduction across the front and back plates would save 0.75 kg. Compare ribbed
  or pocketed alternatives with the original stiffness, alignment and fatigue performance
  under sideways pull, motor peak, rack preload and all mounting orientations. Preserve
  the clamp threads, earthing point and bearing seats. No cut pattern is approved.
- The rig drum is about 0.234 kg. Substituting it for the four sliding-drive parts would
  save 1.19 kg before any additional support or guarding. This is a mass comparison only.
  The 5 kg rig has no full-load rating. Verify winding, retained wraps, shaft overhang,
  bearing life, braking and termination before considering a full-load variant.

These estimates concern carrying and mounting the machine. Removing stationary metal
does not reduce reflected motor inertia at the handle.

See the [front and back plate comparison](../v0/preliminary/plate-study/README.md)
for the simulated trade-offs. The original plates remain the build reference.

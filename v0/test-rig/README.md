# 5 kg test rig

![The rig: motor and gearbox on a steel angle, a guarded drum, and a rope exit that bolts down at four distances](../../docs/img/test-rig.webp)

The machine's real motor, gearbox, electronics and firmware on a plywood board, held to 5 kg. It answers three questions before you pay for the machined frame:

1. **Does the start of a rep feel like a weight or like a flywheel?** The motor and gearbox feel like about 12.6 kg of moving mass on the first rope layer and 10 kg on the second (calculated).
2. **Does the rope wind neatly in two layers without a guide, and how close can the exit be?** If it works close to the exit, the sliding drum, bronze nut, nut bracket and long shaft can go.
3. **Do stopping, letting go and the emergency stop behave as they do in the simulated tests?**

**Nobody has built it.** It is not a training machine. Never raise it above stage 1: the firmware refuses to build for it. Mains voltage is involved: read [SAFETY](../../SAFETY.md) and have an electrician do or check the mains side. Have someone qualified check the design before you build it.

## What it costs

About **€729** in total. About **€260** of that is for the rig alone, and the rest goes into the machine later. Only the motor and gearbox prices come from a shop. The others are estimates, so get a quote for the drum first. Full list: [parts.csv](parts.csv).

| Buy in this order | € | What you learn before spending more |
|---|---:|---|
| 1. Gearbox, rope and handle, drum, brackets, bush, board, screws, guard, clamps | 422 | Question 2, by hand, without any electricity |
| 2. Motor and drive, ESP32 and its parts, emergency stops, mains parts, metal enclosure | 307 | Questions 1 and 3 |

If you would rather test the electronics first, swap the two. The external brake resistor and the screen are not needed at 5 kg.

## Parts to make

| Part | Drawing | STEP | Made from |
|---|---|---|---|
| Two-layer drum | [drum.svg](drawings/drum.svg) | [drum.step](parts/drum.step) | Aluminium, turned |
| Gearbox bracket | [gearbox_bracket.svg](drawings/gearbox_bracket.svg) | [gearbox_bracket.step](parts/gearbox_bracket.step) | Steel angle 120 × 120 × 10, 140 long |
| Exit bracket | [exit_bracket.svg](drawings/exit_bracket.svg) | [exit_bracket.step](parts/exit_bracket.step) | Same bar, 100 long |
| Exit bush | [exit_bush.svg](drawings/exit_bush.svg) | [exit_bush.step](parts/exit_bush.step) | POM-C, turned |
| Base board | [base_board.svg](drawings/base_board.svg) | [base_board.step](parts/base_board.step) | 24 mm birch plywood |
| Drum guard | none | [STL](parts/drum_guard.stl), [STEP](parts/drum_guard.step) | PETG, 3 walls, 25% infill. Carries no load |

Everything together: [test_rig_assembly.step](test_rig_assembly.step). The source of the model is in [cad/](cad/). The threads in the STEP files may be plain holes: go by the drawings.

![Section through the gearbox, bracket, drum and guard](../../docs/img/test-rig-section.webp)

**Measure the gearbox when it arrives, before you have anything machined:** pilot Ø80, 4 holes Ø6.5 on Ø100, shaft Ø22 × 37.5 beyond the pilot, key 6 wide, M8 thread in the shaft end. If the key is not in the box, buy one 6 × 6 × 30 mm.

## Build it

1. Drill the board, using the brackets as templates. Press the M10 tee nuts in from below. Write the exit distances on it.
2. Screw the gearbox to its bracket with four M6×20, from the gearbox side: 9 N·m. Bolt the bracket to the board with M10×35 and washers. Check that no screw sticks out underneath.
3. Put the rope through the small hole in the drum from the inside. Tie a stopper knot, pull it into the recess and check with a 20 kg pull that it cannot come through.
4. Slide the drum onto the shaft until it stops. Fit the M8×25 with its washer and medium threadlocker: 20 N·m. The drum must clear the bracket by about 2.5 mm all round.
5. Screw the bush to the exit bracket, with its flange on your side. Bolt the bracket down at 700 mm.
6. Wind the first layer into the groove by hand, towards the gearbox. The rope has to leave over the **top** of the drum. Carry on back over the first layer and count the turns in the second: stop at **9.5**.
7. Thread the rope through the bush and the stop ball. Tie a stopper knot tight behind the ball, on your side, so the ball sits in the bush with those 9.5 turns wound. Fit the carabiner and handle.
8. Clamp the board to a heavy bench with both clamps, one near each bracket. Push and pull on the exit bracket: nothing may move.

Use **2.10 m or less** for the 9.5-turn example. The rig build rejects travel beyond the nominal length of eight usable inner turns plus the outer turns minus one, less 150 mm for overrun. That leaves four of the twelve inner turns on the drum and discounts one outer turn for winding error. Run `python3 tools/rig.py` for ceilings by turn count. At 9.5 turns the calculated ceiling is 2212 mm.

These are provisional allowances. Measure actual payout, worst overrun and retained wraps with power isolated. Shorten travel further for compression, greater winding error, longer stopping distance or more required wraps. Provide an independent travel restraint. The software trip cannot stop a person pulling farther. Samson advises at least 4 wraps, and 8 for its slickest rope, so the knot matters here too. If you move the exit, tie the ball again so the same number of turns stays wound.

## Test 1: winding, by hand, no motor

Motor not fitted, guard off. One person pulls the handle with a luggage scale at about 5 kg. The other lets the drum out and winds it back by turning its flange with both hands, fingers clear of the rope.

Do 20 full trips at each exit distance and film the drum. Start far away, where it should work, and move closer.

| Exit at | Rope angle at the drum's edge | Turns crossed or piled up, in 20 trips | Rope dived into the first layer? | Jumps you can feel |
|---:|---:|---|---|---|
| 700 mm | 1.7° | | | |
| 400 mm | 2.9° | | | |
| 200 mm | 5.9° | | | |
| 100 mm | 11.6° | | | |

Common winch advice is to stay under about 1.5 to 2°, so expect trouble at 200 and 100 mm. The machine as designed has its exit much nearer than 400 mm. So:

- **Neat at 100 mm:** the simple drum can replace the sliding one.
- **Neat only from 400 mm:** it still works if the rope first runs to a pulley further away. That changes the machine's shape.
- **Messy at 700 mm:** keep the sliding drum. This test then saved you the change.

Good winding at 5 kg does not prove 100 kg. A heavier pull presses the outer rope harder into the inner layer.

## Test 2: power, at 5 kg

Fit the motor and the guard. Wire it as in [WIRING](../WIRING.md), with one emergency stop on the board and one in your helper's hand. Earth the gearbox bracket. In `v0/firmware/platformio.ini`:

```ini
build_flags = -std=gnu++17 -Wall -DCOMMISSIONING_STAGE=0 -DPAYOUT_SIGN=0 -DSECOND_LAYER_TURNS=9.5 -DROPE_TRAVEL_MM=2100
```

Work through stages 0 and 1 of [COMMISSIONING](../COMMISSIONING.md), and change the first two flags only when it says so. **Stop after stage 1.** Use your own count for `SECOND_LAYER_TURNS`. The firmware then reads the right rope length and corrects the motor for each layer. Without it the second layer would pull about 10% too little. A turn-count error also shifts estimated travel after the crossover.

Use an exit distance that wound neatly in test 1. Stand beside the rope, never in line with it. Keep fingers, hair and sleeves away from the drum slot and the exit.

| Measure | How | 3 kg | 5 kg |
|---|---|---|---|
| Pull on the second layer | Luggage scale, rope 0.5 m out, moving slowly out / in | | |
| Pull on the first layer | Same, 2 m out | | |
| Start of the rep | Highest reading when you start as fast as in a real rep | | |
| Letting go | 10 cm, then 50 cm out. Film it. Does it arrive gently? | | |
| Stop on the phone | Time until the pull is gone | | |
| Emergency stop | Time until the pull is gone | | |

**How to read the start of the rep.** At 5 kg with about 10 kg of moving mass, a brisk start of 2 m/s² adds about 2 kg for a moment. At 100 kg the same start adds the same 2 kg, so a motor that feels a little sluggish here will matter far less there. Compare it with 5 kg on a normal cable machine.

## What was checked

| Check | Result |
|---|---|
| Parts overlapping in the 3D model | None found |
| Gearbox bracket, motor at its full peak (264 kg at the rope, far above the 5 kg setting) | 107 MPa in S235, 2.2 times below yield, in a simulation |
| Exit bracket, 50 kg jerk both outward and sideways | 42 MPa, 5.6 times below yield, in a simulation |
| Gearbox shaft at the motor's peak | 2,590 N against the maker's 2,985 N radial limit |
| Firmware with two layers, simulated drive | 4.5 to 5.3 kg while moving over both layers at a 5 kg setting; rope length within 8 mm |

Not checked: the knot, the ball, the bush's wear, the plywood and clamps, vibration, and how the rope really lies. `python3 tools/rig.py` prints the rope numbers.

## Offline drivetrain comparison

Run `python3 tools/drivetrain.py --ratios 1 3 5 10 --relief 0.25`. Change `--rotor`, `--gearbox` (input-referred), `--drum` in kg m², `--handle` in kg and `--torque` in N m to compare motors. The equivalent mass is handle mass plus [(rotor inertia + gearbox inertia) × ratio² + drum inertia] / radius². The rotor value is inferred from the previous 12.1 kg estimate. Gearbox inertia defaults to zero because it is unknown. The drum estimate uses the aluminium blank and bore, ignoring the groove and keyway. The handle is assumed to weigh 250 g.

The force simulation balances a 5 kg load, adds a half-sine pulse of 30 N for 400 ms and measures coast over the next two seconds. It compares equal effort, not equal starting speed. Each row assumes a fixed layer, unlimited travel and no speed or drive limits. Rated pull is ideal static gearing only. The virtual column models ideal outward acceleration relief bounded by the load. It ignores sensor delay and stability and exists only in this offline Python tool.

The separate firmware simulator uses a rounded mass estimate for the rig, tests a force pulse and coasting, and runs repeated trips with half-turn and full-turn errors, including a 0.5 mm reduction in outer radius. Those are synthetic cases. The controller's release calibration remains unchanged.

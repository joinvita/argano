# Building version 0

Nobody has done this yet. The order below comes from the 3D model, so expect surprises, and please
[report them](../CONTRIBUTING.md). Keep [argano_full_assembly.step](assembly/argano_full_assembly.step) open while you work.

Left and right are as you stand in front of the machine: motor on the left, stop button on the right.

## 1. Buy and test the electronics

1. Confirm the servo's price, and that the kit is the **RS485**, 220 V version **without brake**. Ask the seller if the drive can read the motor's temperature.
2. Buy the Drive, Control and Safety groups of [BOM.md](BOM.md).
3. Wire them on a table as in [WIRING.md](WIRING.md), with the motor clamped down and nothing on its shaft.
4. Do steps 1 to 5 of stage 0 in [COMMISSIONING.md](COMMISSIONING.md).

Stop here if the drive does not behave as described. You have not paid for any metal yet.

## 2. Check the sizes

| Size | In the model | Measure it on |
|---|---|---|
| Motor | 107.9 mm long, plugs about 20 mm high | Your motor. The motor cover depends on it |
| Gearbox collar (pilot) and bolt circle | 80 mm, 10 mm long, and 100 mm, 4 x M6 | Your gearbox. The motor plate depends on them |
| Gearbox output shaft | 22 mm, with a 6 mm key | Your gearbox. The drum shaft's socket depends on it |
| Screen | Glass 73.1 x 50.5 mm, four holes 60 x 41 mm apart | Your screen, before you print the motor cover and the bracket |
| Rack upright | 75 x 75 mm | Your rack. The clamp bolts depend on it |
| Hole in the upright | 15.5 mm pin | Your rack. The pin and the back plate's hole depend on it |

If something differs, change it first: see [modifying](../docs/modifying.md).

## 3. Make the parts

Order the metal from [made-parts/](made-parts/), and print the covers from [printed-parts/](printed-parts/). Put every metal part
together once without rope or grease. The drum must slide freely along both keys, and turn freely through the whole nut.

## 4. Assemble it

**Shaft and side plates**

1. Press the 6007 bearing into the motor plate, from the drum side.
2. Push the shaft into it from the drum side, until its collar touches the bearing.
3. Lay the two 6 x 6 x 171 mm keys in the shaft's two long grooves and grease them.
4. Put the rope through the small hole in the drum's right flange, from the groove side, and round the hole's edges first. Tie a stopper knot and pull it tight. The knot must sit fully inside the 10 mm recess and must not pass through the hole.
5. Screw the bronze nut to its bracket with four proposed M4 x 20 screws, their heads in the nut's recesses. Check the actual counterbore and usable thread depth first. The nominal engagement is 7.2 mm.
6. Grease the nut. Screw the drum's plain end into it from the nut's side, until the drum sticks out of the bracket.
7. Slide drum, nut and bracket together onto the shaft and keys: bracket first, rope hole on the right.
8. Press the 6203 bearing into the end plate and push it onto the right end of the shaft.

**Back plate**

9. Put the rack pin through the back plate from the front, so that its head sits in the recess. Fit the two M4 x 8 button screws beside it: their heads keep the pin in.
10. Lower the shaft, its two side plates and the nut bracket onto the back plate.
11. Fit the four M8 x 25 countersunk screws from behind, and leave the two M6 x 16 socket screws of the nut bracket finger-tight.
12. Turn the shaft by hand through the drum's whole travel, so that the bracket finds its place. Then tighten its two screws to 8 N·m and turn again. The drum must move sideways without binding. Stop if it does not.

**Rope exit**

13. Press two 6000 bearings into each roller. Fit the rollers in the nose with the two 10 x 60 mm pins, and lock each pin with its M5 set screw.
14. Press the two 6812 bearings into the front plate, one from each side.
15. Push the nose through from the front, with the 4 mm spacer between the bearings. Screw the ring on from behind with three proposed M5 x 14 screws. The nose must turn freely without rattling.

**Close the frame**

16. Wind the rope onto the drum, in the groove and in one layer. With power isolated, count the full wraps remaining at maximum intended extension, including any expected overrun. Require at least two complete wraps and verify the knot stays seated. The default 2.35 m software trip leaves [183 mm nominal reserve](../docs/mechanics.md#rope-retention) before two wraps. Reduce usable travel if necessary. The firmware cannot physically prevent further payout.
17. Lead the free end through the ring and out between the two rollers.
18. Fit the front plate with four M8 x 30 screws.
19. Fit the rubber-covered, steel-cored stop ball, then the swivel and the handle. The ball must be larger than the gap between the rollers.

**Motor, earth and covers**

20. Leave the gearbox and motor off until stage 0 says to fit them. Then push the gearbox shaft and its key into the drum shaft's socket, and fit four M6 x 20 bolts through the gearbox's flange. Turn the motor so that **its plugs face down**: there is no room above it.
21. Connect the earth cable to the M5 hole at the back plate's motor end. Check with a meter that every metal part is connected to earth.
22. Mount the controller and the stop button, and lead the cables through the hole in the end plate.
23. Flash the screen and test it on the table. Put it face down into the recess of the motor cover's window, lay the printed bracket on its back, and fit four M3 x 10 screws gently: they only hold the screen. Lead its cable to the controller, away from the motor's cables.
24. Fit the covers with twelve M4 x 12 screws.

## 5. Hang it on the rack

Bolt the rack to the floor. With two people, put the pin into a hole of the upright. Then fit the clamp plate behind the upright with
four M10 x 100 bolts, grade 8.8, with 2 mm washers. Check the [stack calculation](BOM.md#rack-check) before fitting. Tighten them in a cross to **25 N·m**, not more: the plate would bend.

## 6. Bring it to life

Continue with [COMMISSIONING.md](COMMISSIONING.md). Do not skip a stage.

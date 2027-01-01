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

## 2. Check the sizes that are assumptions

| Size | In the model | Measure it on |
|---|---|---|
| Motor length | 126 mm | Your motor. The motor cover depends on it |
| Gearbox pilot and bolt circle | 80 mm and 100 mm, 4 x M6 | Your gearbox. The motor plate depends on them |
| Gearbox output shaft | 22 mm, with a 6 mm key | Your gearbox. The drum shaft's socket depends on it |
| Rack upright | 75 x 75 mm | Your rack. The clamp bolts depend on it |
| Hole in the upright | 15.5 mm pin | Your rack. The pin and the back plate's hole depend on it |

If something differs, change it first: see [modifying](../docs/modifying.md).

## 3. Make the parts

Order the metal from [made-parts/](made-parts/), and print the covers from [printed-parts/](printed-parts/). Put every metal part
together once without rope or grease. The drum must slide freely along the whole key.

## 4. Assemble it

**Shaft and side plates**

1. Press the 6007 bearing into the motor plate, from the drum side.
2. Push the shaft into it from the drum side, until its collar touches the bearing.
3. Lay the 6 x 6 x 171 mm key in the shaft's long groove and grease it.
4. Put the rope through the small hole in the drum's right flange, from the groove side, and round the hole's edges first. Tie a stopper knot and pull it tight. The knot must sit fully inside the 10 mm recess and must not pass through the hole.
5. Slide the drum onto the shaft and key, with the rope hole on the right.
6. Press the 6203 bearing into the end plate and push it onto the right end of the shaft.

**Back plate**

7. Put the rack pin through the back plate from the front, so that its head sits in the recess.
8. Screw the bronze follower over it with two M5 screws. It also holds the pin in.
9. Lower the shaft with its two side plates onto the back plate. The follower's four teeth must sit in the drum's groove. Turn the shaft by hand until they do.
10. Fit the four M8 x 25 countersunk screws from behind.
11. Turn the shaft by hand: the drum must move sideways without binding. Stop if it does not.

**Rope exit**

12. Press two 6000 bearings into each roller. Fit the rollers in the nose with the two 10 x 60 mm pins, and lock each pin with its M5 set screw.
13. Press the two 6812 bearings into the front plate, one from each side.
14. Push the nose through from the front, with the 4 mm spacer between the bearings. Screw the ring on from behind with three M5 screws. The nose must turn freely without rattling.

**Close the frame**

15. Wind the rope onto the drum, in the groove and in one layer. About 2 turns must always stay on.
16. Lead the free end through the ring and out between the two rollers.
17. Fit the front plate with four M8 x 30 screws.
18. Fit the steel-cored stop ball, then the swivel and the handle. The ball must be larger than the gap between the rollers.

**Motor, earth and covers**

19. Leave the gearbox and motor off until stage 0 says to fit them. Then push the gearbox shaft and its key into the drum shaft's socket, and fit four M6 bolts.
20. Connect the earth cable to the M5 hole at the back plate's motor end. Check with a meter that every metal part is connected to earth.
21. Mount the controller and the stop button, and lead the cables through the hole in the end plate.
22. Fit the covers with twelve M4 x 12 screws.

## 5. Hang it on the rack

Bolt the rack to the floor. With two people, put the pin into a hole of the upright. Then fit the clamp plate behind the upright with
four M10 x 100 bolts, grade 8.8, with washers.

## 6. Bring it to life

Continue with [COMMISSIONING.md](COMMISSIONING.md). Do not skip a stage.

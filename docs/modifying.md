# Modifying the design

Anything that changes the load path changes the safety of the machine. Have someone qualified check it again.

## Another gear ratio or drum

`python3 tools/sizing.py --ratio 4` shows the force, speed and motor load of other combinations. Then set `GEAR_RATIO` and
`DRUM_RADIUS_M` in `machine_config.h` to match. A lower ratio feels lighter and moves faster, but pulls less.

## Another gearbox

Change `pilot_d` and `bolt_circle` in `motor_plate.part.txt`, and `socket_d` in `shaft.part.txt`. With a STEP file, edit the same
features in your own CAD program.

## Another rack

- **Upright of 60 to 80 mm:** change `upright` in `clamp_plate.part.txt`. Buy clamp bolts about 25 mm longer than the upright is deep.
- **Hole size:** change `d` in `rack_pin.part.txt`, and make the pin hole in the back plate 0.1 mm larger.
- **Upright machine:** the clamp bolts form a square, so the machine also mounts vertically.

## Another rope

The groove fits 3 mm rope. For another size, the groove's pitch, the drum nut's thread and the drum's travel all change together. Keep
the rope in a single layer, because the firmware calculates the force from one drum radius.

## Without the screen

Leave it out. The phone page does everything the screen does. Close the window in the motor cover or print a blank plate for it.

## Another screen

Change the pins and chips in `v0/display/include/board.h`. The pages are drawn for 320 x 240 pixels. Then change the window in
`motor_cover.part.txt` and the `display_bracket.part.txt`.

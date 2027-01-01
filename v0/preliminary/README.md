# Argano v0 · Engineering review

**Do not fabricate from these sheets.** The views come from the nominal STEP solids. Dimensions are in
millimetres, and each view is scaled independently. Feature notes and proposed fits are for discussion.
The sheets omit full dimension chains, geometric tolerances, inspection datums and final finish allowances.
Verify the motor, gearbox, rack, bearings, rope termination and the loaded design before releasing drawings.

| Frame | Transmission | Rope exit |
|---|---|---|
| [Back plate](drawings/back_plate.svg) | [Shaft](drawings/shaft.svg) | [Swivel](drawings/swivel.svg) |
| [Front plate](drawings/front_plate.svg) | [Drum](drawings/drum.svg) | [Retaining ring](drawings/exit_ring.svg) |
| [Clamp plate](drawings/clamp_plate.svg) | [Drum nut](drawings/drum_nut.svg) | [Spacer](drawings/spacer.svg) |
| [Motor plate](drawings/motor_plate.svg) | [Nut bracket](drawings/nut_bracket.svg) | [Roller](drawings/roller.svg) |
| [End plate](drawings/end_plate.svg) | [Rack pin](drawings/rack_pin.svg) | |

Use the [nominal parts and proposed fits](../made-parts/) to check the schedules. The swivel still
uses the original 6812 envelope. Its [peak side-load issue](../../docs/mechanics.md#exit-bearing-option)
remains open. Review anodising allowance on the drum bore, keys and thread as a matched sliding assembly.
The [fastener schedule](../fasteners.csv) identifies provisional lengths and items still to measure.

## Drive cabinet

[Open the STEP layout](drive_box.step) · [Front elevation](drive_box.svg)

![Drive cabinet space study](drive_box.svg)

The proposed 450 W × 500 H × 280 D shell uses a 2 mm wall and a separate 3 mm backplate.
The origin is the lower rear left corner. X runs right, Y toward the door and Z up.
Hide the door to inspect the component envelopes. The shell size and all non-drive envelopes are design
assumptions. The [A6-RS manual, sections 2.2–2.4](https://www.omc-stepperonline.com/download/A6-RS_series_servo_drive_manual.pdf#page=18)
shows the 1 kW size C drive at 55 W × 170 H × 174 D. The model checks 20 mm on either side and
50 mm above and below for upright installation. Confirm the supplied drive and applicable manual revision.

The detached red block indicates space for the external brake resistor. Its position does not define a safe
clearance or support. The resistor needs a separate heat sink assessment, mounting and guard.
No terminal drilling, vents, cable penetrations, hinges or wiring are specified. Have an electrical professional
select protection and enclosure ratings, verify bonding, isolation, conductor separation, strain relief,
bend space, cooling and accessible temperatures before finalising the layout. No thermal or electrical test
has been performed. See [wiring](../WIRING.md) and [safety](../../SAFETY.md).

## Rebuild and check

From the repository root with Python 3.12 and CadQuery 2.8.0 in a virtual environment:

```sh
python tools/drawings.py
python tools/enclosure.py
python -m unittest discover -s tools
```

The helical parts can take several minutes to project. Recheck feature notes after changing a STEP.
The cabinet generator checks for overlapping solids after reimport. The standard test suite checks the
layout envelopes and drawing inventory without CadQuery.

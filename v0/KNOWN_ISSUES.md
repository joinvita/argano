# Known issues

## Assumed, to be checked on real parts

- **Motor and gearbox** follow the maker's drawings (A3563 and A3416). Measure yours before you pay for metal: makers change parts.
- **Rack upright:** 75 x 75 mm, with a hole for a 15.5 mm pin.
- **Prices:** two are from the maker's shops, and the rest are estimates. The machined parts need a quote.
- **Overload times** were read by eye from a graph in the drive's manual. Cooling and the allowance between 100% and 115% torque are estimates. See [thermal model](../docs/mechanics.md#thermal-model).
- **Motor temperature:** it is not confirmed that this kit reports it. A build configured without the sensor reads only drive temperature and caps the setting at 20 lb (about 9 kg).

## Not proven

- **No hardware has been tested.** Both programs compile, and have only run against a simulated drive, rope and finger.
- **The sliding drum** is the most unusual part. Under load its groove runs through a fixed bronze nut. The pressure is low (about 1.2 MPa), but friction (about 5%, estimated), wear and noise are unknown.
- **Strength** is covered by [hand calculations and three simulated tests](../docs/mechanics.md#strength), not by a real load. If the firmware's 100 kg limit failed and the rope pulled sideways, the exit bearings miss the target margin. The [alternative bearing layout](../docs/mechanics.md#exit-bearing-option) needs engineering review.
- **A dropped handle** reached the exit below 0.45 m/s in the tested scenarios with working communications. The drive's manual says that the motor holds the speed limit and that the limit may change while it runs, but how hard it brakes is only simulated. Test it at 2 kg first.
- **The rope's knot in the drum** carries part of the load, with [about two turns remaining](../docs/mechanics.md#rope-retention). Allow for the entire pull at the termination. Test your knot, and that it fits its recess, before you trust it.
- **The screen's touch chip** comes in two versions. Both are supported from their documentation, and neither has been tried.
- **No independent review.** Nobody qualified has checked the mechanics or the electrics.

## Missing

- **Drawings with tolerances.** The STEP files hold nominal sizes. [made-parts/](made-parts/) proposes fits to discuss with your workshop.
- **The drive box:** the metal enclosure for the drive, filter, breaker and resistor is not drawn.
- **Workout history:** the screen and phone control the machine and save no workouts.

## By choice

- **It needs a 230 V socket** and is not portable. For a portable machine, look at [Open Workout System](https://github.com/openworkoutsystem/digital_weight_device).
- **100 kg held still does not last.** After about 30 s the firmware eases it to about 68 kg, before the drive would trip.

## Fixed

Checked by calculation or simulation before anything was made:

| Problem | Fix |
|---|---|
| A drive missing the motor temperature register could reject even the reduced-load build | Read only drive temperature when explicitly configured without the sensor |
| The overload estimate cooled down at 80 kg | Count all torque above rated toward the overload limit |
| With slower replies and half braking, a release at 20 cm reached 0.460 m/s | Start slowing at 36 cm. The worst of 56 simulated cases was 0.375 m/s |
| The drum's four small guide teeth barely touched the groove, and would have slipped or worn out under load | A bronze nut with 3.6 full turns |
| The rope lay deeper than the firmware assumed, so the real pull would have been about 7% above the number shown | A shallower groove on a 43 mm drum |
| A soft 4140 shaft could crack after long use at 100 kg (margin about 1.1) | Quenched and tempered 42CrMo4, and a second key |
| A handle dropped close to the exit would hit it at about 1.2 m/s | The drive's speed limit now falls near the exit, and the stop ball is rubber-covered |
| The recess in the motor plate was 5 mm deep, and the gearbox's round collar is 10 mm long. The gearbox would not have gone on | The plate is 33 mm thick with a 10.5 mm recess |
| The motor's plugs face up in the old model, where the cover leaves only 12 mm | They now face down, where there are 32 mm |
| The firmware did not drive the screen | [v0/display](display/) |
| Messages such as "find zero first" could vanish before the phone showed them | They now stay for 4 seconds |

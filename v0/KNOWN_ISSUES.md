# Known issues

## Assumed, to be checked on real parts

- **Motor and gearbox** follow the maker's drawings (A3563 and A3416). Measure yours before you pay for metal: makers change parts.
- **Rack upright:** 75 x 75 mm, with a hole for a 15.5 mm pin.
- **Prices:** two are from the maker's shops, and the rest are estimates. The machined parts need a quote.
- **Overload times** were read by eye from a graph in the drive's manual. How fast the motor cools down is a guess.
- **Motor temperature:** it is not confirmed that this kit reports it. Without it the firmware stays at 9 kg.

## Not proven

- **No hardware has been tested.** Both programs compile, and have only run against a simulated drive, rope and finger.
- **The sliding drum** is the most unusual part. Under load its groove runs through a fixed bronze nut. The pressure is low (about 1.2 MPa), but friction (about 5%, estimated), wear and noise are unknown.
- **Strength** is covered by [hand calculations and three simulated tests](../docs/mechanics.md#strength), not by a real load. If the firmware's 100 kg limit failed and the rope pulled sideways, the exit's bearings would have almost nothing to spare.
- **A dropped handle** should reach the exit at 0.3 to 0.4 m/s. The drive's manual says that the motor holds the speed limit and that the limit may change while it runs, but how hard it brakes is only simulated. Test it at 2 kg first.
- **The rope's knot in the drum** carries part of the load, because only about 2 turns stay on the drum. Test your knot, and that it fits its recess, before you trust it.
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

Found by calculation on 1 January 2027, before anything was made:

| Problem | Fix |
|---|---|
| The drum's four small guide teeth barely touched the groove, and would have slipped or worn out under load | A bronze nut with 3.6 full turns |
| The rope lay deeper than the firmware assumed, so the real pull would have been about 7% above the number shown | A shallower groove on a 43 mm drum |
| A soft 4140 shaft could crack after long use at 100 kg (margin about 1.1) | Quenched and tempered 42CrMo4, and a second key |
| A handle dropped close to the exit would hit it at about 1.2 m/s | The drive's speed limit now falls near the exit, and the stop ball is rubber-covered |
| The recess in the motor plate was 5 mm deep, and the gearbox's round collar is 10 mm long. The gearbox would not have gone on | The plate is 33 mm thick with a 10.5 mm recess |
| The motor's plugs face up in the old model, where the cover leaves only 12 mm | They now face down, where there are 32 mm |
| Chain, band and reverse chain worked over the first 80 cm of rope, wherever you stood | They follow your own range, measured in the first rep |
| Reverse chain started heavier than the weight you set | It starts at that weight and gets lighter |
| Reps were not counted if you walked out after pressing start | They are |
| The firmware did not drive the screen | [v0/display](display/) |
| Messages such as "find zero first" could vanish before the phone showed them | They now stay for 4 seconds |

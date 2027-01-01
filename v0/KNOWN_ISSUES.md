# Known issues

## Assumed, to be checked on real parts

- **Gearbox pilot (80 mm), bolt circle (100 mm) and motor length (126 mm)** are typical values, not taken from drawings of these products.
- **Rack upright:** 75 x 75 mm, with a hole for a 15.5 mm pin.
- **Prices:** two are from the maker's shops, and the rest are estimates. The machined parts need a quote.
- **Overload times** were read by eye from a graph in the drive's manual. How fast the motor cools down is a guess.
- **Motor temperature:** it is not confirmed that this kit reports it. Without it the firmware stays at 9 kg.

## Not proven

- **No hardware has been tested.** The firmware has only run against a simulated drive.
- **The sliding drum** is the most unusual part. Under load it slides along its key while four small bronze teeth push it. Friction, wear and noise are unknown.
- **Load tests cover two parts:** the drum shaft and the rope exit. The plates, bolts, keys, follower and rack clamp have not been tested, not even in simulation.
- **Metal fatigue** over years of use has not been looked at.
- **A handle let go at 100 kg** will hit the rope exit. That blow has not been calculated.
- **The rope's knot in the drum** carries part of the load, because only about 2 turns stay on the drum. Test your knot, and that it fits its recess, before you trust it.
- **No independent review.** Nobody qualified has checked the mechanics or the electrics.

## Missing

- **The screen** in the pictures is optional, and the firmware does not drive it. The phone page shows the weight.
- **Drawings with tolerances.** The STEP files hold nominal sizes. [made-parts/](made-parts/) proposes fits to discuss with your workshop.
- **The drive box:** the metal enclosure for the drive, filter, breaker and resistor is not drawn.
- **Workout history:** the phone page controls the machine and saves nothing.

## By choice

- **It needs a 230 V socket** and is not portable. For a portable machine, look at [Open Workout System](https://github.com/openworkoutsystem/digital_weight_device).
- **100 kg held still does not last.** After about 30 s the firmware eases it to about 68 kg, before the drive would trip.

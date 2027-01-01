# Safety

**Status: nobody has built this machine.** Nothing here is a load rating. Treat every number as an estimate until your own build
has passed every stage of [commissioning](v0/COMMISSIONING.md), and have someone qualified check the design before you build it.

## What can hurt you

- **The pull.** The firmware limits the rope to 100 kg, but the motor itself could reach about 264 kg for a few seconds if that
  limit failed. A rope, roller, exit or rack mount that breaks under load releases its energy towards you.
- **The pull disappearing.** The emergency stop removes the weight at once. So does a fault in the drive or a power cut. If you
  are leaning against 100 kg at that moment, you fall.
- **Mains voltage.** The drive runs on 230 V and holds about 325 V DC inside. It stays charged after you switch it off: wait the
  10 minutes that its manual asks for.
- **The rack.** At 100 kg the machine pulls the rack over as hard as it pulls you. Bolt the rack down.
- **Moving parts.** The drum, rope and rollers can trap fingers, hair and clothing. Keep the covers on.
- **Heat.** The external brake resistor can pass 120 °C, and the motor gets hot too. Keep both away from anything that burns.
- **Its own weight.** The machine weighs about 16 kg. Two people should hang it.

## Rules for every build

1. **Never use it where you could be trapped or pulled over.** That rules out bench presses, squats with the rope over you, and
   anything around your neck. It has no safety arms and cannot tell that you are in trouble.
2. **Keep the enable circuit.** The drive has no "stop if the controller goes quiet" setting, and would hold its last torque. The
   circuit in [v0/WIRING.md](v0/WIRING.md) is what switches the motor off.
3. **Fit two emergency stops**, one on the machine and one where you stand. They cut the motor's torque, not the mains, so the
   mains switch must be separate and lockable. STOP on the screen or phone is software: it is not an emergency stop.
4. **Have the mains side done or checked by an electrician.** Earth the drive, motor, enclosure and metal frame, and use an RCD.
5. **Fit the external brake resistor** before you go above 45 kg.
6. **Put no printed part in the load path.** The printed covers only cover. The rollers, exit, drum, drum nut and plates are metal.
7. **Go through the stages in order.** Each one has checks, and nobody should stand in line with the rope during them.
8. **Look before every session.** Check the rope, the stop ball, the exit, the rollers and the four rack bolts. Replace a fuzzy,
   flat, glazed or cut rope at once.
9. **Keep children away from it,** and switch off the mains when you leave.

## What has been checked, and what has not

Checked by calculation or simulation: the parts that carry load ([mechanics](docs/mechanics.md#strength)), the firmware's limits and
faults against a simulated drive, and that the parts do not collide as they move.

Not checked: wear of the drum and its nut, the blow of a dropped handle beyond a rough estimate, your rack, and anything on real
hardware. No engineer has reviewed any of it. [v0/KNOWN_ISSUES.md](v0/KNOWN_ISSUES.md) has the full list.

## No warranty

The design is shared under the licences in [LICENSE.md](LICENSE.md) **without any warranty**. You build and use it at your own risk.

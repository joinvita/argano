#!/usr/bin/env python3
"""Force, speed and feel for a servo, belt ratio and drum. Design estimates, not ratings. Example: sizing.py --ratio 4"""
import argparse, math
SERVOS = {  # A6 drive manual: rated Nm, peak Nm, rotor inertia kg m2. 
    "750": (2.39, 8.36, 1.72e-4),
    "1000": (3.18, 11.13, 2.23e-4),
}
p = argparse.ArgumentParser()
p.add_argument("--servo", choices=SERVOS, default="1000")
p.add_argument("--ratio", type=float, default=5)
p.add_argument("--radius", type=float, default=.0215, help="drum radius + half the rope, m")
p.add_argument("--efficiency", type=float, default=1.0, help="1 = torque at the motor as the firmware counts it; gearbox friction adds or subtracts about 5%%, estimate")
p.add_argument("--set-kg", type=float, default=100)
a = p.parse_args()
rated, peak, J = SERVOS[a.servo]
kg = lambda nm: nm * a.ratio * a.efficiency / a.radius / 9.80665
need = a.set_kg * 9.80665 * a.radius / a.ratio / a.efficiency
print(f"{a.servo} W servo, {a.ratio:g}:1, {a.radius*1000:g} mm effective radius")
print(f"  continuous force      {kg(rated):6.1f} kg")
print(f"  peak force            {kg(peak):6.1f} kg   (drive limit, seconds)")
print(f"  rope speed, 3000 rpm  {3000/60/a.ratio*2*math.pi*a.radius:6.2f} m/s")
print(f"  rotor felt at rope    {J*(a.ratio/a.radius)**2:6.1f} kg")
print(f"  at {a.set_kg:g} kg: motor at {need/rated*100:.0f}% of rated torque")
print(f"  that set can be under load {min(1,(rated/need)**2)*100:.0f}% of the time before the motor averages over its rating")
# Seconds until the drive's own overload trip, read by eye off figure 10-4 of its manual
CURVE = [(1.15, 300), (1.2, 230), (1.3, 80), (1.4, 40), (1.5, 30), (1.6, 20), (1.8, 14), (2.0, 10), (2.5, 5), (3.0, 3), (3.5, 2)]
load = need / rated
if load > 3.5: print("  MORE THAN THE DRIVE CAN GIVE")
elif load > 1.15:
    t = next((t0 + (load - l0) / (l1 - l0) * (t1 - t0) for (l0, t0), (l1, t1) in zip(CURVE, CURVE[1:]) if load <= l1), 300)
    print(f"  held without a break, estimated drive trip after {t:.0f} s")
elif load > 1:
    print("  no drive trip estimate between rated torque and 115%")
if 1 < load <= 3.5:
    # Same reciprocal interpolation as Machine::overloadRate. Exclude ramp and cooling.
    rate = 1 / CURVE[0][1]
    for (lo, t0), (hi, t1) in zip(CURVE, CURVE[1:]):
        if load <= hi:
            rate += max(0, (load - lo) / (hi - lo)) * (1/t1 - 1/t0)
            break
        rate = 1/t1
    print(f"  firmware easing from 35% heat at constant torque: about {(.65-.35)/rate:.0f} s")

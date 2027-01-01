#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Hand calculations for the parts of Argano v0 that carry load. Estimates for a design that nobody has built, not ratings.
Two load cases: 100 kg, the firmware's limit, and the motor's peak, in case that limit fails."""
from math import pi, sqrt, exp, radians, tan
G = 9.80665
N100, NPEAK = 100 * G, 11.13 * 5 / .0215          # rope force, N
RP = 21.5                                          # mm, rope's middle from the axis
AL, AL_SHEAR, QT, QT_UTS = 276, 160, 650, 900      # MPa: 6061-T6, 42CrMo4 +QT
rows = []
def row(part, f, unit="x"): a, b = f(N100), f(NPEAK); rows.append((part, a, b, unit))

# Shaft, 20 mm, bearings at -137 and 95 mm, rope at 0
A, B = 137, 95
moment = lambda F: F * A * B / (A + B)             # N mm, under the rope
Z = pi * 20**3 / 32 - 2 * 6 * 3.5 * (10 - 1.75)**2 / 10          # two 6 x 3.5 keyways on the worst side
row("Shaft, one-off bending and torque", lambda F: QT / sqrt((moment(F) / Z)**2 + 3 * (F * RP / (2 * Z))**2))
SE = .5 * QT_UTS * .80 * .88 * .81                 # machined surface, 20 mm, 99.9% of shafts: endurance limit
KF = 1.9                                           # end-milled keyway
row("Shaft, fatigue (endless turns)", lambda F: SE / (KF * moment(F) / (pi * 20**3 / 32)))

# Drum sliding on two keys, and the nut that pushes it
MU_SLIDE, MU_NUT = .12, .12                        # greased steel on hard-anodised aluminium, greased bronze: ASSUMED
key = lambda F: F * RP / (2 * 11.5)                # force on each key
thrust = lambda F: MU_SLIDE * (2 * key(F) + F)
row("Drum thrust on the nut", thrust, "N")
AREA = 3.6 * pi * 43 * .6                          # mm2: 3.6 turns, 0.6 mm of the thread's flank
row("Nut thread, pressure", lambda F: thrust(F) / AREA, "MPa")
row("Nut thread, pressure x speed at 1 m/s", lambda F: thrust(F) / AREA * 1.0, "MPa m/s")
row("Drum's groove walls, shear", lambda F: AL_SHEAR / (thrust(F) / (3.6 * pi * 43 * .48)))
row("Share of the pull lost to this friction", lambda F: 100 * thrust(F) * (MU_NUT + 3.5 / (2 * pi * RP)) / F, "%")
row("Bracket screws, 2 x M6 8.8, prying", lambda F: 2 * 20.1 * 640 / (thrust(F) * 47 / 7))

# Bearings: static load rating over the largest load
row("End bearing 6203", lambda F: 4750 / (F * A / (A + B)))
row("Main bearing 6007", lambda F: 10200 / (F * B / (A + B)))
def exit_bearing(F): arm = 99.5 - 54; return F * arm / 14 + F / 2   # rope pulled 90 degrees sideways, bearings 14 mm apart
row("Exit bearing 6812, rope sideways", lambda F: 11400 / exit_bearing(F))

# Rack clamp: rope pulled 90 degrees sideways, 160 mm in front of the upright
M = lambda F: F * 160
row("Clamp bolts, 4 x M10 8.8", lambda F: 58 * 640 / (M(F) / (2 * 87.5)))
row("M10 threads in the back plate", lambda F: pi * 8.5 * 12 * .7 * AL_SHEAR / (M(F) / (2 * 87.5)))
PRELOAD = 25e3 / (.2 * 10)                         # N per bolt at 25 N m
row("Clamp plate, bolts at 25 N m, no extra pull", lambda F: AL / (2 * PRELOAD * 12.5 / (128 * 12**2 / 6)))
row("Grip on the upright against slipping", lambda F: 2 * .15 * 4 * PRELOAD / F)
row("Rack pin alone, shear", lambda F: 200 / (F / (pi * 15.5**2 / 4)))

# Rope
KNOT = 5000                                        # N: 10 kN rope, half lost in the knot
row("Rope with a knot", lambda F: KNOT / F)

print(f"{'':44}{'100 kg':>12}{f'{NPEAK/G:.0f} kg':>12}")
for p, a, b, u in rows: print(f"{p:44}{a:12.1f}{b:12.1f}  {u}")
print("x = times stronger than needed. Want 1.5 or more: at the motor's peak, and for fatigue at 100 kg.\n"
      "The fatigue limit already allows for surface, size and scatter. The exit bearing would dent at the motor's peak, not break.\n")

# A dropped handle: the motor's rotor, felt at the rope as about 12 kg, stops when the ball meets the exit
K = 800                                            # N/mm: rubber-covered ball and short rope in series, GUESS
for v, what in ((1.3, "without slowing down"), (.45, "with the firmware's slow last 20 cm")):
    print(f"Dropped handle, {v} m/s {what}: about {sqrt(12.5 * v**2 * K * 1e3):.0f} N in the rope")

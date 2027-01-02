# SPDX-License-Identifier: GPL-3.0-only
"""Rope and fleet angle on the 5 kg test rig's two-layer drum. Estimates from the nominal sizes."""
from math import atan, degrees, pi

INNER_MM, OUTER_MM = 21.5, 24.0      # rope's middle from the axis. Same numbers as machine_config.h
INNER_TURNS, MAX_OUTER_TURNS = 12, 11
WIDTH_MM, ROPE_MM = 44, 3


def dead_turns(outer_turns, travel_mm):
    """Turns still on the drum with travel_mm of rope out."""
    left = travel_mm - outer_turns*2*pi*OUTER_MM
    return INNER_TURNS - left/(2*pi*INNER_MM) if left > 0 else INNER_TURNS - left/(2*pi*OUTER_MM)


def travel_limit_mm(outer_turns):
    """Rig trip ceiling with one turn of uncertainty, four wraps and 150 mm reserve."""
    if not 1 <= outer_turns <= MAX_OUTER_TURNS:
        raise ValueError("Expected 1 to 11 outer turns")
    usable = (INNER_TURNS-4)*INNER_MM + (outer_turns-1)*OUTER_MM
    return min(2350, int(2*pi*usable - 150))


def fleet_degrees(exit_mm): return degrees(atan((WIDTH_MM - ROPE_MM)/2/exit_mm))


if __name__ == "__main__":
    for n in (8, 9, 9.5, 10, 11): print(f"{n:4} turns in the second layer: {dead_turns(n, 2350):.1f} turns left at 2.35 m, trip ceiling {travel_limit_mm(n)} mm")
    for d in (100, 200, 400, 700): print(f"exit at {d} mm: rope up to {fleet_degrees(d):.1f} degrees from square")
    print(f"rope on the drum with 9.5 outer turns: {2*pi*(INNER_TURNS*INNER_MM + 9.5*OUTER_MM)/1000:.2f} m")

#!/usr/bin/env python3
"""Static design comparisons only. See docs/mechanics.md for assumptions and exclusions."""
from math import ceil, exp, log, pi

PEAK_N = 11.13 * 5 / .0215
PITCH_MM = 3.5
TURN_MM = 2 * pi * 21.5  # same payout convention as main.asm.txt
# Groove ends at x = -102.725 + 27.5 * pitch in the drum's local coordinates.
GROOVE_END_MM = -102.725 + 27.5 * PITCH_MM
HOME_TURNS = (79.1 + GROOVE_END_MM) / PITCH_MM
# Back-to-back 71812-TN. Each pressure centre is 33.9 mm from its inward face.
DB_SPAN_MM = 4 + 2 * 33.9


def radial_reactions(force, span):
    """Signed reactions for a transverse load at 99.5 mm, supports centred on 54 mm."""
    front = force * (.5 + (99.5 - 54) / span)
    return front, force - front


def turns_left(payout_mm):
    return HOME_TURNS - payout_mm / TURN_MM


def tail_minimum(force, mu, turns):
    """Minimum tail tension required to avoid slip. Actual tension can be higher."""
    if mu < 0 or turns < 0 or force < 0:
        raise ValueError("Expected nonnegative friction, turns and force")
    return force * exp(-2 * pi * mu * turns)


def wraps_required(force, mu, tail_limit):
    if mu < 0 or force < 0 or tail_limit <= 0:
        raise ValueError("Invalid friction, force or tail limit")
    if force <= tail_limit:
        return 0
    return ceil(log(force / tail_limit) / (2 * pi * mu)) if mu else None


if __name__ == "__main__":
    print("Side pull at motor peak, radial reactions only (N)")
    for name, span in (("6812", 14), ("71812-TN back-to-back candidate", DB_SPAN_MM)):
        front, rear = radial_reactions(PEAK_N, span)
        print(f"{name}: span {span:.1f} mm, front {front:.0f}, rear {rear:.0f}")
    print("No axial load, preload, impacts or life calculation included.")
    print(f"Nominal wraps at home {HOME_TURNS:.2f}, at default trip 2.35 m {turns_left(2350):.2f}, at 2.5 m {turns_left(2500):.2f}")
    print(f"Nominal payout leaving two wraps: {(HOME_TURNS-2)*TURN_MM:.0f} mm")
    print("Assumed friction | minimum tail N with two wraps | whole wraps to halve tension at incipient slip")
    for mu in (0, .02, .05, .08, .10, .15):
        count = wraps_required(PEAK_N, mu, PEAK_N / 2)
        print(f"{mu:5.2f} {tail_minimum(PEAK_N, mu, 2):28.0f} {count if count else 'impossible':>14}")
    print("Size and test the termination for the full load. Do not rely on friction.")

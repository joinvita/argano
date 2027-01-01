"""Nominal rack stack in millimetres. This does not establish a load rating."""
import argparse
from math import isfinite


def engagement(depth=75, bolt=100, washer=2, clamp=12):
    if not all(isfinite(x) and x > 0 for x in (depth, bolt, washer, clamp)):
        raise ValueError("All stack dimensions must be positive and finite")
    return bolt - washer - clamp - depth


def check(width, depth, hole, bolt=100, washer=2):
    if not all(isfinite(x) and x > 0 for x in (width, hole)):
        raise ValueError("Width and hole diameter must be positive and finite")
    overlap = engagement(depth, bolt, washer)
    issues = []
    if width != 75 or depth != 75:
        issues.append("Outside the 75 x 75 reference design. Recheck plate, pin and load calculations.")
    if width >= 100 - 10:
        issues.append("Upright touches or intersects clamp bolt shanks.")
    if hole <= 15.5:
        issues.append("No nominal pin clearance.")
    if overlap < 11:
        issues.append("Below the reference thread engagement.")
    if overlap > 12:
        issues.append("Bolt projects through the back plate.")
    return overlap, issues


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for key, default in dict(width=75, depth=75, hole=None, bolt=100, washer=2).items():
        parser.add_argument("--"+key, type=float, default=default, required=default is None)
    args = parser.parse_args()
    overlap, issues = check(**vars(args))
    print(f"Nominal engagement {overlap:g} mm. Pin clearance on diameter {args.hole-15.5:g} mm.")
    for issue in issues:
        print(issue)
    print("Verify tolerances and rack capacity independently.")
    raise SystemExit(int(bool(issues)))

# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import csv
import re
import unittest
from xml.etree import ElementTree

import rig
import rig_drawings as sheets

ROOT = Path(__file__).resolve().parents[1]
RIG = ROOT / "v0/test-rig"


class Rig(unittest.TestCase):
    def radii(self, name):
        text = re.sub(r"\s", "", (RIG/f"parts/{name}.step").read_text())
        return {round(float(r), 3) for r in re.findall(r"CYLINDRICAL_SURFACE\('[^']*',#\d+,([\d.E+-]+)\)", text)}

    def test_sheets_match_the_steps(self):
        for name, sizes in {"drum": (sheets.DRUM["flange"], sheets.DRUM["core"], 8.5, 3.8, 10), "gearbox_bracket": (sheets.GEARBOX_BRACKET["pilot"], 10.5, 26),
                            "exit_bracket": (sheets.EXIT_BRACKET["hole"], 10.5), "exit_bush": (48, 24, 12, 4.5), "base_board": (10.5,)}.items():
            for d in sizes: self.assertIn(round(d/2, 3), self.radii(name), (name, d))

    def test_sheets_are_current(self):
        before = {p.name: p.read_text() for p in (RIG/"drawings").glob("*.svg")}
        self.assertEqual(len(before), 5)
        for make in (sheets.drum, sheets.gearbox_bracket, sheets.exit_bracket, sheets.exit_bush, sheets.base_board): make()
        for p in (RIG/"drawings").glob("*.svg"):
            self.assertEqual(p.read_text(), before[p.name]); ElementTree.parse(p)

    def test_rope_left(self):
        config = (ROOT/"v0/firmware/include/machine_config.h").read_text()
        self.assertIn("DRUM_RADIUS_M  = 0.0215f", config); self.assertIn("SECOND_RADIUS_M = 0.0240f", config)
        self.assertGreater(rig.dead_turns(9.5, 2350), 5)
        self.assertGreater(rig.dead_turns(9, 2350), 4)

    def test_costs(self):
        rows = list(csv.DictReader((RIG/"parts.csv").read_text().splitlines())); md = (RIG/"README.md").read_text()
        total = sum(int(r["EUR"]) for r in rows); own = sum(int(r["EUR"]) for r in rows if r["Group"] == "Rig")
        self.assertIn(f"€{total}", md); self.assertIn(f"€{own}", md)

    def test_licence_and_links(self):
        line = next(x for x in (ROOT/"LICENSE.md").read_text().splitlines() if x.startswith("| Hardware design"))
        covered = {p for pattern in re.findall(r"`([^`]+)`", line) for p in ROOT.glob(pattern)}
        for p in (RIG/"parts.csv", RIG/"parts", RIG/"cad", RIG/"test_rig_assembly.step", *(RIG/"drawings").glob("*.svg")): self.assertIn(p, covered)
        for link in re.findall(r"\]\(([^)#h][^)#]*)", (RIG/"README.md").read_text()): self.assertTrue((RIG/link).exists(), link)


if __name__ == "__main__": unittest.main()

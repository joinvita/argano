"""Checks runnable without a CAD kernel or an ESP32."""
from pathlib import Path
import csv
import re
import unittest
from xml.etree import ElementTree

from enclosure import BOXES, layout, validate
from exit_and_rope import turns_left
from rack import check, engagement

V0 = Path(__file__).resolve().parents[1] / "v0"


def rows(name):
    with (V0 / name).open() as f:
        return list(csv.DictReader(f))


class Build(unittest.TestCase):
    def test_hardware_licence(self):
        root = V0.parent
        lines = (root / "LICENSE.md").read_text().splitlines()
        hardware = next(line for line in lines if line.startswith("| Hardware design"))
        self.assertIn("CERN-OHL-S-2.0", hardware.split("|")[2])
        covered = {p for pattern in re.findall(r"`([^`]+)`", hardware) for p in root.glob(pattern)}
        self.assertIn(V0 / "fasteners.csv", covered)
        for part in (V0 / "preliminary").rglob("*"):
            if part.suffix in {".step", ".svg"}:
                self.assertIn(part, covered)
        self.assertNotIn(V0 / "preliminary/README.md", covered)

    def test_stack(self):
        self.assertEqual(engagement(), 11)
        self.assertEqual(check(75, 75, 16), (11, []))
        self.assertEqual(engagement(80), 6)
        for dims in [(75,80,16), (75,70,16), (90,75,16), (75,75,15.5)]:
            self.assertTrue(check(*dims)[1])
        with self.assertRaises(ValueError):
            engagement(float('nan'))

    def test_budget(self):
        items = rows("bom.csv")
        md = (V0 / "BOM.md").read_text()
        total = sum(int(r["EUR"]) for r in items)
        self.assertEqual(total, 1074)
        self.assertIn(f"€{total:,}", md)
        self.assertEqual(sum(not r["Price basis"].startswith("estimate") for r in items), 3)
        for r in items:
            self.assertIn(f'| {r["Part"]} | {r["Qty"]} | {r["EUR"]} |', md)

    def test_fasteners(self):
        items = {r["Location"]:(int(r["Qty"]),r["Size"]) for r in rows("fasteners.csv")}
        self.assertEqual(items["Rack clamp"], (4,"M10x100"))
        self.assertEqual(items["Gearbox flange"], (4,"M6x20"))
        self.assertEqual(items["Frame front"], (4,"M8x30"))
        self.assertEqual(items["Frame rear"], (4,"M8x25"))
        self.assertEqual(items["Drum nut"], (4,"M4x20"))
        self.assertIn("four proposed M4 x 20", (V0/"BUILD.md").read_text())
        self.assertIn('nut_screws = part("small_screw.part", copies: 4, long: 20 mm)', (V0/"cad/main.asm.txt").read_text())
        model = (V0/"assembly/argano_full_assembly.step").read_text()
        screw = model.split("PRODUCT('Small screw.40'",1)[1].split("PRODUCT(",1)[0]
        self.assertEqual(screw.count(",-20.)"),3)
        self.assertNotIn(",-25.)",screw)
        self.assertAlmostEqual(20 - (17.3-4.5), 7.2)
        self.assertLess(20 - (17.3-4.5), 12)

    def test_default_travel(self):
        text = (V0/"firmware/include/machine_config.h").read_text()
        mm = int(re.search(r'#define ROPE_TRAVEL_MM (\d+)',text)[1])
        self.assertEqual(mm,2350)
        self.assertGreater(turns_left(mm),3.3)
        self.assertGreater(turns_left(mm+150),2)

    def test_drawings(self):
        parts = {p.stem for p in (V0/"made-parts").glob("*.step")}
        sheets = list((V0/"preliminary/drawings").glob("*.svg"))
        self.assertEqual({p.stem for p in sheets},parts)
        for p in sheets:
            root = ElementTree.parse(p).getroot()
            text = " ".join(root.itertext())
            self.assertIn(p.stem+".step",text)
            self.assertIn("DO NOT FABRICATE",text)
            self.assertEqual(text.count("VIEW ALONG"),2)
            self.assertGreater(len(root.findall(".//{*}path")),6)

    def test_enclosure(self):
        validate(BOXES)
        self.assertEqual((V0/"preliminary/drive_box.svg").read_text(), layout())
        for x in (245, 270, 420):  # collision, insufficient side space, outside
            bad = BOXES.copy()
            bad["A6 size C"] = (x, *BOXES["A6 size C"][1:])
            with self.assertRaises(AssertionError):
                validate(bad)
        step = (V0/"preliminary/drive_box.step").read_text()
        for name in BOXES:
            self.assertIn(name,step)

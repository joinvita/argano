# SPDX-License-Identifier: GPL-3.0-only
"""Check archived comparison completeness, with optional STEP remeasurement."""
import csv
from pathlib import Path
import unittest

STUDY = Path(__file__).resolve().parents[1]/'v0/preliminary/plate-study'


class PlateStudy(unittest.TestCase):
    def test_comparison(self):
        with (STUDY/'comparison.csv').open() as f:
            entries = list(csv.DictReader(f))
        data = {(r['part'],r['design'],float(r['mm']),r['case']):r for r in entries}
        self.assertEqual(len(entries),56)
        self.assertEqual(len(data),56)
        for part in ('front','back'):
            for design in ('original','pocket','ribbed','flanged'):
                masses = set()
                for case in (['x','y','z'] if part=='front' else ['x','y','z','tail']):
                    coarse,fine = [data[part,design,h,case] for h in (6,4 if part=='front' else 5)]
                    self.assertGreater(int(fine['tets']),int(coarse['tets']))
                    for r in (coarse,fine):
                        masses.add(float(r['kg']))
                        self.assertGreater(float(r['compliance_Nmm']),0)
                        self.assertGreater(float(r['peak_MPa']),float(r['p99_MPa']))
                self.assertEqual(len(masses),1)
                if design!='original':
                    self.assertTrue((STUDY/f'{part}-{design}.step').exists())
        # Guard against claiming stiffness parity from mass alone.
        for h in (4,6):
            def value(part,design,key):
                size = 5 if part=='back' and h==4 else h
                return float(data[part,design,size,'y'][key])
            def total(design):
                return sum(value(part,design,'kg') for part in ('front','back'))
            self.assertLess(total('ribbed'),.80*total('original'))
            self.assertGreater(value('front','ribbed','compliance_Nmm'),
                               value('front','original','compliance_Nmm'))

    def test_step_volumes(self):
        try:
            from mass import mass
        except ModuleNotFoundError as e:
            if e.name=='OCP':
                self.skipTest('Install cadquery-ocp-novtk for solid checks')
            raise
        with (STUDY/'comparison.csv').open() as f:
            kg = {(r['part'],r['design']):float(r['kg']) for r in csv.DictReader(f)}
        for path in STUDY.glob('*.step'):
            self.assertAlmostEqual(mass(path,'6061-T6'),kg[tuple(path.stem.split('-'))],delta=.0001)

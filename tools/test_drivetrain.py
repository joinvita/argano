# SPDX-License-Identifier: GPL-3.0-only
from dataclasses import replace
from math import pi
import unittest

from drivetrain import Drive, G, pull
import rig


class Dynamics(unittest.TestCase):
    def test_capacity(self):
        for turns in (1, 8, 9.5, 11):
            limit = rig.travel_limit_mm(turns)
            self.assertGreaterEqual(rig.dead_turns(turns-1, limit+150), 4)
            if limit < 2350:
                self.assertLess(rig.dead_turns(turns-1, limit+151), 4)
        self.assertLess(rig.travel_limit_mm(1), 2350)
        self.assertGreaterEqual(rig.travel_limit_mm(9.5), 2100)

    def test_force_driven_start_and_coast(self):
        d = Drive()
        effort = [5*G+10]*1000 + [5*G]*500
        samples = list(pull(d, effort, friction=0))
        self.assertAlmostEqual(samples[999][1], 5/d.mass)
        self.assertAlmostEqual(samples[-1][2], 10/d.mass)
        self.assertAlmostEqual(samples[-1][1], 10/d.mass)
        self.assertEqual(list(pull(d, [5*G+5]*10))[-1][1], 0)
        self.assertLess(list(pull(d, [0]*10))[-1][2], 0)

    def test_radius_and_handle(self):
        a = Drive()
        b = replace(a, radius=.024)
        self.assertAlmostEqual((a.mass-a.handle)/(b.mass-b.handle), (.024/.0215)**2)
        self.assertAlmostEqual(a.mass, 12.57, places=2)
        self.assertAlmostEqual(b.mass, 10.14, places=2)

    def test_motors_and_gears(self):
        d = Drive(drum=0, handle=0)
        self.assertAlmostEqual(replace(d,ratio=10).mass,4*d.mass)
        self.assertAlmostEqual(replace(d,gearbox=d.rotor).mass,2*d.mass)
        self.assertAlmostEqual(replace(d,torque=2*d.torque).rated_kg,2*d.rated_kg)
        self.assertAlmostEqual(d.rpm(2*pi*d.radius),300)
        with self.assertRaises(ValueError):
            Drive(radius=0)

    def test_virtual_relief(self):
        d = Drive()
        effort = [5*G+12]*100
        base = list(pull(d,effort,friction=0))
        self.assertEqual(base,list(pull(d,effort,friction=0,relief=0)))
        v = list(pull(d,effort,friction=0,relief=.25))
        self.assertAlmostEqual(v[-1][2],base[-1][2]/.75)
        self.assertAlmostEqual(v[-1][3],4)
        self.assertEqual(next(pull(d,[1000],relief=.5))[3],5*G)
        self.assertEqual(next(pull(d,[0],relief=.5))[3],0)
        with self.assertRaises(ValueError):
            next(pull(d,[0],relief=1))

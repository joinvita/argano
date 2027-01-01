import math
import unittest

from exit_and_rope import (DB_SPAN_MM, PEAK_N, radial_reactions, tail_minimum,
                           turns_left, wraps_required)


class Mechanics(unittest.TestCase):
    def test_equilibrium(self):
        for span in (14, DB_SPAN_MM):
            front, rear = radial_reactions(PEAK_N, span)
            self.assertAlmostEqual(front + rear, PEAK_N)
            self.assertAlmostEqual((front - rear) * span / 2, PEAK_N * 45.5)
        self.assertAlmostEqual(radial_reactions(1, 14)[0], 3.75)
        self.assertLess(radial_reactions(PEAK_N, DB_SPAN_MM)[0], 3000)

    def test_wrap_reserve(self):
        self.assertAlmostEqual(turns_left(0), 20.75)
        self.assertGreater(turns_left(2500), 2)
        self.assertLess(turns_left(2540), 2)

    def test_friction(self):
        self.assertIsNone(wraps_required(1000, 0, 500))
        self.assertEqual(tail_minimum(1000, 0, 2), 1000)
        self.assertAlmostEqual(tail_minimum(1000, math.log(2)/(4*math.pi), 2), 500)
        for mu in (.02, .05, .08, .1, .15):
            count = wraps_required(PEAK_N, mu, PEAK_N / 2)
            self.assertLessEqual(tail_minimum(PEAK_N, mu, count), PEAK_N / 2)
            self.assertGreater(tail_minimum(PEAK_N, mu, count - 1), PEAK_N / 2)

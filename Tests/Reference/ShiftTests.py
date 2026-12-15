"""Integrity checks for the four-metre inlet shift."""
import unittest

from CompareProfiles import Sample
from CompareShift import corrections, extra_steps, validate_control
from CompareWave import source


class ShiftTests(unittest.TestCase):
    def test_return_flow_outside_breach(self):
        step = dict(step=1, end_s=72, dt_s=72, faces=2, net_m3=18, out_m3=1)
        a = dict(step=1, row=98, volume_m2_s=-1, normal_m3_s2=2, tangent_m3_s2=-3)
        b = dict(step=1, row=161, volume_m2_s=2, normal_m3_s2=3, tangent_m3_s2=1)
        self.assertEqual(source([step], iter([a, b]), shifted=True)[-1], (72, 18, 90, -36, 1))
        with self.assertRaises(ValueError):
            source([step], iter([a, b]))
        for bad in ([a, dict(b, row=256)], [dict(a, row=-1), b], [a, dict(b, row=98)]):
            with self.assertRaises(ValueError):
                source([step], iter(bad), shifted=True)

    def test_clock_refinement(self):
        target = [0, 1, 2, 72]
        self.assertEqual(extra_steps([0, .75, 1, 1.875, 2, 72], target), (2, .25))
        for bad in ([0, 1, 2], [0, 1.01, 2, 72], [0, 1, 1, 2, 72], [0, 1, 72]):
            with self.assertRaises(ValueError):
                extra_steps(bad, target)

    def test_correction_volume(self):
        a = dict(step=2, from_row=200, to_row=201, volume_m3=.01)
        b = dict(step=3, from_row=210, to_row=212, volume_m3=.02)
        report = corrections([a, b], 3)
        self.assertAlmostEqual(report['moved_m3'], .03)
        self.assertAlmostEqual(report['outside_pair_m3'], .02)
        self.assertEqual(report['furthest_m'], .25)
        for edit in (dict(from_row=512), dict(to_row=200), dict(step=4), dict(volume_m3='nan')):
            with self.assertRaises(ValueError):
                corrections([dict(a, **edit)], 3)

    def test_same_coordinates(self):
        original = {x: [Sample(x, x-1, 1, 1, .2, .4, .1)] for x in range(36, 128)}
        cut = {x: original[x] for x in range(40, 128)}
        self.assertEqual(validate_control(original, cut), 0)
        cut[40] = []
        with self.assertRaises(ValueError):
            validate_control(original, cut)
        cut[40] = original[36]
        with self.assertRaises(ValueError):
            validate_control(original, cut)


if __name__ == '__main__':
    unittest.main()

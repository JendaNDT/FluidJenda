"""Integrity checks for the metre-by-metre profile analysis."""
import unittest

from CompareProfiles import XS, Sample, approach, axis, below, scan, snapshot


class ProfileTests(unittest.TestCase):
    def test_final_crossing_and_censoring(self):
        self.assertEqual(below([0, .9, .8, .85, .84], .85), .4)
        self.assertEqual(below([.6, .7, .8], .85), '')
        self.assertEqual(below([.9, .8, .9], .85), '')
        self.assertEqual(below([.85, .85, .8], .85), .2)

    def test_signed_window(self):
        # Net reverse flow into a reach from its east side. Positive fall
        # means lowering on the local patch, independent of total storage.
        series = [Sample(10-t/10, 5-2*t/10, 5+t/10, 3, 1-t/100, 1, 1) for t in range(11)]
        row = snapshot(series, 5)
        self.assertEqual(row['in_m3_s'], -1)
        self.assertEqual(row['out_m3_s'], -2)
        self.assertAlmostEqual(row['fall_m_s'], .1)
        self.assertEqual(row['stored_m3'], 5.5)

    def test_distinguish_inlet_bend_and_bridge(self):
        def sample(h):
            return [Sample(0, 0, 0, 0, h, 0, 0)]

        a = {x: sample(0) for x in XS}
        b = {x: sample(h) for x, h in [(36, 10), (90, 8), (98, 3), (99, 2), (100, 4), (101, 6)]}
        row = approach({'matched': a, 'fine': {**a, **b}}, 0)
        self.assertEqual(row['interior_peak_x_m'], 90)
        self.assertEqual(row['increasing_from_x_m'], 99)
        self.assertEqual(row['bypass_gap_m'], 6)
        reverse = approach({'matched': {**a, **b}, 'fine': a}, 0)
        self.assertEqual(reverse['interior_gap_m'], -8)
        self.assertEqual(reverse['increasing_from_x_m'], '')

    def test_chain(self):
        state = dict(tick=0, in_m3=100, lost_m3=8, stored_m3=92, depth_m=.5)
        rows = [dict(tick=0, x_m=x, axis_y_m=axis(x), in_m3=136-x, out_m3=135-x,
                     stored_m3=1, area_m2=2, lower_m=.5, upper_m=.6, axis_m=.7) for x in XS]
        self.assertEqual(axis(101)-3.5, 23.375)
        self.assertEqual(scan(iter(rows), [state], 'test')[1], 0)
        for edit in (dict(stored_m3=2), dict(in_m3=1, out_m3=0), dict(x_m=102),
                     dict(lower_m=.4), dict(axis_y_m=27), dict(upper_m='nan'),
                     dict(area_m2=.1), dict(area_m2=5), dict(tick=1)):
            with self.assertRaises(ValueError):
                scan(iter(rows[:65]+[dict(rows[65], **edit)]+rows[66:]), [state], 'test')
        for bad in [rows[:-1], rows+rows[:1]]:
            with self.assertRaises(ValueError):
                scan(iter(bad), [state], 'test')
        with self.assertRaises(ValueError):
            scan(iter(rows), [dict(state, lost_m3=9)], 'test')


if __name__ == '__main__':
    unittest.main()

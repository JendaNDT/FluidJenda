"""Conservation on a wet interface and regression of previously disputed journeys."""
import unittest

from CompareApproach import JOINS, verify_breach, wet_balance
from ComparePlacement import timings
from CompareUniform import DEPARTURES, compare


class ApproachTests(unittest.TestCase):
    def test_forebay(self):
        # The dam can drain both the initial storage and the water entering
        # through the join. A reverse flow across the join is also valid.
        r = dict(initial_m3=100, in_m3=10, dam_m3=25, west_m3=70, stored_m3=27,
                 forebay_m3=5, reach_m3=22, lost_m3=3)
        cut, error = wet_balance(r, 20)
        self.assertEqual((cut['west_m3'], cut['in_m3'], cut['stored_m3'], error), (75, 25, 22, 0))
        reverse = dict(r, in_m3=-2, west_m3=82, stored_m3=15, dam_m3=10, forebay_m3=8, reach_m3=7)
        self.assertEqual(wet_balance(reverse, 20)[1], 0)
        for bad in (dict(west_m3=71, stored_m3=26), dict(in_m3=25), dict(dam_m3=10),
                    dict(reach_m3=21, forebay_m3=6), dict(forebay_m3='nan'), dict(lost_m3=-1)):
            with self.assertRaises(ValueError):
                wet_balance(dict(r, **bad), 20)
        with self.assertRaises(ValueError):
            wet_balance(r, 0)

    def test_schedule(self):
        first = dict(end_s=.05, dt_s=.05, dam_m3_s=0, dam_m3=0, crest_m=3, width_m=0)
        second = dict(first, end_s=.1, dam_m3_s=2, dam_m3=.1, crest_m=3*(1-.05/4), width_m=2)
        self.assertEqual(list(verify_breach([first, second])), [first, second])
        for bad in (dict(width_m=2.25), dict(crest_m=0), dict(dam_m3=.2), dict(dam_m3_s='nan')):
            with self.assertRaises(ValueError):
                list(verify_breach([first, dict(second, **bad)]))

    def test_paired(self):
        rows = [dict(end_s=1, mode='mixed', order=1, west_cells=40960, east_cells=360448,
                     steps=10, solver_s=1, join_m=40),
                dict(end_s=1, mode='upstream', order=2, west_cells=32768, east_cells=393216,
                     steps=20, solver_s=2, join_m=32)]
        gauges = {k: [dict(steps=n*t) for t in range(11)] for n,k in enumerate(JOINS, 1)}
        self.assertEqual(len(timings(iter(rows), gauges, 1, JOINS)), 2)
        with self.assertRaises(ValueError):
            timings(iter([rows[0], dict(rows[1], join_m=40)]), gauges, 1, JOINS)

    def test_fixed_and_new_disagreements(self):
        peaks = []
        for m in (*JOINS, 'uniform'):
            for t in DEPARTURES:
                hit = t < {'mixed': 590, 'upstream': 596, 'uniform': 595}[m]
                p = .2 if hit else .199
                peaks.append(dict(mode=m, start_tick=t, peak_m=p, stride_2_m=p, stride_4_m=p,
                                  hit_step=0 if hit else -1))
        old, new = compare(peaks, tuple(JOINS))[:2]
        self.assertEqual((old['extra_passes'], new['extra_stops'], new['disputed_matches']), (5, 1, 5))
        self.assertEqual(new['different_s'], '59.5-59.5')


if __name__ == '__main__':
    unittest.main()

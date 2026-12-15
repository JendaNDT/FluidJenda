"""Reporting must compare identical physical cuts while allowing distinct CFL clocks."""
import unittest
from types import SimpleNamespace

from ComparePlacement import partition, timings


class PlacementTests(unittest.TestCase):
    def setUp(self):
        self.gauges = {mode: [dict(steps=t*n) for t in range(21)]
                       for mode, n in [('mixed', 4), ('local', 3)]}
        base = dict(end_s=1, order=1, mode='mixed', join_m=40, west_cells=40960,
                    east_cells=360448, steps=40, solver_s=2.)
        local = dict(end_s=1, order=2, mode='local', join_m=84, west_cells=86016,
                     east_cells=180224, steps=30, solver_s=1.5)
        self.rows = [base, local, dict(local, end_s=2, order=1), dict(base, end_s=2, order=2)]

    def test_paired_clocks(self):
        result = timings(iter(self.rows), self.gauges, 2)
        self.assertEqual([r['seconds'] for r in result], [2., 1.5, 1.5, 2.])
        for bad in (dict(end_s=2), dict(order=2), dict(mode='local'), dict(join_m=84),
                    dict(west_cells=1), dict(east_cells=2), dict(steps=30),
                    dict(solver_s=0), dict(solver_s='inf'), dict(solver_s='nan')):
            with self.assertRaises(ValueError):
                timings(iter([dict(self.rows[0], **bad), *self.rows[1:]]), self.gauges, 2)
        for rows in (self.rows[:-1], self.rows*2, self.rows[::-1]):
            with self.assertRaises(ValueError):
                timings(iter(rows), self.gauges, 2)

    def test_common_cut(self):
        profiles = {x: [SimpleNamespace(stored_m3=.5, in_m3=128-x)] for x in range(40, 128)}
        row = dict(initial_m3=100, dam_m3=70, west_m3=34, lost_m3=22)
        result = partition(row, profiles, 0, 40)
        self.assertEqual(result, dict(up_m3=56, net_m3=44, down_m3=22, lost_m3=22, dam_m3=70))
        self.assertEqual(result, partition(dict(row, west_m3=56), profiles, 0, 84))
        with self.assertRaises(ValueError):
            partition(row, profiles, 0, 84)
        profiles[84][0].in_m3 = 43
        with self.assertRaises(ValueError):
            partition(row, profiles, 0, 40)


if __name__ == '__main__':
    unittest.main()

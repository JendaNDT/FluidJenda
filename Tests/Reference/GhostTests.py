"""Integrity checks for the state-driven inlet analysis."""
import unittest

from CompareGhost import integrate, outside


class GhostTests(unittest.TestCase):
    def setUp(self):
        self.budget = [(0., 0., 0., 0., 0.), (1., 1., 4., -1., 0.)]
        self.times = [0., .25, 1.]
        self.rates = [dict(interval=1, end_s=.25, dt_s=.25, net_m3_s=-2, reverse_m3_s=2,
                           x_m4_s2=1, y_m4_s2=-4),
                      dict(interval=1, end_s=1, dt_s=.75, net_m3_s=2, reverse_m3_s=.5,
                           x_m4_s2=5, y_m4_s2=0)]

    def test_signed_flow(self):
        values, back = integrate(iter(self.rates), self.times, self.budget, True)
        self.assertEqual(values, self.budget)
        self.assertEqual(back, .875)
        for key in ('net_m3_s', 'x_m4_s2', 'y_m4_s2'):
            altered = [self.rates[0], dict(self.rates[1], **{key: 3})]
            with self.assertRaises(ValueError):
                integrate(iter(altered), self.times, self.budget, True)
            self.assertNotEqual(integrate(iter(altered), self.times, self.budget, False)[0], self.budget)

    def test_exchange_format(self):
        for bad in (dict(interval=2), dict(end_s=.3), dict(dt_s=.5), dict(reverse_m3_s=1),
                    dict(net_m3_s='nan'), dict(x_m4_s2='inf'), dict(y_m4_s2='nan')):
            with self.assertRaises(ValueError):
                integrate(iter([dict(self.rates[0], **bad), self.rates[1]]), self.times, self.budget, False)
        for rows in (self.rates[:1], self.rates*2):
            with self.assertRaises(ValueError):
                integrate(iter(rows), self.times, self.budget, False)

    def test_sparse_column(self):
        frame = dict(step=1, start_s=0, rows=1)
        cell = dict(step=1, row=0, h_m=.2, qx_m2_s=-.4, qy_m2_s=0)
        outside([frame], iter([cell]), self.budget)
        outside([dict(frame, rows=0)], iter([]), self.budget)
        for bad in (dict(row=-1), dict(row=256), dict(step=0), dict(h_m=-1),
                    dict(qx_m2_s='nan'), dict(qy_m2_s='inf')):
            with self.assertRaises(ValueError):
                outside([frame], iter([dict(cell, **bad)]), self.budget)
        for bad in (dict(rows=0), dict(start_s=1), dict(rows=2)):
            with self.assertRaises(ValueError):
                outside([dict(frame, **bad)], iter([cell]), self.budget)
        with self.assertRaises(ValueError):
            outside([dict(frame, rows=2)], iter([cell, cell]), self.budget)


if __name__ == '__main__':
    unittest.main()

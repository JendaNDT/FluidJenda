"""Conservation and timing for the two-way interface."""
import unittest

from CompareCoupled import balance, ledger


class CoupledTests(unittest.TestCase):
    def setUp(self):
        self.times = [0., .25, 1.]
        first = dict(step=1, end_s=.25, dt_s=.25, forward_m3=2, reverse_m3=.5,
                     west_x_m4_s=3, east_x_m4_s=5, y_m4_s=-2, dam_m3=3)
        second = dict(first, step=2, end_s=1., dt_s=.75, forward_m3=0, reverse_m3=.75)
        self.rows = [first, second]

    def test_signed_transfers(self):
        history, totals = ledger(iter(self.rows), self.times, {1.: 3.})
        self.assertEqual(history, [(0., 0., 0.), (1.5, .5, 3.), (.75, 1.25, 3.)])
        self.assertEqual(totals, dict(forward_m3=2., reverse_m3=1.25, west_x_m4_s=6.,
                                      east_x_m4_s=10., y_m4_s=-4., simultaneous_steps=1))

    def test_bad_rows(self):
        for bad in (dict(step=2), dict(end_s=.5), dict(dt_s=.3), dict(forward_m3='nan'),
                    dict(reverse_m3=-1), dict(west_x_m4_s='inf'), dict(y_m4_s='nan')):
            with self.assertRaises(ValueError):
                ledger(iter([dict(self.rows[0], **bad), self.rows[1]]), self.times, {})
        for rows in (self.rows[:1], self.rows*2):
            with self.assertRaises(ValueError):
                ledger(iter(rows), self.times, {})
        for dam in ({.25: 2}, {.5: 3}):
            with self.assertRaises(ValueError):
                ledger(iter(self.rows), self.times, dam)

    def test_internal_transfer(self):
        self.assertEqual(balance(True, 10, 4, 7, 3, 2, 1), 0)
        self.assertEqual(balance(False, 0, 4, 1, 3, 2, 1), 0)
        for a in ((True, 10, 4, 6, 3, 3, 1),  # correct total, wrong sides
                  (True, 10, 4, 11, 3, 2, 1),  # dam counted twice
                  (False, 0, 4, 1, 3, 3, 1), (False, 0, 4, 1, 3, 4, -1)):
            with self.assertRaises(ValueError):
                balance(*a)


if __name__ == '__main__':
    unittest.main()

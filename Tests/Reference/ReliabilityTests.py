"""Small synthetic cross-grid checks. No full valley solve required."""
import unittest

from CompareReliability import GRIDS, N, ROADS, summarize


class ReliabilityTests(unittest.TestCase):
    def compare(self, edits):
        # Both routes pass on all grids unless a test explicitly stops one.
        trips = {('test', 20, t, dx, road): (int((t, dx, road) in edits), 0)
                 for t in range(N) for dx in GRIDS for road in ROADS}
        windows, totals = summarize(trips, 'test', 20)
        return windows, {row['comparison']: row for row in totals}

    def test_equal(self):
        windows, totals = self.compare(set())
        self.assertEqual(len(windows), 1)
        self.assertEqual((windows[0]['first_tick'], windows[0]['last_tick']), (0, 600))
        self.assertTrue(all(row['disagree'] == 0 for row in totals.values()))

    def test_alternate_route(self):
        # C alone changes. B remains the first choice on all grids.
        windows, totals = self.compare({(0, .5, 'C'), (1, .25, 'C'), (600, 1, 'C')})
        self.assertEqual([row['last_tick'] for row in windows], [0, 1, 599, 600])
        self.assertEqual(totals['C']['intervals_s'], '0.0-0.1|60.0-60.0')
        self.assertEqual(totals['C']['disagree'], 3)
        self.assertEqual(totals['choice']['disagree'], 0)

    def test_middle_grid(self):
        _, totals = self.compare({(12, .5, 'B'), (12, .5, 'C')})
        self.assertEqual(totals['choice']['diff_100_25'], 0)
        self.assertEqual(totals['choice']['diff_50_25'], 1)
        self.assertEqual(totals['choice']['disagree'], 1)
        self.assertEqual(totals['choice']['intervals_s'], '1.2-1.2')


if __name__ == '__main__':
    unittest.main()

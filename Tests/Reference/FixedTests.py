import unittest
from CompareFixed import DEPARTURES, FIELDS, changes, schedule


class FixedTests(unittest.TestCase):
    def test_schedule(self):
        rows = [dict(interval=i//40+1, end_s=(i+1)/400, dt_s=.0025) for i in range(80)]
        self.assertEqual(schedule(rows, 3)[-1], .2)
        for bad in (rows[:-1], rows+[rows[-1]], [dict(rows[0], end_s=.00249)]+rows[1:],
                    [dict(rows[0], dt_s=.00249)]+rows[1:], [dict(rows[0], interval=2)]+rows[1:]):
            with self.assertRaises(ValueError):
                schedule(bad, 3)

    def test_changes(self):
        rows = [dict(mode=m, start_tick=t, **dict.fromkeys(FIELDS, .199))
                for m in ['mixed','upstream','uniform'] for t in DEPARTURES]
        new = [dict(rows[0], peak_m=.2)]+rows[1:]
        data = changes(rows, new)
        self.assertEqual((len(data), data[0]['changed_s'], sum(r['changed'] for r in data)), (9,'54.0-54.0',1))
        with self.assertRaises(ValueError):
            changes(rows, new[:-1])


if __name__ == '__main__':
    unittest.main()

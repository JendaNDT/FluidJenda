"""Classification and validation edge cases for the fourth full-valley grid."""
import tempfile
import unittest
from pathlib import Path

from CompareRefinement import baseline, choice, compare, intervals, load_sweep, measurements, write


class RefinementTests(unittest.TestCase):
    def test_original_disputes(self):
        actual = []
        for series in baseline().values():
            actual.append(sum(choice(a) != choice(b) for _, a, b in series))
        self.assertEqual(actual, [0, 0, 10, 4, 6, 4])

    def test_disputed_and_new(self):
        # The finest choice can differ from both earlier recommendations.
        choices = [('B', 'C', 'B', 'B'), ('C', 'C', 'B', 'C'),
                   ('B', 'C', 'B', 'wait'), ('B', 'B', 'B', 'wait'),
                   ('C', 'B', 'B', 'B')]
        result = compare('test', 20, 'choice', choices)
        self.assertEqual(result['disputed_50_25'], 3)
        self.assertEqual(result['follows_25'], 1)
        self.assertEqual(result['follows_50'], 1)
        self.assertEqual(result['neither'], 1)
        self.assertEqual(result['changed_after_agreement'], 1)
        self.assertEqual(result['diff_25_12_5'], 3)
        self.assertEqual(result['any_disagreement'], 5)
        self.assertEqual(result['intervals_25_12_5_s'], '0.1-0.3')
        self.assertEqual(result['newly_changed_s'], '0.3-0.3')

    def test_boundaries(self):
        self.assertEqual(intervals([]), '')
        self.assertEqual(intervals([0, 1, 3, 599, 600]), '0.0-0.1|0.3-0.3|59.9-60.0')

    def test_bad_samples(self):
        row = dict(case='pulse20', dx_m=.125, start_tick=0, route='B', limit_cm=20,
                   closed=0, stopped=1, forecast_stopped=1, end_s=0, end_y_m=8,
                   peak_m=.2, peak_s=0, wheel=0)
        with tempfile.TemporaryDirectory() as name:
            path = Path(name)
            for rows, reason in [([row], 'incomplete'), ([row, row], 'invalid journey'),
                                 ([dict(row, dx_m=.25)], 'invalid journey'),
                                 ([dict(row, peak_m=.199999)], 'stopping rule'),
                                 ([dict(row, forecast_stopped=0)], 'prediction')]:
                write(path/'pulse20-8.csv', rows)
                with self.assertRaisesRegex(ValueError, reason):
                    load_sweep(path, 'pulse20', 8)

    def test_measurement_bounds(self):
        row = dict(case='closed', dx_m=.125, cells=524288, sim_s=72, steps=720, retries=0,
                   initial_m3=42, out_m3=0, stored_m3=42, max_error_m3=0, seconds=100,
                   peak_rss_kib='')
        with tempfile.TemporaryDirectory() as name:
            path = Path(name)
            target = path/'closed-8-metrics.csv'
            write(target, [row])
            self.assertEqual(measurements(path, 'closed', 8)['peak_rss_kib'], '')
            for edit in [dict(sim_s=60), dict(cells=131072), dict(max_error_m3=1e-7),
                         dict(seconds='nan'), dict(peak_rss_kib=-1), dict(out_m3=.01)]:
                write(target, [dict(row, **edit)])
                with self.assertRaises(ValueError):
                    measurements(path, 'closed', 8)


if __name__ == '__main__':
    unittest.main()

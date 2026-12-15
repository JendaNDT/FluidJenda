"""Verify the breach and classification of disputed and previously unanimous cases."""
import unittest

from CompareUniform import DEPARTURES, MODES, check_steps, compare, opening


class UniformTests(unittest.TestCase):
    def test_schedule(self):
        self.assertEqual(opening(0), (0., 3.))
        self.assertEqual(opening(.099), (2., 3*(1-.099/4)))
        self.assertEqual(opening(.1), (2.5, 3*(1-.1/4)))
        self.assertEqual(opening(4), (12., 0.))
        self.assertEqual(opening(72), (12., 0.))
        first = dict(interval=1, step=1, end_s=.05, dt_s=.05, width_m=0, crest_m=3,
                     dam_m3_s=2, dam_m3=.1, lost_m3=0)
        second = dict(first, step=2, end_s=.1, width_m=2, crest_m=3*(1-.05/4),
                      dam_m3_s=-1, dam_m3=.05, lost_m3=.01)
        self.assertEqual(check_steps([first, second], 2), [(0, 0., 0.), (2, .05, .01)])
        for wrong in (dict(width_m=2.25), dict(crest_m=0), dict(step=3), dict(dt_s=.02),
                      dict(dam_m3=.2), dict(dam_m3_s='nan'), dict(lost_m3=-1), dict(interval=2)):
            with self.assertRaises(ValueError):
                check_steps([first, dict(second, **wrong)], 2)
        for incomplete in ([first], [first, second, second]):
            with self.assertRaises(ValueError):
                check_steps(incomplete, 2)

    def test_votes(self):
        peaks = []
        for m in MODES:
            for t in DEPARTURES:
                # The two candidates both pass at 540 and disagree at 541 and 542.
                hit = (t == 540 and m == 'uniform') or (t == 541 and m != 'mixed') or (
                    t == 542 and m == 'mixed')
                peak = .2 if hit else .199
                peaks.append(dict(mode=m, start_tick=t, peak_m=peak, stride_2_m=peak,
                                  stride_4_m=.199, hit_step=1 if hit else -1))
        mixed, local, _, _, sparse, _ = compare(peaks)
        self.assertEqual((mixed['disputed'], mixed['disputed_matches'], local['disputed_matches']),
                         (2, 0, 2))
        self.assertEqual((mixed['extra_passes'], mixed['extra_stops'], local['shared_differences']),
                         (2, 1, 1))
        self.assertEqual((local['different_s'], sparse['differences']), ('54.0-54.0', 0))
        for bad in (peaks[:-1], peaks[::-1], [dict(peaks[0], hit_step=0), *peaks[1:]],
                    [dict(peaks[0], stride_2_m=.21), *peaks[1:]]):
            with self.assertRaises(ValueError):
                compare(bad)


if __name__ == '__main__':
    unittest.main()

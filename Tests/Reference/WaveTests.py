"""Small independent checks of the boundary integration and reporting."""
import tempfile
import unittest
from pathlib import Path

from CompareGrids import write
from CompareWave import DEPARTURES, clock, decisions, gauge, source


class WaveTests(unittest.TestCase):
    def test_integration(self):
        step = dict(step=1, end_s=72, dt_s=72, faces=2, net_m3=54, out_m3=1)
        a = dict(step=1, row=104, volume_m2_s=1, normal_m3_s2=2, tangent_m3_s2=-3)
        b = dict(step=1, row=105, volume_m2_s=2, normal_m3_s2=3, tangent_m3_s2=1)
        self.assertEqual(source([step], iter([a, b]))[-1], (72, 54, 90, -36, 1))
        for bad in ([a], [b, a], [a, a], [a, b, b], [a, dict(b, row=152)],
                    [a, dict(b, normal_m3_s2='nan')], [a, dict(b, volume_m2_s=1)]):
            with self.assertRaises(ValueError):
                source([step], iter(bad))

    def test_substeps(self):
        budget = [(0,), (.5,), (1,)]
        a, b, c = [dict(interval=i, end_s=t) for i, t in [(1, .2), (1, .5), (2, 1)]]
        self.assertEqual(clock([a, b, c], budget), [0, .2, .5, 1])
        for bad in ([a, c], [c], [a, b], [b, b, c], [b, c, c], [dict(b, end_s=.51), c]):
            with self.assertRaises(ValueError):
                clock(bad, budget)

    def test_gauge(self):
        with tempfile.TemporaryDirectory() as name:
            root = Path(name)
            (root/'coarse').mkdir()
            times = [t*.1 for t in range(721)]
            budget = [(time, t, t, -t, 0) for t, time in enumerate(times)]
            rows = [dict(tick=t, interval=t, steps=t, retries=0, in_m3=t,
                         x_m4_s=t, y_m4_s=-t, err_m3=0, err_x_m4_s=0, err_y_m4_s=0,
                         stored_m3=t, lost_m3=0, source_out_m3=0, depth_m=t/720)
                    for t in range(721)]
            path = root/'coarse/wave.csv'
            write(path, rows)
            self.assertEqual(gauge(root, 'coarse', budget, times)[1]['peak_s'], 72)
            for edit in (dict(stored_m3=101), dict(steps=-1), dict(interval=999),
                         dict(err_y_m4_s=.1), dict(x_m4_s=0), dict(y_m4_s=100),
                         dict(stored_m3=99, lost_m3=1), dict(depth_m='nan')):
                write(path, rows[:100]+[dict(rows[100], **edit)]+rows[101:])
                with self.assertRaises(ValueError):
                    gauge(root, 'coarse', budget, times)

    def test_disjoint_windows(self):
        flags = {t: int(t in (540, 541, 543)) for t in DEPARTURES}
        other = {t: int(t == 543 or t == 600) for t in DEPARTURES}
        result = decisions(flags, other, 'test', 2)
        self.assertEqual(result['different_s'], '54.0-54.1|60.0-60.0')
        self.assertEqual(result['differences'], 3)
        self.assertEqual(result['sample_ms'], 5.)


if __name__ == '__main__':
    unittest.main()

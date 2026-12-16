"""Small analytic checks for zero drift, reversals, and release boundaries."""
import csv
import io
import unittest
from series import gap, hz, duration, motion, release, seconds, summary


class MotionTest(unittest.TestCase):
    def test_return_is_not_rest(self):
        rows = [{'gap_mm': v} for v in (10,9,10,12,10)]
        self.assertEqual(motion(rows,0,4),(0,6,3))
        self.assertEqual(motion(rows,1,3),(3,3,3))
        self.assertEqual(motion(rows,3,4),(-2,2,2))

    def test_boundaries(self):
        # A step at 1 s, a reversal at 2 s and then perfect rest.
        def sample(t):
            shift = -1 if hz <= t < 2*hz else 0
            return dict(gap_mm=47.5+shift, shift_mm=shift, velocity_mm_s=0,
                        water_N=gap.weight if t>0 else 0, bottom_N=gap.weight, top_N=0,
                        bottom_error_N=gap.weight-gap.buoyancy, top_error_N=0,
                        contact_N=0, density_N=gap.weight, layer_mm_s=float(t),
                        rms_mm_s=0, below_ml=900, on_block_ml=0, on_floor_ml=0,
                        min_mm=8.5, gap_min_mm=8.7)
        data = {('down',48): [sample(t) for t in range(-release('down'),duration*hz+1)]}
        rows = list(csv.DictReader(io.StringIO(seconds(data))))
        self.assertEqual(len(rows),10)
        self.assertEqual([float(r['change_mm']) for r in rows],[-1,1]+[0]*8)
        for k,r in enumerate(rows):
            self.assertEqual(float(r['net_N']),0)
            self.assertEqual(float(r['layer_mm_s']),k*hz+(hz+1)/2)
        windows = list(csv.DictReader(io.StringIO(summary(data))))
        self.assertEqual((float(windows[0]['change_mm']),float(windows[0]['travel_mm'])),(0,2))
        self.assertEqual((float(windows[1]['span_mm']),float(windows[1]['travel_mm'])),(0,0))


    def test_constant_downward_acceleration(self):
        # A known load produces -0.5 mm/s² for ten seconds. Account for
        # the mass in kg and keep the held impulse out of the first window.
        def sample(i):
            t = max(0, i/hz)
            shift = -.25*t*t
            water = gap.weight-.0005*gap.mass if i>0 else gap.weight
            return dict(gap_mm=47.5+shift, shift_mm=shift, velocity_mm_s=-.5*t,
                        water_N=water, bottom_N=water, top_N=0,
                        bottom_error_N=water-gap.buoyancy, top_error_N=0,
                        contact_N=0, density_N=water, layer_mm_s=0, rms_mm_s=0,
                        below_ml=900, on_block_ml=0, on_floor_ml=0,
                        min_mm=8.5, gap_min_mm=8.7)
        trace = [sample(i) for i in range(-release('up'),duration*hz+1)]
        data = {('up',38): trace}
        for sec, row in enumerate(csv.DictReader(io.StringIO(seconds(data))), 1):
            self.assertEqual(float(row['end_velocity_mm_s']), -.5*sec)
            self.assertEqual(float(row['peak_speed_mm_s']), .5*sec)
            self.assertEqual(float(row['mean_velocity_mm_s']), -.5*(sec-.5))
            self.assertEqual(float(row['travel_mm']), .5*(sec-.5))
            self.assertAlmostEqual(float(row['net_N']), -.0005*gap.mass)
        trace[-1]['velocity_mm_s'] = 0
        with self.assertRaises(ValueError):
            seconds(data)


if __name__ == '__main__':
    unittest.main()

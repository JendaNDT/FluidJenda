"""Check time alignment, direction and local controls independently of the stored results."""
import unittest
from series import align, contrast, trip


class ArrivalTest(unittest.TestCase):
    def test_control(self):
        self.assertEqual(contrast(3,-2,3,-2),(3,-2,-5,0,0,0))
        self.assertEqual(contrast(4,-1,3,-2),(4,-1,-5,1,1,0))
        self.assertEqual(contrast(2,1,3,-2),(2,1,-1,-1,3,4))

    def test_alignment(self):
        self.assertEqual(trip.sink.release('up')-trip.sink.release('down'),216)
        data = trip.read(trip.archive/'38-rise.csv')
        start = trip.sink.release('down')
        first = dict(frame=start,gap_mm=47.5,velocity_mm_s=0.)
        above = [first,*data]
        below = [dict(x,frame=x['frame']+216,stage=10) for x in above]
        align(above,below)
        # Discrepancies in free motion are expected, prescribed positions must agree.
        below[-1]['gap_mm'] += 3
        align(above,below)
        below[trip.leg]['gap_mm'] -= .1
        with self.assertRaises(ValueError):
            align(above,below)
        below[trip.leg]['gap_mm'] = above[trip.leg]['gap_mm']
        below[trip.release]['frame'] += 1
        with self.assertRaises(AssertionError):
            align(above,below)


if __name__=='__main__':
    unittest.main()

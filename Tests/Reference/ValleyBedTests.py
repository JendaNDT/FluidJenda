"""Small checks for the paired full-valley bed experiment."""
import tempfile
import unittest
from pathlib import Path

from CompareGrids import write
from CompareValleyBed import ELEVATION, native_peaks, summarize, wave


class ValleyBedTests(unittest.TestCase):
    def test_separate_new_and_resolved(self):
        result = summarize('area', {540: (0, 0, 1), 541: (0, 1, 1),
                                    542: (0, 1, 0), 543: (1, 1, 1), 544: (1, 1, 0)})
        self.assertEqual(result['original'], 3)
        self.assertEqual(result['remaining_s'], '54.1-54.1')
        self.assertEqual(result['resolved_s'], '54.0-54.0|54.4-54.4')
        self.assertEqual(result['new_s'], '54.2-54.2')
        self.assertEqual(result['changed_by_bed'], 3)
        self.assertEqual(result['parent_pass_s'], '54.0-54.0')

    def test_wave_checks(self):
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            (folder/'fine').mkdir()
            path = folder/'fine/wave.csv'
            rows = [dict(tick=t, steps=2*t, retries=0, initial_m3=1000,
                         stored_m3=1000-t, lost_m3=t, crossed_m3=t,
                         bed_m=ELEVATION['fine'], depth_m=t/720) for t in range(721)]
            write(path, rows)
            self.assertEqual(wave(folder, 'fine')[1]['peak_tick'], 720)
            for edit in [dict(tick=40), dict(steps=1), dict(lost_m3=2),
                         dict(bed_m=ELEVATION['parent']), dict(depth_m='nan')]:
                write(path, rows[:50]+[dict(rows[50], **edit)]+rows[51:])
                with self.assertRaises(ValueError):
                    wave(folder, 'fine')

    def test_native_stop_flag(self):
        with tempfile.TemporaryDirectory() as name:
            path = Path(name)
            r = dict(start_tick=540, dx_m=.125, wheel=0, peak_s=54, peak_m=.2, stopped=0)
            write(path/'controls-125.csv', [r])
            with self.assertRaisesRegex(ValueError, 'bad control peak'):
                native_peaks(path, 125)


if __name__ == '__main__':
    unittest.main()

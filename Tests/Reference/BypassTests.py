"""Small synthetic cases. Long full-valley replays live in CheckBypass."""
import csv
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import CompareBypass as study


class BypassTests(unittest.TestCase):
    def test_trajectory_does_not_stop(self):
        data = [[0.0]*12 for _ in range(5)]
        data[1][6] = .2
        data[3][0] = data[3][3] = .26
        data[4][3] = .26
        data[4][4] = .19
        data[1][5] = .3
        cell, flags = study.peak(data, 0)
        self.assertEqual((cell['wheel'], cell['peak_step'], cell['hit_step']), (0, 3, 1))
        self.assertEqual((cell['rl_m'], cell['rl_step']), (.2, 1))
        self.assertEqual(flags, [1, 1, 1])
        linear, flags = study.peak(data, 1)
        self.assertEqual((linear['hit_step'], linear['peak_step']), (-1, 4))
        self.assertEqual(flags, [0, 0, 0])
        self.assertEqual(study.peak(data, 2)[1], [1, 0, 0])

    def test_early_and_disjoint_passes(self):
        observed = {t: {250: int(t not in (544, 546)), 125: 1} for t in study.DEPARTURES}
        original = {g: {t: 1 for t in study.DEPARTURES} for g in study.GRIDS}
        row = study.summary('cell', 2, observed, original)
        self.assertEqual(row['different_s'], '54.4-54.4|54.6-54.6')
        self.assertEqual(row['pass_125_s'], '')
        self.assertEqual(row['changed_vs_live_250'], 2)

    @staticmethod
    def save(path, rows):
        with path.open('w', newline='') as f:
            writer = csv.writer(f)
            writer.writerow(['start_tick', 'elapsed_step']+
                            [f'{w}_{m}_m' for w in study.WHEELS for m in study.METHODS])
            writer.writerows(rows)

    @patch.object(study, 'DEPARTURES', range(540, 541))
    @patch.object(study, 'STEPS', 2)
    @patch.object(study, 'controls', return_value={540: 1})
    def test_common_location(self, _):
        with tempfile.TemporaryDirectory() as name:
            folder = Path(name)
            for grid in study.GRIDS:
                rows = [[540, step]+[h]*12 for step, h in
                        enumerate([.21, .22, .18] if grid == 250 else [.1, .2, .25])]
                self.save(folder/f'wheels-{grid}.csv', rows)
            rows = study.analyze(folder)['BypassPeaks']
            self.assertEqual(len(rows), 6)
            self.assertEqual(rows[0]['fl_m'], .22)
            self.assertEqual(rows[0]['matched_fl_m'], .18)
            self.assertTrue(all(r['matched_step'] == 2 for r in rows))

    @patch.object(study, 'DEPARTURES', range(540, 541))
    @patch.object(study, 'STEPS', 0)
    def test_invalid_series(self):
        row = [540, 0]+[.1]*12
        with tempfile.TemporaryDirectory() as name:
            path = Path(name)/'input.csv'
            for rows in [[], [row, row], [[541]+row[1:]], [row[:-1]], [row[:-1]+[.2]],
                         [row[:-1]+['nan']], [row[:-1]+[-1]]]:
                self.save(path, rows)
                with self.assertRaises(ValueError):
                    list(study.tracks(path, 250))


if __name__ == '__main__':
    unittest.main()

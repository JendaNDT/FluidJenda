"""Check the D02 section against geometry and SI units independently of the seed."""
import csv
import math
from pathlib import Path
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET


def verify(exe, root, n):
    directory = root / str(n)
    subprocess.run([exe, directory, str(n)], check=True)
    with (directory / 'section.csv').open(encoding='utf-8', newline='') as stream:
        rows = list(csv.DictReader(stream))
    assert len(rows) == n*n
    for index, row in enumerate(rows):
        k, i = divmod(index, n)
        z = (k + .5)/n
        expected = {
            'region': 1, 'revision': 1, 'time_s': 0,
            'x_m': (i + .5)/n, 'y_m': .5 + .5/n, 'z_m': z,
            'alpha': int(z < .5), 'beta': 1, 'pressure_Pa': max(0, 4905 - 9810*z),
            'u_m_s': 0, 'v_m_s': 0, 'w_m_s': 0,
        }
        assert expected.keys() == row.keys()
        for key, value in expected.items():
            assert math.isclose(value, float(row[key]), rel_tol=0, abs_tol=1e-10), (index, key, row)
    plot = ET.parse(directory / 'section.svg')
    points = plot.findall('.//{http://www.w3.org/2000/svg}circle')
    assert len(points) == n + 1
    for k, point in enumerate(points[:-1]):
        p = float(rows[k*n + n//2]['pressure_Pa'])
        assert abs(float(point.get('cx')) - (596 + 316*p/4905)) < .001
        assert abs(float(point.get('cy')) - (554 - 400*(k+.5)/n)) < .001
    assert '4905 Pa' in ''.join(plot.getroot().itertext())


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        folder = Path(tmp)
        for size in (20, 40, 80):
            verify(sys.argv[1], folder, size)
        for invalid in ('0', '-1', '80x', '9999999999999', '30'):
            assert subprocess.run([sys.argv[1], folder/'bad', invalid]).returncode == 2
        assert not (folder/'bad').exists()

"""A short live fill and an independent geometry check, without an archive."""
from pathlib import Path
import subprocess
import sys
import tempfile
from series import compare_cpp, near, read, solve

with tempfile.TemporaryDirectory() as folder:
    root = Path(folder)
    subprocess.run([sys.argv[1], root/'short.csv', '10', '9', '180', '480', 'half',
                    '38', '0', 'balance'], check=True)
    rows = read(root, 'short')
    assert len(rows) == 94
    near(rows[0]['central_ml'], 600, 'initial prism')
    near(rows[0]['far_ml'], 5400, 'perimeter band')
    near(solve(rows[0])[0], 120, 'initial level')
    near(solve(rows[0])[1], 1350, 'initial displacement')
    near(rows[-1]['delivered_ml'], 9, 'source')
    for r in rows:
        near(r['particles'], 9342+r['delivered_ml'], 'volume')
        near(r['inside_ml'], r['delivered_ml'], 'no overflow')
        near(r['entered_ml']+r['left_ml'], 0, 'no crossings')
    compare_cpp(sys.argv[2], rows, list(map(solve, rows)))

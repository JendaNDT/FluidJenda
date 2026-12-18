"""Bundle all ten measured XZ cuts and the Cycles reference into one offline file."""
from pathlib import Path
import base64
import csv
import json
import sys
from compare import CASES, read

root = Path(sys.argv[1])
with (root/'runs.csv').open() as f:
    runs = list(csv.DictReader(f))
if [r['name'] for r in runs] != CASES:
    raise ValueError('Missing runs')
for run in runs:
    key = run['name']
    frames = read(root, key)
    data = (root/key/'slice.bin').read_bytes()
    if len(frames) != 601 or len(data) != 2*601*int(run['n'])*int(run['nz']):
        raise ValueError(key)
    run['slice'] = base64.b64encode(data).decode()
    run['frames'] = frames
with (root/'optics.csv').open() as f:
    optics = list(csv.DictReader(f))
html = Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
html = html.replace('@IMAGE@', base64.b64encode((root/'optika.png').read_bytes()).decode())
payload = json.dumps([runs, optics], separators=(',', ':'), allow_nan=False)
(root/'Smesi.html').write_text(html.replace('@DATA@', payload), encoding='utf-8', newline='\n')

"""Generate the desktop viewer entirely from exported measurements."""
import base64
import csv
import json
from pathlib import Path
import sys
from compare import CASES, load

root = Path(sys.argv[1])
data = {}
for name in CASES:
    for hz in (20, 40):
        key = name+str(hz)
        rows = load(root, key)
        with (root/key/'events.csv').open() as f:
            drips = [float(e['time_s']) for e in csv.DictReader(f) if e['kind']=='drip']
        data[key] = {'frames': rows, 'drips': drips}
template = Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
image = base64.b64encode((root/'led.png').read_bytes()).decode()
html = template.replace('@IMAGE@', image).replace('@DATA@', json.dumps(data, separators=(',', ':'), allow_nan=False))
(root/'Teplo.html').write_text(html, encoding='utf-8', newline='\n')

"""Pack the offline viewer from ImpactRun recordings, using only stdlib."""
from pathlib import Path
import base64, json, csv, sys

root=Path(sys.argv[1])
def records(name):
    with (root/(name+'.csv')).open() as f:
        return [{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]

data={key:records(key) for key in ('impact','air','events')}
raw=(root/'impact.bin').read_bytes()
assert len(raw)==4*121*64*96*4 and len(data['impact'])==484
template=Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
(root/'Dopad.html').write_text(template.replace('__DATA__',json.dumps(data,separators=(',',':')))
    .replace('__BIN__',base64.b64encode(raw).decode('ascii')),encoding='utf-8')

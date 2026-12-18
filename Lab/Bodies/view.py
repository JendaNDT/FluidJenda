"""Pack the C++ measurements in a single offline desktop player."""
from pathlib import Path
import base64, json, csv, sys
from array import array

root=Path(sys.argv[1])
with (root/'bodies.csv').open() as f:
    rows=[{k:float(v) for k,v in row.items()} for row in csv.DictReader(f)]
values=array('f')
values.frombytes((root/'bodies.bin').read_bytes())
if sys.byteorder!='little':
    values.byteswap()
assert len(rows)==726 and len(values)==len(rows)*6144
packed=array('h',(round(v*1e6) for v in values))
if sys.byteorder!='little':
    packed.byteswap()
template=Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
(root/'Telesa.html').write_text(template.replace('__ROWS__',json.dumps(rows,separators=(',',':')))
    .replace('__BIN__',base64.b64encode(packed).decode('ascii')),encoding='utf-8')

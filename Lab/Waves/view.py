"""Pack native wave recordings into an offline desktop viewer."""
import base64
import csv
import json
import math
from pathlib import Path
import sys
import zlib

names='drop stone pair wall shoal wind water oil honey float'.split()


def pack(root):
    blob=(root/'waves.bin').read_bytes()
    if len(blob)!=len(names)*121*96*64*2:
        raise ValueError('Invalid grid size')
    with (root/'waves.csv').open() as stream:
        rows=list(csv.DictReader(stream))
    if len(rows)!=121*len(names):
        raise ValueError('Invalid table size')
    runs=[]
    for k,name in enumerate(names):
        series=rows[k*121:(k+1)*121]
        values=[]
        for n,r in enumerate(series):
            if r['scene']!=name or int(r['frame'])!=n or not math.isclose(
                    float(r['time_s']),n*float(series[-1]['time_s'])/120):
                raise ValueError('Clock or scene mismatch')
            values.append([float(r[key]) for key in ('time_s','energy_J','centre_m','body_m')])
        runs.append([float(series[0]['length_m']),float(series[0]['depth_m']),values])
    html=Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
    data=base64.b64encode(zlib.compress(blob,9)).decode('ascii')
    (root/'Vlny.html').write_text(html.replace('__WAVES__',data).replace('__RUNS__',
        json.dumps(runs,allow_nan=False,separators=(',',':'))),encoding='utf-8')


if __name__=='__main__':
    pack(Path(sys.argv[1]))

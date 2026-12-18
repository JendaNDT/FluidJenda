"""Pack the native recording and measured levels into a self-contained offline page."""
import base64
import csv
import json
from pathlib import Path
import sys
import wave
from compare import CASES, load

root = Path(sys.argv[1])
rows = []
path = root/'Zvuk.wav'
with wave.open(str(path)) as stream:
    assert stream.getparams()[:4] == (2,2,48000,48000*8*len(CASES))
    for name in CASES:
        folder = name+'-120-20'
        with wave.open(str(root/folder/'audio.wav')) as case:
            assert case.readframes(384000) == stream.readframes(384000)
        frames = load(root, folder)
        with (root/folder/'sources.csv').open() as f:
            for src in csv.DictReader(f):
                if src['kind']=='drop':
                    frames[int(src['tick'])-1].setdefault('dots',[]).append(
                        [round(float(src[k]),4) for k in ('x_m','y_m')])
        rows.append([{k:round(v,7) if isinstance(v,float) else v for k,v in r.items()} for r in frames])
html = Path(__file__).with_name('viewer.html.in').read_text(encoding='utf-8')
html = html.replace('@WAV@',base64.b64encode(path.read_bytes()).decode())
(root/'Zvuk.html').write_text(html.replace('@DATA@',json.dumps(rows,separators=(',',':'),allow_nan=False)),
                             encoding='utf-8',newline='\n')

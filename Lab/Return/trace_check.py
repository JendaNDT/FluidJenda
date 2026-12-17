"""Decode and compare one embedded trace with the original measurements."""
import base64
import struct
from .series import back, end, filename, gap, release


def number(text):
    return float(text.split()[0].replace('−','-').replace(',','.'))


def check_trace(trace,r,p,rows,steps,folder):
    assert trace['steps']==steps
    raw = (folder/f'{r}.csv.bin').read_bytes().split(b'\xff\xff')[-2:-1]
    raw += (folder/(filename(r,p)+'.bin')).read_bytes().split(b'\xff\xff')[:-1]
    assert len(raw)==len(trace['rows'])==len(rows)==end+1
    for i,shown in enumerate(trace['rows']):
        for k in ('shift_mm','velocity_mm_s','below_ml'):
            assert shown[k]==rows[i][k]
        group = [rows[i]]
        if i>back:
            boundary = release if i>release else back
            group = rows[boundary+1:i+1][-12:]
        for k in ('bottom_N','top_N','water_N','layer_mm_s','contact_N','density_N'):
            gap.near(shown[k],sum(a[k] for a in group)/len(group),1e-7)
        coords = base64.b64decode(shown['section'],validate=True)
        points = [(a+1300,b) for a,b in struct.iter_unpack('<HH',coords)]
        assert points and points == [(x,z) for x,z in struct.iter_unpack('<HH',raw[i])
                                     if abs(x-1650)<=350 and z<=800]

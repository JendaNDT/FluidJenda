"""Acceptance checks for regenerated source data, footage and offline viewer."""
import csv
from pathlib import Path
import subprocess
import sys
import json
from PIL import Image, ImageChops
from movie import sequence


def verify(root):
    with (root/'surface.csv').open() as stream:
        samples = list(csv.DictReader(stream))
    assert [(int(s['scene']),int(s['frame'])) for s in samples] == [
        (k,n) for k in range(7) for n in range(81 if k<4 else 61)]
    for s in samples:
        k, n = int(s['scene']), int(s['frame'])
        volume = (.5390625 if k<3 else .53125 if k==3 else 400000.)
        assert float(s['ledger_mm3']) == volume
        assert abs(float(s['mesh_mm3'])/volume-1) < .001
        if k<4:
            assert int(s['shells'])==(2 if k==3 and not n else 1)
    assert [int(r['received_ml']) for r in samples if r['frame']=='60' and int(r['scene'])>=4]==[400,400,69]
    for title in ['Kapky','Prelevani']:
        video = root/(title+'.mp4')
        args = ['ffprobe','-v','error','-select_streams','v:0','-show_streams','-of','json',str(video)]
        info = json.loads(subprocess.check_output(args))['streams'][0]
        assert info['codec_name']=='h264' and info['pix_fmt']=='yuv420p'
        assert (info['width'],info['height'],info['r_frame_rate'])==(1024,640,'24/1')
        assert int(info['nb_frames'])==sum(hold for _,_,hold in sequence(title))
        subprocess.run(['ffmpeg','-v','error','-xerror','-i',str(video),'-f','null','-'],check=True)
    with Image.open(root/'S-kaustikou.png') as a, Image.open(root/'Bez-kaustiky.png') as b:
        assert ImageChops.difference(a.convert('RGB'), b.convert('RGB')).getbbox()
    for title in ('Kapky','Prelevani','Optika'):
        assert (root/(title+'.blend')).stat().st_size>100000
    page = (root/'Makro.html').read_text(encoding='utf-8')
    assert page.count('data:video/mp4;base64,')==2 and page.count('data:image/png;base64,')==4
    print('OK · 507 meshes, three Blender files, both films, paired stills and embedded assets')


if __name__=='__main__':
    verify(Path(sys.argv[1]))

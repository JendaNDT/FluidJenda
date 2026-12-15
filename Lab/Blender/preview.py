"""Encode both Cycles sequences at quarter speed, with frame-specific gauge data."""
import argparse
import base64
import csv
import json
from pathlib import Path
import subprocess


cli = argparse.ArgumentParser(description=__doc__)
cli.add_argument('brook',type=Path)
cli.add_argument('--particles',type=Path,help='Directory with report/levels.csv and 32x8/PBF frames')
args = cli.parse_args()
root = args.brook.resolve()
folders = {name:root/name for name in ('FJ','FLIP')}
model,label = 'FJ','FluidJenda'
if args.particles:
    model,label = 'PBF','FluidJenda 3D'
    root = args.particles.resolve()/'report'
    folders['PBF'] = root.parent/'32x8/PBF'

with (root/'levels.csv').open() as f:
    rows = list(csv.DictReader(f))
if [int(r['frame']) for r in rows] != list(range(1,50)):
    raise ValueError('Expected exactly 49 measurement pairs')


def timecode(tick):
    # Boundaries between output samples, not on them. ASS uses centiseconds.
    cs = max(0,round(100*(tick/6-.02)))
    return f'0:00:{cs//100:02}.{cs%100:02}'


def subtitle(i, x, y, label, size, color, right=False):
    style = f'{{\\an{6 if right else 4}\\pos({x},{y})\\fs{size}\\c&H{color}&}}'
    return f'Dialogue: 0,{timecode(i)},{timecode(i+1)},Main,,0,0,0,,{style}{label}\n'


def film():
    text = """[Script Info]
ScriptType: v4.00+
PlayResX: 1088
PlayResY: 1656
[V4+ Styles]
Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, MarginL, MarginR, MarginV, Encoding
Style: Main,Noto Sans,46,&H00FFFFFF,&H000000FF,&H00000000,&H00000000,-1,0,0,0,100,100,0,0,1,0,0,4,0,0,0,1
[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""
    for i,r in enumerate(rows):
        for key,y,title,color in [(model,48,label,'CBEB68'),('FLIP',826,'Blender FLIP','7FCBFF')]:
            level = f"{100*float(r[key+'_staff_z_m']):.1f} cm".replace('.',',')
            text += subtitle(i,38,y,title,56,color)
            text += subtitle(i,801,y,'U LATĚ',32,'C6BC9E',True)
            text += subtitle(i,1050,y,level,53,'FAFAF1',True)
        text += subtitle(i,38,1609,'POTOK     /     4× ZPOMALENO',36,'C6BC9E')
        text += subtitle(i,1050,1609,f'SNÍMEK    {i+1:02} / 49',36,'FAFAF1',True)
    (root/'labels.ass').write_text(text,encoding='utf-8')
    base = ['ffmpeg','-loglevel','error','-y']
    for name in [model,'FLIP']:
        base += ['-framerate','6','-start_number','1','-i',str(folders[name]/'f%04d.png')]
    filters = ('[0:v]pad=544:389:0:49:0x102326[a];[1:v]pad=544:439:0:49:0x102326[b];'
               '[a][b]vstack=inputs=2,scale=1088:1656:flags=lanczos,fps=24,ass=labels.ass,format=yuv420p')
    subprocess.run(base+['-filter_complex',filters,'-c:v','libx264','-threads','2','-crf','18',
                         '-preset','veryfast','-movflags','+faststart','Potok.mp4'],cwd=root,check=True)


def web():
    data = {}
    for key,folder in folders.items():
        subprocess.run(['ffmpeg','-loglevel','error','-y','-i','f%04d.png','-c:v','libwebp',
                        '-quality','85','-threads','2','-start_number','1','f%04d.webp'],cwd=folder,check=True)
        urls = []
        for i in range(len(rows)):
            payload = (folder/f'f{i+1:04}.webp').read_bytes()
            urls.append('data:image/webp;base64,'+base64.b64encode(payload).decode('ascii'))
        data[key] = urls
    source = Path(__file__).with_name('compare.html').read_text(encoding='utf-8')
    (root/'Potok.html').write_text(source.replace('/*DATA*/null',json.dumps([rows,data])),encoding='utf-8')


for name,folder in folders.items():
    for k in range(1,50):
        if not (folder/f'f{k:04}.png').is_file():
            raise FileNotFoundError((name,k))
film()
web()

"""Compose Czech comparison films from the sampled Cycles frames, without interpolation."""
import csv
from pathlib import Path
from functools import lru_cache
import subprocess
import sys
from PIL import Image, ImageDraw, ImageFont

root = Path(sys.argv[1])
fonts = Path(sys.argv[2]) if len(sys.argv)>2 else Path('/usr/share/fonts/truetype/noto')
with (root/'surface.csv').open() as stream:
    samples = {(int(r['scene']), int(r['frame'])): r for r in csv.DictReader(stream)}
with (root/'drops.csv').open() as stream:
    drops = [row for row in csv.DictReader(stream) if row['on']=='1']
ink, muted, accent = '#f2f7fa','#a7bec9','#64dfd6'
tones = ['#76dfe5','#c6d6ef','#ffb768']
names = ['Sklo','Kov','Vosk','Spojení','Voda','Olej','Med']


@lru_cache(None)
def font(size,bold):
    return ImageFont.truetype(str(fonts/('NotoSans-Bold.ttf' if bold else 'NotoSans-Regular.ttf')),size)


def num(value, digits=1):
    return f'{float(value):.{digits}f}'.replace('.',',')


def layout(part, n):
    image = Image.new('RGB',(1024,640),'#091720')
    pen = ImageDraw.Draw(image)

    def label(x,y,text,size,color=ink,bold=False,right=False):
        pen.text((x,y),text,font=font(size,bold),fill=color,anchor='rm' if right else 'lm')

    def tile(k,x,y):
        with Image.open(root/'film'/f'{k}-{n}.png') as pic:
            image.paste(pic,(x,y))

    t = samples[part,n]
    elapsed = float(t['seconds'])
    title = {0:'Smáčivost povrchu',3:'Spojení dvou kapek',4:'Přelévání tří kapalin'}[part]
    label(52,37,'FLUIDJENDA    /    56       +       BLENDER    /    CYCLES',14,accent,True)
    label(52,83,title,34,bold=True)
    label(972,80,num(elapsed,3)+' s' if part==4 else num(elapsed*1000,3)+' ms',27,ink,True,True)
    pen.line((52,121,972,121),fill='#2b414e',width=2)
    if part==3:
        tile(3,52,170)
        label(552,177,'VODA     /     0,072 N/m',15,accent,True)
        label(552,224,'Dvě kapky' if n==0 else 'Jedna kapka',28,bold=True)
        for i,(tag,value) in enumerate([('Celkový objem','0,53125 µl'),('Počet částic','272'),
                ('Šířka',num(drops[243+n]['width_mm'],3)+' mm')]):
            label(552,287+46*i,tag,18,muted)
            label(970,287+46*i,value,20,bold=True,right=True)
        label(552,446,'Poloha částic bez gravitace',16,muted)
        caption='Na začátku oddělené. První spojený povrch je v záznamu po 0,475 ms.'
    else:
        for i in range(3):
            k, x, col = part+i, 52+316*i, tones[i]
            label(x,152,names[k],21,col,True)
            tag = 'cíl '+['40°','75°','115°'][i] if part==0 else '400 ml'
            label(x+288,154,tag,17,muted,right=True)
            tile(k,x,182)
            if part==0:
                value = num(drops[k*81+n]['apparent_deg'])+'°'
                label(x,503,'Odhad úhlu',17,muted)
            else:
                value = str(samples[k,n]['received_ml'])+' ml'
                label(x,503,'Dole v nádrži',17,muted)
            label(x+288,502,value,22,ink,True,True)
        caption = ('Stejný objem 0,539 µl. Úhel odhadujeme z výšky a průměru stopy kapky.'
                   if part==0 else 'Tři samostatné pokusy. Náklon nádoby '+num(t['angle_deg'],0)+'°. Dole počítáme částice pod 8 cm.')
    pen.rectangle((52,551,972,555),fill='#29414d')
    pen.rectangle((52,551,52+round(920*n/(60 if part==4 else 80)),555),fill=accent)
    label(52,593,caption,16,muted)
    return image


def sequence(title):
    # Hold the physically important start and end states. All intermediate
    # times come from native solver samples. No optical-flow retiming.
    if title=='Kapky':
        yield from ((0,n,24 if n in (0,80) else 6) for n in range(0,81,4))
        yield 3,0,24
        yield 3,1,6
        yield from ((3,n,24 if n==80 else 3) for n in range(2,81,2))
    else:
        yield from ((4,n,24 if n in (0,60) else 6) for n in range(0,61,2))


def encode(title):
    with subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-s','1024x640',
             '-pix_fmt','rgb24','-r','24','-i','-','-c:v','libx264','-preset','veryfast','-crf','16',
             '-pix_fmt','yuv420p','-movflags','+faststart',str(root/(title+'.mp4'))],stdin=subprocess.PIPE) as pipe:
        for part,n,hold in sequence(title):
            img = layout(part,n)
            data = img.tobytes()
            for _ in range(hold):
                pipe.stdin.write(data)
        pipe.stdin.close()
        if pipe.wait():
            raise RuntimeError('ffmpeg failed')


if __name__ == '__main__':
    encode('Kapky')
    encode('Prelevani')

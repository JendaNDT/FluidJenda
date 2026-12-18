"""Annotated height maps. Every video frame uses a native wave sample."""
from PIL import Image,ImageDraw,ImageFont
import numpy as np
from pathlib import Path
import csv
import subprocess
import sys
from functools import lru_cache

root=Path(sys.argv[1])
fonts=Path(sys.argv[2]) if len(sys.argv)>2 else Path('/usr/share/fonts/truetype/noto')
with (root/'bodies.csv').open() as stream:
    samples=list(csv.DictReader(stream))
waves=np.fromfile(root/'bodies.bin','<f4').reshape(6,121,64,96)
scenes=[
 ('Uvolněný plovák','Pohyb plováku budí vlny. Po odrazu od stěn se vracejí zpět.'),
 ('Pád kamene do vody','Ponořená koule vytlačí 57,91 ml. Průměrná hladina se zvedne o 0,107 mm.'),
 ('Loď a plovoucí bedna','Tah končí v čase 0,60 s. Vlna od lodi rozhýbe oranžovou bednu.'),
 ('Pomalejší průjezd','Při rychlosti 30 cm/s zanechává stejná loď menší brázdu.'),
 ('Opačný směr','Při obrácení tahu se příďová vlna a brázda zrcadlově prohodí.'),
 ('Mělčí voda','Rychlost tahu je opět 55 cm/s. Hloubka klesla z 12 na 7,5 cm.')]
peaks=[.0022,.02,.004,.004,.004,.004]
white='#f3fbff'
mint='#74e0d1'
gold='#ffbc78'
muted='#a3bfce'


@lru_cache(None)
def font(size,bold):
    return ImageFont.truetype(str(fonts/('NotoSans-Bold.ttf' if bold else 'NotoSans-Regular.ttf')),size)


def num(value,digits=2):
    return f'{float(value):.{digits}f}'.replace('.',',')


def tile(k,n,size):
    z=np.clip(waves[k,n,::-1,:]/peaks[k],-1,1)
    # One fixed symmetric colour scale throughout each experiment.
    value=np.sign(z)*np.sqrt(np.abs(z))
    rgb=np.array([19.,111.,133.])+np.maximum(value,0)[...,None]*[226,129,64]
    rgb+=np.minimum(value,0)[...,None]*[16,89,80]
    return Image.fromarray(rgb.astype('uint8')).resize(size,Image.Resampling.BICUBIC)


def frame(i,n):
    r=samples[i*121+n]
    pic=Image.new('RGB',(1152,648),'#07161f')
    d=ImageDraw.Draw(pic)
    def label(x,y,t,size=19,colour=white,bold=False,right=False):
        d.text((x,y),t,font=font(size,bold),fill=colour,anchor='rm' if right else 'lm')
    label(44,34,f'FLUIDJENDA    /    59       •       TĚLESA VE VODĚ      /      0{i+1}     Z     06',15,mint,True)
    title,note=scenes[i]
    label(44,84,title,36,white,True)
    label(1108,84,num(r['time_s'],3)+' s',29,mint,True,True)
    pic.paste(tile(i,n,(648,432)),(44,125))
    boat=i>=2
    stone=i==1
    if stone:
        d.ellipse((351,324,385,358),fill=gold if float(r['body_m'])>-.024 else None,outline=gold,width=2)
    else:
        y=276 if boat else 341
        d.rectangle((346,y-22,390,y+22),gold,'#4e2511',2)
    if boat:
        x=44+float(r['hull_m'])*720
        direction=-1 if i==4 else 1
        d.polygon([(x+direction*dx,373+dy) for dx,dy in [(-57,-20),(24,-25),(57,0),(24,25),(-57,20)]],
                  fill='#fff0d4',outline='#001421',width=2)
        d.rectangle((x-17,359,x+17,387),'#12303c')
    mode=('TAH' if n<36 else 'DOJEZD') if boat else 'POHLED Z BOKU'
    label(724,136,mode,17,mint,True)
    label(1108,136,'Hloubka '+num(float(r['depth_m'])*100,1)+' cm',17,mint,True,True)
    d.rectangle((724,165,1108,270),fill='#102f3a')
    d.rectangle((724,211,1108,211+430*float(r['depth_m'])),fill='#195468')
    z=211-430*(float(r['z_m'])-float(r['depth_m']))
    if stone:
        d.ellipse((906,z-10,926,z+10),fill=gold)
    else:
        d.rectangle((903,z-9,929,z+9),fill=gold)
    if boat:
        xx=724+float(r['hull_m'])*426
        d.rectangle((xx-33,201,xx+33,221),'#fff0d4')
        d.rectangle((xx-14,193,xx+14,201),'#d09162')
    d.line((724,211,1108,211),mint,2)
    values=[
        ('Práce pohonu',num(float(r['motor_J'])*1000)+' mJ',white) if boat else
        ('Vytlačený objem',num(r['volume_ml'])+' ml',white),
        ('Energie vln',num(float(r['waves_J'])*1000,3)+' mJ',white),
        ('Vlna za zádí' if boat else 'Vlna 20 cm od středu',num(float(r['wake_m'])*1e3,3)+' mm',mint),
        ('Vlna uprostřed' if stone else 'Zdvih tělesa',num(float(r['box_m' if stone else 'body_m'])*1e3,3)+' mm',gold)]
    for j,(title,value,col) in enumerate(values):
        label(724,300+j*34,title,18,col)
        label(1108,300+j*34,value,19,col,True,True)
    for key,col in [('wake_m',mint),('box_m' if stone else 'body_m',gold)]:
        d.line([(725+382*j/120,484-50*float(samples[i*121+j][key])/(.02 if stone else .0041)) for j in range(121)],col,2)
    xx=725+382*n/120
    d.line((xx,429,xx,540),white,width=2)
    label(724,559,'Mapa vln   ±'+num(peaks[i]*1000,1)+' mm    /    čas 0,4×',16,muted)
    label(44,605,note,20)
    return pic


with subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-s','1152x648',
        '-pix_fmt','rgb24','-r','24','-i','-','-c:v','libx264','-threads','2','-preset','veryfast','-crf','17',
        '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Telesa.mp4')],stdin=subprocess.PIPE) as pipe:
    for i in range(6):
        for n in range(121):
            image=frame(i,n)
            if n==33:
                image.save(root/f'film-{i}.png')
            pipe.stdin.write(image.tobytes())
    pipe.stdin.close()
    if pipe.wait():
        raise RuntimeError('ffmpeg failed')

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
with (root/'impact.csv').open() as stream:
    samples=list(csv.DictReader(stream))
waves=np.fromfile(root/'impact.bin','<f4').reshape(4,121,64,96)
with (root/'air.csv').open() as stream:
    air=list(csv.DictReader(stream))
scenes=[
 ('Pád z 20 cm','Jeden mililitr zvedne střední hladinu o 1,85 µm.'),
 ('Deset zásahů','Deset mililitrů vody dopadne z různých výšek mezi 6,5 a 20 cm.'),
 ('Pád z 5 cm','Objem zůstává stejný. Z menší výšky vznikne slabší vlna.'),
 ('Kontrola bez dopadu','Bez dopadu zůstávají hladina i plovák v klidu.')]
peaks=[.0005]*4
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
    label(44,34,f'FLUIDJENDA    /    58       •       DOPAD VODY      /      0{i+1}     ZE     04',15,mint,True)
    title,note=scenes[i]
    label(44,84,title,36,white,True)
    label(1108,84,num(r['time_s'],3)+' s',29,mint,True,True)
    pic.paste(tile(i,n,(648,432)),(44,125))
    label(724,136,'NÁDRŽ   90 × 60 cm    /    64,8 l',17,mint,True)
    d.rectangle((724,172,1108,267),fill='#102f3a')
    for a in air:
        if int(a['scene'])==i and int(a['frame'])==n:
            x,y=724+426*float(a['x_m']),260-370*float(a['z_m'])
            d.ellipse((x-5,y-5,x+5,y+5),fill='#a1dcff')
    d.rectangle((724,260,1108,267),fill=mint)
    d.rectangle((943,249,961,266),fill=gold)
    for j,(title,value,col) in enumerate([
        ('Dopadlo',r['hits']+' ml',white),
        ('Vzestup hladiny',num(float(r['base_m'])*1e6)+' µm',white),
        ('Vlna u plováku',num(float(r['float_m'])*1e6)+' µm',mint),
        ('Pohyb plováku',num(float(r['body_m'])*1e6)+' µm',gold)]):
        label(724,300+j*34,title,18,col)
        label(1108,300+j*34,value,19,col,True,True)
    for key,col in [('float_m',mint),('body_m',gold)]:
        d.line([(725+382*j/120,484-130000*float(samples[i*121+j][key])) for j in range(121)],col,2)
    xx=725+382*n/120
    d.line((xx,429,xx,540),white,width=2)
    label(724,559,'Mapa vln   -500 až +500 µm    /    čas 0,4×',16,muted)
    label(44,605,note,20)
    return pic


with subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-s','1152x648',
        '-pix_fmt','rgb24','-r','24','-i','-','-c:v','libx264','-preset','veryfast','-crf','17',
        '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Dopad.mp4')],stdin=subprocess.PIPE) as pipe:
    for i in range(4):
        for n in range(121):
            image=frame(i,n)
            if n==24:
                image.save(root/f'film-{i}.png')
            pipe.stdin.write(image.tobytes())
    pipe.stdin.close()
    if pipe.wait():
        raise RuntimeError('ffmpeg failed')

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
with (root/'waves.csv').open() as stream:
    samples=list(csv.DictReader(stream))
waves=(np.fromfile(root/'waves.bin','<u2').astype('f')-32768).reshape(10,121,64,96)/4000
peaks=np.max(np.abs(waves),axis=(1,2,3))
scenes=[
 ('Kapka deště','Krátký tlakový impulz','Povrchové napětí ovlivňuje rychlost krátkých vlnek.'),
 ('Dopad kamene','Širší tlakový impulz','Kruhy postupují ke stěnám a vracejí se zpět.'),
 ('Dva zdroje','Stejný čas i síla nárazu','Při setkání se výchylky hladiny sčítají.'),
 ('Odraz od stěny','Náraz u pravého okraje','Zlatá hrana označuje nejbližší pevnou stěnu.'),
 ('Přechod na mělčinu','Hloubka 16 → 4 cm','Rychlost vrcholu klesá z 1,26 na 0,64 m/s.'),
 ('Poryv větru','Pohyblivý tlak na hladinu','Po první sekundě se voda vlní bez dalšího buzení.'),
 ('Útlum v kapalinách','Stejná počáteční vlna','Čísla udávají zbývající podíl počáteční energie vlny.'),
 ('Plovák','Svislá odezva na vlnu','Zlatá křivka sleduje plovák, modrá hladinu uprostřed.')]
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
    z=waves[k,n,::-1,:]/peaks[k]
    # One fixed symmetric colour scale throughout each experiment.
    value=np.sign(z)*np.sqrt(np.abs(z))
    rgb=np.array([19.,111.,133.])+np.maximum(value,0)[...,None]*[226,129,64]
    rgb+=np.minimum(value,0)[...,None]*[16,89,80]
    return Image.fromarray(rgb.astype('uint8')).resize(size,Image.Resampling.BICUBIC)


def frame(i,n):
    k=i if i<7 else 9
    r=samples[k*121+n]
    pic=Image.new('RGB',(1152,648),'#07161f')
    d=ImageDraw.Draw(pic)
    def label(x,y,t,size=19,colour=white,bold=False,right=False):
        d.text((x,y),t,font=font(size,bold),fill=colour,anchor='rm' if right else 'lm')
    label(44,34,f'FLUIDJENDA    /    57       •       VLNĚNÍ HLADINY      /      0{i+1}     Z     08',15,mint,True)
    title,sub,note=scenes[i]
    label(44,84,title,36,white,True)
    label(1108,84,num(r['time_s'],3)+' s',29,mint,True,True)
    if i==6:
        for j,name in enumerate(['Voda','Olej','Med']):
            left=44+360*j
            label(left,176,name,24,white,True)
            pic.paste(tile(k+j,n,(344,230)),(left,210))
            ratio=float(samples[(k+j)*121+n]['energy_J'])/float(samples[(k+j)*121]['energy_J'])
            label(left,483,num(ratio*100,1)+' %',26,gold,True)
            d.rectangle((left,514,left+343,519),'#254458')
            d.rectangle((left,514,left+343*ratio,519),mint)
    else:
        pic.paste(tile(k,n,(648,432)),(44,130))
        if i==3:
            d.rectangle((685,130,692,561),gold)
        if i==7:
            d.ellipse((351,329,385,363),gold,white,width=2)
        label(732,165,sub,21,white,True)
        label(732,220,'Délka nádrže',18,muted)
        label(1108,220,num(r['length_m'])+' m',19,white,True,True)
        label(732,264,'Výška ve středu',18,muted)
        label(1108,264,num(float(r['centre_m'])*1000,3)+' mm',19,white,True,True)
        label(732,334,'ČASOVÝ PRŮBĚH VE STŘEDU',15,mint,True)
        d.line((732,432,1108,432),fill='#385363',width=2)
        for key,col in ([('centre_m',mint),('body_m',gold)] if i==7 else [('centre_m',mint)]):
            d.line([(732+376*f/120,432-70*float(samples[k*121+f][key])*1000/(6.5 if k==9 else peaks[k]))
                    for f in range(121)],fill=col,width=3)
        xx=732+376*n/120
        d.line((xx,354,xx,510),white,width=2)
        label(732,545,'Světlá místa jsou výš, tmavá níž.',16,muted)
    label(44,605,note,20)
    return pic


with subprocess.Popen(['ffmpeg','-loglevel','error','-y','-f','rawvideo','-s','1152x648',
        '-pix_fmt','rgb24','-r','24','-i','-','-c:v','libx264','-preset','veryfast','-crf','17',
        '-pix_fmt','yuv420p','-movflags','+faststart',str(root/'Vlny.mp4')],stdin=subprocess.PIPE) as pipe:
    for i in range(8):
        for n in range(121):
            image=frame(i,n)
            if n==48:
                image.save(root/f'film-{i}.png')
            pipe.stdin.write(image.tobytes())
    pipe.stdin.close()
    if pipe.wait():
        raise RuntimeError('ffmpeg failed')

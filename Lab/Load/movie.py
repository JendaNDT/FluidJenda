"""Synchronize the two water experiments, using only the actual captures."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([spill,i])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const c=film.getContext('2d');c.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   c.font='600 '+px+'px system-ui';c.fillStyle=color;c.textAlign=right?'right':'left';c.fillText(s,x,y)
 };
 frame=i;
 c.fillStyle='#071821';c.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   2 8',18,24,11,mint);
 text('Zpomaleno 4×',414,24,12,grey,true);
 text(spill?'Přelití přes okraj':'Kdy se zatopí nádoba?',18,59,27);
 text(spill?'Stejná náplň, jiný úhel puštění':'Stejná náplň, jiná hmotnost pláště',18,85,15,grey);
 text(fmt(i/30,2)+' s',412,85,15,gold,true);
 c.fillStyle='#244052';c.fillRect(18,97,396,3);
 c.fillStyle=gold;c.fillRect(18,97,396*i/60,3);
 for(let j=0;j<2;j++){
   const y=112+j*303;
   current=data[(spill?['tilt','mix']:['full','flood'])[j]];
   const v=current.values[i];scene(v);
   c.beginPath();c.roundRect(14,y,404,291,16);c.fillStyle='#102d3d';c.fill();
   text(spill?'Puštění z '+current.spec[2]+'°':'Dno '+fmt(v.base_mm,1)+' mm',30,y+26,16,white);
   text('Z nádrže uvnitř '+ml(v.entered_ml),402,y+26,15,sky,true);
   c.drawImage(el('scene'),22,y+33,388,250);
 }
 text('● Původní náplň',18,734,15,mint);text('● Voda z nádrže',414,734,15,sky,true);
 text('◆ Těžiště nádoby s vodou',18,755,13,gold);text('Řez 3D simulací',414,755,13,grey,true);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), device_scale_factor=2, offline=True)
    p.set_content((build/'Napln.html').read_text(encoding='utf-8'), timeout=60000)
    p.add_style_tag(content='#scene{width:388px;height:250px;aspect-ratio:auto}')
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Napln.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for spill, count in [(False, 61), (True, 61)]:
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [spill, i]))
                if not spill and i == 24:
                    (build/'Napln.png').write_bytes(png)
                repeats = 4 if i < count-1 else 30
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

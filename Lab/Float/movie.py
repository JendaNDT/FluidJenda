"""Film the floating and pouring experiments with two synchronized views."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([water,i])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const c=film.getContext('2d');c.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   c.font='600 '+px+'px system-ui';c.fillStyle=color;c.textAlign=right?'right':'left';c.fillText(s,x,y)
 };
 wet=water;frame=i;turn=3;
 c.fillStyle='#071821';c.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   2 7',18,24,11,mint);
 text(wet?'Zpomaleno 4×':'Skutečný čas',414,24,12,grey,true);
 text(wet?'Jak hluboko se ponoří?':'Kolik vody zůstane?',18,59,27);
 text(wet?'Stejná nádoba, jiná hmotnost':'Stejný náklon, jiná rozteč částic',18,85,15,grey);
 text(fmt(i/30,2)+' s',412,85,15,gold,true);
 c.fillStyle='#244052';c.fillRect(18,97,396,3);
 c.fillStyle=gold;c.fillRect(18,97,396*i/(wet?90:150),3);
 for(let j=0;j<2;j++){
   const y=112+j*303;mass=j?950:450;
   const mm=j?5:10;el('pitch').value='pour-'+mm;
   current=data[wet?'float-'+mass+'-12':'pour-'+mm+'-3'];
   const v=current.values[i];scene(v);
   c.beginPath();c.roundRect(14,y,404,291,16);c.fillStyle='#102d3d';c.fill();
   text(wet?'Výška dna':mm+' mm',30,y+26,17,white);
   text(wet?fmt(bottom(v),1)+' mm':'Uvnitř '+fmt(v[2],1)+' ml',402,y+26,17,mint,true);
   c.drawImage(el('scene'),22,y+33,388,250);
 }
 text(wet?'Žlutě je vyznačená rovnovážná výška dna.':'Klidné hladině při 45° odpovídá 800 ml.',18,733,15,gold);
 text(wet?'Svislý pohyb a kývání · řez 3D simulací':'Počáteční náplň 1 100 ml · řez 3D simulací',18,755,13,grey);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), device_scale_factor=2, offline=True)
    p.set_content((build/'Plovani.html').read_text(encoding='utf-8'), timeout=60000)
    p.add_style_tag(content='#scene{width:388px;height:250px;aspect-ratio:auto}')
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Plovani.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for wet, count in [(True, 91), (False, 151)]:
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [wet, i]))
                if wet and i == 15:
                    (build/'Plovani.png').write_bytes(png)
                repeats = (4 if wet else 1) if i < count-1 else 30
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

"""Film the same two 3D runs as the interactive lab, on a shared clock."""
import base64
from pathlib import Path
import shutil
import subprocess
from playwright.sync_api import sync_playwright

build = Path(__file__).resolve().parents[2]/'build/spill'
paint = """i=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const c=film.getContext('2d');c.scale(2,2);
 const label=(s,x,y,px,color=white,weight=600,right=false)=>{
   c.font=weight+' '+px+'px system-ui';c.fillStyle=color;
   c.textAlign=right?'right':'left';c.fillText(s,x,y)
 };
 c.fillStyle='#071821';c.fillRect(0,0,432,768);
 label('F L U I D J E N D A    /    2 6',20,24,11,mint);
 label('Zpomaleno 2×',412,24,12,pale,500,true);
 label('Co udělá váha vody?',20,59,28);
 const passed=(i-108)/30;
 label(passed<0?'Naklonění na 45°':i===108?'Puštění z 45°':'Po puštění',20,85,16,gold);
 label(fmt(Math.abs(passed),2)+' s'+(passed<0?' do puštění':''),412,85,16,gold,600,true);
 c.fillStyle='#254958';c.fillRect(20,98,392,3);
 c.fillStyle=gold;c.fillRect(20,98,392*(i-78)/(210-78),3);
 c.fillStyle=white;c.fillRect(20+392*(108-78)/(210-78),95,2,9);
 frame=i;
 for(const load of [0,1100]){
   const y=load?419:116;
   current=series['free-'+load];
   const v=current.points[i];scene(v);
   c.beginPath();c.roundRect(14,y,404,291,16);c.fillStyle='#102d3d';c.fill();
   label(load?'Na začátku 1 100 ml':'Prázdná nádoba',28,y+25,17,load?mint:blue);
   label('Uvnitř '+ml(v[2]),402,y+25,14,pale,500,true);
   c.drawImage(id('scene'),22,y+33,388,254);
 }
 label('Stejná osa a čas puštění',20,736,15,white);
 label('Řez 3D simulací',412,736,14,pale,500,true);
 label('V nádobě',20,757,13,mint);label('Na cestě',164,757,13,gold);label('V nádrži',412,757,13,blue,600,true);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which('chromium'))
    p = browser.new_page(viewport=dict(width=432, height=800), device_scale_factor=2, offline=True)
    p.set_content((build/'Odtok.html').read_text(encoding='utf-8'), timeout=60000)
    p.add_style_tag(content='#scene{width:388px;height:254px;aspect-ratio:auto}')
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '15', '-i', '-',
           '-vf', 'tpad=stop_mode=clone:stop_duration=1', '-codec:v', 'libx264', '-crf', '16',
           '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(build/'Odtok.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for i in range(78, 211):
            png = base64.b64decode(p.evaluate(paint, i))
            if i == 120:
                (build/'Odtok.png').write_bytes(png)
            encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

"""Portrait comparison at two contact radii, with pauses for the intervention."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build
from web import ticks

paint = """([t,r])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 7',18,24,12,mint);
 text('Odstup '+fmt(r/10,1)+' mm',414,24,14,gold,true);
 text('Co změní zastavení vody?',18,59,27);
 text(t===0?'Stejné polohy částic před prvním krokem':t===1?'První krok po zásahu':'Čas po zásahu',18,86,14,grey);
 text(fmt(t*1000/480,2)+' ms',414,86,14,white,true);
 draw(t,r);
 ctx.save();ctx.beginPath();ctx.roundRect(16,99,400,460,16);ctx.clip();
 ctx.drawImage(scene,16,99,400,460);ctx.restore();
 if(!t){
   text('Vpravo jsme zastavili všechny částice.',18,606,18,white);
   text('Světlé body značí rychlejší pohyb.',18,637,16,grey);
   text('Blok držíme 17,5 mm nad podlahou.',18,670,16,grey);
 }else{
   text(force(diff(r,'keep',t,'water_N')),24,587,18,mint);
   text('Rozdíl mezi směry',150,586,14,grey);
   text(force(diff(r,'zero',t,'water_N')),408,587,18,gold,true);
   ctx.save();ctx.translate(14,597);graph(ctx,404,122,r,t,0);ctx.restore();
 }
 text('Výpočet mimo Unreal Engine',18,745,13,grey);
 text(t?'Rozdíl sil (N)  /  čas (ms)':'Zvětšený pohled shora',414,745,13,grey,true);
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    page.set_content((build/'Restart.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-threads', '2', '-preset', 'veryfast', '-crf', '18',
           '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(build/'Restart.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for radius in (48,38):
            for i in ticks:
                img = base64.b64decode(page.evaluate(paint,[i,radius]))
                if i in (0,1,240,480):
                    (build/f'scene-{radius}-{i}.jpg').write_bytes(img)
                    if i == 1 and radius == 38:
                        (build/'Restart.jpg').write_bytes(img)
                for _ in range({0:72,1:54,480:45}.get(i,2)):
                    encoder.stdin.write(img)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

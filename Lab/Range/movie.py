"""Portrait playback for the four paired comparisons, paused at endpoints."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build
from web import ticks

paint = """([t,r,dir])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 8',18,24,12,mint);
 text('Mezera 17,5 mm',414,24,14,grey,true);
 text('Dosah odpuzování',18,63,29);
 text(dir==='down'?'Příjezd shora ↓':'Příjezd zdola ↑',18,96,17,white);
 text('Odstup od bloku '+fmt(r/10,1)+' mm',414,96,15,grey,true);
 draw(t,r,dir);
 ctx.save();ctx.beginPath();ctx.roundRect(16,113,400,266,16);ctx.clip();
 ctx.drawImage(scene,16,113,400,266);ctx.restore();
 text('Oranžová značí menší rozestupy částic.',18,406,15,grey);
 text('Síla vody (N)',18,444,16,white);
 text(fmt(t*1000/480,2)+' ms',414,444,16,gold,true);
 ctx.save();ctx.translate(14,454);graph(ctx,404,166,r,t,0,dir);ctx.restore();
 text('Klidový vztlak 19,87 N',18,646,14,sky);
 text('Tíha 23,11 N',414,646,14,white,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,666,396,1);
 text('Rychlost vody pod blokem',18,697,16);
 text(speed(series(r,'9',dir)[t].layer_mm_s),18,736,20,mint);
 text(speed(series(r,'8',dir)[t].layer_mm_s),414,736,20,gold,true);
 return film.toDataURL('image/jpeg',.92).split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    page.set_content((build/'Dosah.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-threads', '2', '-preset', 'veryfast', '-crf', '20',
           '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(build/'Dosah.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for radius in (48,38):
            for d in ('down','up'):
                for i in ticks:
                    img = base64.b64decode(page.evaluate(paint,[i,radius,d]))
                    if i == 480:
                        (build/f'scene-{radius}-{d}.jpg').write_bytes(img)
                        if radius == 48 and d == 'down':
                            (build/'Dosah.jpg').write_bytes(img)
                    for _ in range({0:20,1:18,480:48}.get(i,1)):
                        encoder.stdin.write(img)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

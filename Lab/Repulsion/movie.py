"""Portrait video of paired recordings in the offline canvas player."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([part,i])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 if(i===0){
   choose(part===0?0:1);
   mode.value=part===1?'0':'800';setup();
   rule.value=part===0?'short':'one';select()
 }
 const n=i*2,a=current.values[n],b=other.values[n];
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 2',18,26,12,mint);
 text(['01   /   Náplň 756 ml','02   /   Náplň 405 ml','03   /   Náplň 405 ml'][part],414,26,13,grey,true);
 text(['Kratší dosah','Slabší odpuzování','Stejná náplň po rázu'][part],18,67,28);
 text(['Dosah 13,5 a 12 mm. Postrčení dolů 0,80 m/s.','Obě nádoby necháme bez postrčení.','Oběma přidáme rychlost 0,80 m/s dolů.'][part],18,94,15,grey);
 text(fmt(a.time_s,2)+' s',18,125,16,gold);
 text(part?'Zpomaleno 3×':'Zpomaleno 2×',414,125,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,135,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,135,396*n/144,3);
 draw(n);
 ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,450,16);ctx.clip();
 ctx.drawImage(scene,16,153,400,450);ctx.restore();
 text('Rozdíl výšek v tomto snímku',18,639,16,grey);
 text(mm(Math.abs(a.base_mm-b.base_mm)),414,639,22,mint,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,662,396,1);
 text(['Dole zasáhl pomocný doraz.','V obou zůstalo všech 405 ml.','Postrčení pořád mění ponor.'][part],18,697,19);
 text(['Žlutá čára je 15 mm nad skutečným dnem.','Klidová výška podle výpočtu je 38,24 mm.','U slabší varianty o 6,05 mm místo 10,03 mm.'][part],18,720,15,grey);
 text('Výpočet mimo Unreal Engine',18,749,13,grey);text('Rozteč 15 mm',414,749,13,grey,true);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Odpuzovani.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Odpuzovani.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for part, count in enumerate([73, 73, 73]):
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [part, i]))
                if i == count-1:
                    (build/('Odpuzovani.png' if part == 0 else f'scene{part}.png')).write_bytes(png)
                repeats = (2 if part == 0 else 3) if i < count-1 else 60
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

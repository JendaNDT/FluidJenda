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
 const selected=part===0?pairs['half-10-36']:part===1?['push-540-0','push-540-800']:['push-756-0','push-756-800'];
 tab=part===0?0:2;
 [current,other]=selected.map(k=>data[k]);
 const a=current.values[i],b=other.values[i];
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 1',18,26,12,mint);
 text(['01   /   Směr pohybu','02   /   Náplň 540 ml','03   /   Náplň 756 ml'][part],414,26,13,grey,true);
 text(['Stejná výška, jiná síla?','Pomůže postrčení?','Kdy voda přeteče?'][part],18,67,28);
 text(part?'Dole přidáme rychlost 0,80 m/s směrem dolů.':'Obě nádoby se vrátí do výšky 50 mm.',18,94,15,grey);
 text(fmt(a.time_s,2)+' s',18,125,16,gold);
 text(part?'Zpomaleno 3×':'Zpomaleno 2×',414,125,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,135,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,135,396*i/(current.values.length-1),3);
 draw(i);
 ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,450,16);ctx.clip();
 ctx.drawImage(scene,16,153,400,450);ctx.restore();
 text(part?'Rozdíl v množství z nádrže':'Rozdíl sil v tomto snímku',18,639,16,grey);
 text(part?ml(b.bath_ml-a.bath_ml):force(a.force_N-b.force_N),414,639,22,mint,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,662,396,1);
 text(['Po zastavení se síly dál liší.','Okolní voda se dovnitř nedostala.','Voda z nádrže přetéká dovnitř.'][part],18,697,19);
 text(['V posledních 0,30 s je rozdíl '+force(current.means?current.means[5]-other.means[5]:0)+'.',
       'I bez přítoku klesla nádoba po rázu hlouběji.',
       'Nádoba se zastavila asi 27 mm nad dnem.'][part],18,720,15,grey);
 text('Výpočet mimo Unreal Engine',18,749,13,grey);text(part?'Rozteč 15 mm':'Rozteč 10 mm',414,749,13,grey,true);
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Cyklus.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Cyklus.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for part, count in enumerate([133, 73, 73]):
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [part, i]))
                if i == count-1:
                    (build/('Cyklus.png' if part == 0 else f'scene{part}.png')).write_bytes(png)
                repeats = (2 if part == 0 else 3) if i < count-1 else 60
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

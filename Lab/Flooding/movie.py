"""Portrait video of both complete, simultaneous simulations in real time."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """i=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 const a=topRows[i],b=bottomRows[i];
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 4',18,26,12,mint);
 text('Rozteč 10 mm',414,26,13,grey,true);
 text('Potopí se sama?',18,67,30);
 text('Dvě nádoby, stejná dávka, bez postrčení.',18,94,15,grey);
 text(fmt(a.time_s,2)+' s',18,125,16,gold);
 text('Dodáno '+ml(a.delivered_ml),414,125,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,135,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,135,396*i/limit,3);
 ctx.fillStyle=white;ctx.fillRect(18+396*previous/limit,132,2,9);
 draw(i);
 ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,450,16);ctx.clip();
 ctx.drawImage(scene,16,153,400,450);ctx.restore();
 text('Rozdíl výšek dna',18,639,16,grey);
 text(height(Math.abs(a.base_mm-b.base_mm)),414,639,22,mint,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,662,396,1);
 const part=i<141?0:i<243?1:i<330?2:i<480?3:4;
 text(['Zelená voda přitéká z dávkovače.','Dávka překročila nosnost o 331 g.',
 'Za hranicí původního pokusu','Dolní nádoba je pod hladinou.',
 'Kde se zastavila?'][part],18,697,18);
 text(['Modrá voda je původní obsah nádrže.','Sleduj, kolik vody přeteče přes okraj.',
 'V čase 8,1 s předchozí měření končilo.','Přerušovaná čára značí odhad hladiny.',
 'Žlutá čára je doraz 10 mm nad podlahou.'][part],18,720,14,grey);
 text('Výpočet mimo Unreal Engine',18,749,13,grey);
 text('Celkem '+ml(a.particles),414,749,13,grey,true);
 return film.toDataURL('image/jpeg',.95).split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Zaplaveni.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '17', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Zaplaveni.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for i in range(601):
            img = base64.b64decode(p.evaluate(paint, i))
            if i in (0, 243, 330, 600):
                (build/('Zaplaveni.jpg' if i == 600 else f'scene{i}.jpg')).write_bytes(img)
            for _ in range(60 if i == 600 else 1):
                encoder.stdin.write(img)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

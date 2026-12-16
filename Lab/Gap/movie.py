"""Portrait video of both complete, simultaneous simulations at half speed."""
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

 text('F L U I D J E N D A   /   3 5',18,26,12,mint);
 text('Zpomalení 2×',414,26,13,grey,true);
 text('Co drží blok nad dnem?',18,67,29);
 text('Stejná hmotnost, dvě nastavení kontaktu.',18,94,15,grey);
 text(fmt(i/30,2)+' s',18,125,16,gold);
 text(i<previous?'Řízená poloha':'Volný pohyb',414,125,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,135,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,135,396*i/limit,3);
 ctx.fillStyle=white;ctx.fillRect(18+396*previous/limit,132,2,9);
 draw(i);
 ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,450,16);ctx.clip();
 ctx.drawImage(scene,16,153,400,450);ctx.restore();
 text('Vztlak v klidu',18,636,14,grey);text('19,87 N',185,636,18,white,true);
 text('Tíha',243,636,14,grey);text('23,11 N',414,636,18,white,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,656,396,1);
 const part=i<60?0:i<115?1:i<153?2:i<218?3:i<252?4:i<288?5:6;
 text(['Co ukazují čísla uvnitř bloku?','Při klesání roste tlak zdola.',
 'Mezera klesá až na 10 mm.','Blok zvedáme zpět.',
 'Příprava na uvolnění','Teď blok klesá vlastní vahou.',
 'Klesání se výrazně zpomalilo.'][part],18,687,17);
 text(['Sílu vody za posledních 0,2 s.',
 'Voda chvílemi překoná tíhu bloku.','Rozteč částic je také 10 mm.',
 'Ve stejné výšce je teď síla vody jiná.','Hmotnost i objem zůstávají stejné.',
 'Pohybuje se jen ve svislém směru.','Síla vody se blíží tíze bloku.'][part],18,714,14,grey);
 text('Výpočet mimo Unreal Engine',18,749,13,grey);
 text('10 449 ml vody',414,749,13,grey,true);
 return film.toDataURL('image/jpeg',.95).split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Mezera.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '17', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Mezera.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for i in range(313):
            img = base64.b64decode(p.evaluate(paint, i))
            if i in (0, 90, 144, 312):
                (build/('Mezera.jpg' if i == 312 else f'scene{i}.jpg')).write_bytes(img)
            for _ in range(60 if i == 312 else 2):
                encoder.stdin.write(img)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

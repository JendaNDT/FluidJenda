"""Two synchronized comparisons. Render at half speed with pauses at key measurements."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([i,r])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,right=false)=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=right?'right':'left';ctx.fillText(s,x,y)
 };
 const a=data['down'+r][i],b=data['up'+r][i];
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 6',18,26,12,mint);
 text('Odstup '+fmt(r/10,1)+' mm',414,26,14,gold,true);
 text('Pět sekund nad dnem',18,66,30);
 text('Stejný blok, dva směry příjezdu.',18,92,16,grey);
 text(fmt(i/60,2)+' s',18,122,17,gold);
 text(i===early?'Konec zastávky v35':i<release?'Pevná mezera':i===release?'Uvolnění bloku':'Volný pohyb',414,122,15,white,true);
 draw(i,r);
 ctx.save();ctx.beginPath();ctx.roundRect(16,137,400,330,16);ctx.clip();
 ctx.drawImage(scene,16,137,400,330);ctx.restore();
 text('Rozdíl sil',18,496,16,grey);
 text(force(Math.abs(a.water_N-b.water_N)),414,496,21,mint,true);
 ctx.save();ctx.translate(14,504);graph(ctx,404,149,r,i,0);ctx.restore();
 text('Síla vody (N)',18,667,13,grey);
 text('Čas od příjezdu (s)',414,667,13,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,680,396,1);
 text(i<release?'Klidový vztlak 19,87 N  ·  Tíha 23,11 N':
      i===release?'Blok teď uvolníme z výšky 17,5 mm.':
      'Změna mezery po uvolnění',18,707,16);
 if(i>release){
   const delta=v=>(v.gap_mm>=17.5?'+':'')+mm(v.gap_mm-17.5);
   text(delta(a),18,739,18,mint);text(delta(b),414,739,18,gold,true)
 }else{
   text('Výpočet mimo Unreal Engine',18,739,13,grey);
   text('Zpomalení 2×',414,739,13,grey,true)
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    page = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    page.set_content((build/'Vydrz.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-threads', '2', '-preset', 'veryfast', '-crf', '18',
           '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(build/'Vydrz.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for radius in (48, 38):
            for i in range(27,421):
                img = base64.b64decode(page.evaluate(paint, [i,radius]))
                if i in (27,300,420):
                    (build/f'scene-{radius}-{i}.jpg').write_bytes(img)
                    if i == 300 and radius == 48:
                        (build/'Vydrz.jpg').write_bytes(img)
                for _ in range({27:24,300:30,420:42}.get(i,1)):
                    encoder.stdin.write(img)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

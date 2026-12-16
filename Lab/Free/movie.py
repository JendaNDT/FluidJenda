"""Portrait MP4 recorded from the offline renderer, at exact sample times."""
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
 const card=(x,y,w,h)=>{
   ctx.beginPath();ctx.roundRect(x,y,w,h,16);ctx.fillStyle=bg;ctx.fill()
 };
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   2 9',18,28,12,mint);
 text(['01   /   Plnění','02   /   Pohyb ve 3D','03   /   Pád s vodou'][part],414,28,13,grey,true);
 text(['Kdy se nádoba potopí?','Kdo nese váhu nádoby?','Kolik vody zbude?'][part],18,71,29);
 text(['Cíl 432 ml  ·  180 ml/s  ·  plášť 1 600 g','Stejný náraz na hladinu, různá hmotnost','432 ml uvnitř  ·  náraz na pevné dno'][part],18,99,15,grey);
 const end=part===0?117:60;
 text(fmt(i/30,2)+' s',18,135,16,gold);
 text(part?'Zpomaleno 4×':'Zpomaleno 2×',414,135,14,grey,true);
 ctx.fillStyle='#33586a';ctx.fillRect(18,148,396,3);
 ctx.fillStyle=gold;ctx.fillRect(18,148,396*i/end,3);
 if(part===0){
   if(tab!==0)choose(0);
   seek(i);card(12,169,408,472);ctx.drawImage(scene,16,171,400,467);
   text('●  Přidaná voda',18,673,15,mint);text('●  Voda z nádrže',414,673,15,sky,true);
   const v=reference().values[i];
   text(v.support_N?'Svislý model dosedl na dno.':v.from_bath_ml>.001?'Voda přetéká dovnitř.':'Statická mez je 425 ml.',18,712,21);
   text(v.support_N?'Částice zatím drží nádobu příliš vysoko.':'Sleduj rozdíl ve výšce okraje nad vodou.',18,741,15,grey)
 }else if(part===1){
   for(const [j,key] of ['swim','deck'].entries()){
     scene.height=730;c.setTransform(2,0,0,2,0,0);c.fillStyle=bg;c.fillRect(0,0,400,365);
     space(data[key],i,key,.35);
     const y=167+j*267;
     card(12,y,408,257);
     ctx.drawImage(scene,0,0,800,72,16,y,400,36);
     ctx.drawImage(scene,0,76,800,654,84,y+35,264,216)
   }
   text('Dole těžší nádobu zachytí rošt.',18,721,19);
   text('Voda může proudit i pod ním.',18,747,15,grey)
 }else{
   if(tab!==2)choose(2);
   el('az').value=24+i;seek(i);
   const v=data.load.values[i];
   card(12,169,408,373);ctx.drawImage(scene,16,173,400,365);
   text('Uvnitř',18,577,15,grey);text('Venku',414,577,15,grey,true);
   text(ml(v.inside_ml),18,618,32,mint);text(ml(432-v.inside_ml),414,618,32,gold,true);
   text('Svislá síla dna',18,664,16,grey);text(force(v.contact_z_N),414,664,18,white,true);
   text('Část vody vystříkne přes okraj.',18,715,19);
   text('Záznam výpočtu mimo Unreal Engine',18,743,14,grey)
 }
 return film.toDataURL().split(',')[1]
}"""
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
    p = browser.new_page(viewport=dict(width=432, height=800), offline=True)
    p.set_content((build/'Plneni.html').read_text(encoding='utf-8'), timeout=60000)
    cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
           '-codec:v', 'libx264', '-preset', 'veryfast', '-crf', '16', '-pix_fmt', 'yuv420p',
           '-movflags', '+faststart', str(build/'Plneni.mp4')]
    with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
        for part, count in enumerate([118, 61, 61]):
            for i in range(count):
                png = base64.b64decode(p.evaluate(paint, [part, i]))
                if i == count-1:
                    (build/('Plneni.png' if part == 0 else f'scene{part}.png')).write_bytes(png)
                repeats = (2 if part == 0 else 4) if i < count-1 else 48
                for _ in range(repeats):
                    encoder.stdin.write(png)
        encoder.stdin.close()
        if encoder.wait():
            raise SystemExit('ffmpeg failed')
    browser.close()

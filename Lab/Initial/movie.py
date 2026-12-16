"""Half-speed final second of the hold and release, plus a shared-scale recap."""
import base64
import shutil
import subprocess
from playwright.sync_api import sync_playwright
from series import build

paint = """([i,r,d])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,align='left')=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=align;ctx.fillText(s,x,y)
 };
 const way=d=>d==='down'?'Shora ↓':'Zdola ↑';
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   3 9',18,30,12,mint);
 text('Blok 2,356 kg',414,30,14,grey,'right');
 if(i>=0){
  const [a,b]=pairAt(d,r).map(s=>s[i]);
  text('Dosah od počátku',18,73,30);
  text('Příjezd bloku',18,105,15,grey);
  text(way(d),126,105,16);
  text('Odstup '+fmt(r/10,1)+' mm',414,105,15,grey,'right');
  text(fmt(i/60,2)+' s',18,137,19,gold);
  text(i<release?'Pevná mezera':i===release?'Uvolnění bloku':'Volný pohyb',414,137,16,white,'right');
  draw(i,r,d);
  ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,310,16);ctx.clip();
  ctx.drawImage(scene,16,153,400,310);ctx.restore();
  text('Mezera pod blokem (mm)',18,498,16);
  text('Čas od příjezdu (s)',414,498,13,grey,'right');
  ctx.save();ctx.translate(14,504);graph(ctx,404,159,r,d,i,0,240);ctx.restore();
  ctx.fillStyle='#33586a';ctx.fillRect(18,677,396,1);
  if(i<=release){
   text('Klidový vztlak 19,87 N',18,704,15,sky);
   text('Tíha 23,11 N',414,704,15,white,'right');
   text('V čase 5 s přestane držák působit.',18,738,16)
  }else{
   text('Rychlost vody pod blokem',18,704,15,grey);
   text(speed(a.layer_mm_s),18,738,19,mint);
   text(speed(b.layer_mm_s),414,738,19,gold,'right')
  }
 }else{
  text('Kam se blok posunul?',18,78,28);
  text('Po dvou sekundách volného pohybu',18,108,16,grey);
  const runs=[['down',48],['up',48],['down',38],['up',38]];
  const shift=(d,r)=>pairAt(d,r).map(s=>s[limit].gap_mm-17.5);
  const bound=Math.ceil(10*Math.max(...runs.flatMap(([d,r])=>shift(d,r).map(Math.abs))))/10;
  text('Pokles',18,160,14,grey);text('0 mm',196,160,14,grey,'center');text('Zvednutí',414,160,14,grey,'right');
  for(const [idx,[d,r]] of runs.entries()){
   const y=180+idx*121;
   ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(16,y,400,110,14);ctx.fill();
   text(way(d),30,y+26,16);text('Odstup '+fmt(r/10,1)+' mm',400,y+26,14,grey,'right');
   ctx.fillStyle='#628496';ctx.fillRect(195,y+37,2,63);
   shift(d,r).forEach((v,j)=>{
    const tone=j?gold:mint,h=y+52+32*j;
    text(j?'8 mm':'9 mm',30,h+5,14,tone);
    const x=196+v*92/bound;
    ctx.fillStyle=tone;ctx.fillRect(196,h-3,x-196,6);
    ctx.beginPath();ctx.arc(x,h,4,0,Math.PI*2);ctx.fill();
    text(change(v),400,h+5,14,tone,'right')
   })
  }
  text('Barva označuje dosah odpuzování.',18,696,15,grey);
  text('Měření mimo Unreal Engine',18,735,15,white);
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


def movie():
    with sync_playwright() as pw:
        browser = pw.chromium.launch(executable_path=shutil.which("chromium"))
        page = browser.new_page(viewport=dict(width=432, height=800), offline=True)
        page.set_content((build/'OdPocatku.html').read_text(encoding='utf-8'), timeout=60000)
        cmd = ['ffmpeg', '-v', 'error', '-y', '-f', 'image2pipe', '-framerate', '30', '-i', '-',
               '-codec:v', 'libx264', '-threads', '2', '-preset', 'veryfast', '-crf', '18',
               '-pix_fmt', 'yuv420p', '-movflags', '+faststart', str(build/'OdPocatku.mp4')]
        with subprocess.Popen(cmd, stdin=subprocess.PIPE) as encoder:
            for radius in (48, 38):
                for direction in ('down', 'up'):
                    for i in range(240,421):
                        img = base64.b64decode(page.evaluate(paint, [i,radius,direction]))
                        if i in (300,420):
                            (build/f'scene-{direction}-{radius}-{i}.jpg').write_bytes(img)
                        for _ in range({300:25,420:36}.get(i,1)):
                            encoder.stdin.write(img)
            final = base64.b64decode(page.evaluate(paint, [-1,0,'']))
            (build/'OdPocatku.jpg').write_bytes(final)
            for _ in range(180):
                encoder.stdin.write(final)
            encoder.stdin.close()
            if encoder.wait():
                raise SystemExit('ffmpeg failed')
        browser.close()


if __name__ == '__main__':
    movie()

"""Mobile comparison of all twelve measured trajectories and a still recap."""
from series import build, frames as limit
from Lab.Hold.player.film import movie

paint = """([i,key])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const label=(...args)=>text(ctx,...args);
 const foot=(s)=>label(s,18,739,14,grey);
 const line=y=>{ctx.fillStyle='#33586a';ctx.fillRect(18,y,396,1)};
 const name=k=>way(k.slice(0,-2))+'  ·  '+fmt(+k.slice(-2)/10,1)+' mm';
 const value=(k,j,f)=>series(k,j)[f].shift_mm;
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 label('F L U I D J E N D A   /   4 2',18,31,12,tones[0]);
 label('Objem bloku 2,025 l',414,31,14,grey,'right');
 label('Tři hmotnosti pod vodou',18,76,28);
 if(i>=0){
  label('Příjezd před uvolněním',18,112,14,grey);
  label(name(key),414,112,17,white,'right');
  label(fmt(i/hz,2)+' s',18,150,20,tones[2]);
  label(i===0?'Uvolnění bloku':i===limit?'Konec měření':'Od uvolnění  ·  2×',414,150,15,grey,'right');
  draw(i,key);
  ctx.save();ctx.beginPath();ctx.roundRect(16,168,400,216,16);ctx.clip();
  ctx.drawImage(scene,16,168,400,216);ctx.restore();
  label('Posun bloku (mm)',18,421,16);
  label('Čas od uvolnění (s)',414,421,13,grey,'right');
  ctx.save();ctx.translate(14,430);graph(ctx,404,196,key,i,0,0);ctx.restore();
  line(644);
  label('Prostřední blok váží stejně jako voda,',18,678,16);
  label('kterou vytlačil.',18,702,16);
  foot('Kladný posun znamená pohyb vzhůru.')
 }else{
  label('Posun po 10 sekundách (mm)',18,115,19);
  const mid=229,scale=95/Math.max(...cases.flatMap(k=>masses.map((g,j)=>Math.abs(value(k,j,limit)))));
  cases.forEach((key,n)=>{
   const y=137+133*n;
   ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(14,y,404,124,14);ctx.fill();
   label(name(key),28,y+25,15);
   label('pokles ←',mid-14,y+25,12,grey,'right');
   label('0',mid,y+25,12,grey,'center');
   label('→ vzestup',mid+14,y+25,12,grey);
   ctx.fillStyle='#7898a8';ctx.fillRect(mid,y+33,1,79);
   masses.forEach((g,j)=>{
    const a=value(key,j,limit),b=y+51+j*27,tone=tones[j];
    label(kg(g)+' kg',28,b,14,tone);
    ctx.fillStyle=tone;ctx.fillRect(mid,b-9,a*scale,8);
    ctx.beginPath();ctx.arc(mid+a*scale,b-5,4,0,Math.PI*2);ctx.fill();
    label(sign(a),400,b,15,tone,'right')
   })
  });
  label('Všechny řezy mají stejnou výchozí mezeru 47,5 mm.',18,703,14,grey);
  foot('Výpočet na CPU mimo Unreal Engine')
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


def frames():
    # 2x playback, with a second at release and a second after each run.
    for key in ('down48','up48','down38','up38'):
        for i in range(0,limit+1,4):
            still = f'scene-{key}-{i}' if i in (0,120,limit) else None
            yield [i,key], (30 if i==limit else 31 if i==0 else 1), still


if __name__ == '__main__':
    movie(build,'Hmotnost',paint,frames)

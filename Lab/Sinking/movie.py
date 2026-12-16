"""Two ten-second comparisons at real speed, plus pauses and a summary."""
from series import build, duration, hz, overlap
from Lab.Hold.player.film import movie

paint = """([i,r])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,align='left')=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=align;ctx.fillText(s,x,y)
 };
 const line=(y)=>{ctx.fillStyle='#33586a';ctx.fillRect(18,y,396,1)};
 const plot=(r,i,y,h)=>{ctx.save();ctx.translate(14,y);graph(ctx,404,h,r,i,0,0);ctx.restore()};
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   4 1',18,29,12,mint);
 text('Blok 2,356 kg',414,29,14,grey,'right');
 if(i>=0){
  text('Deset sekund pod hladinou',18,72,26);
  text('Výchozí mezera 47,5 mm',18,101,15,grey);
  text('Odstup '+fmt(r/10,1)+' mm',414,101,15,grey,'right');
  text(fmt(i/hz,2)+' s',18,136,20,gold);
  text(i===0?'Uvolnění bloku':i===cut?'Konec měření v40':i===limit?'Konec měření v41':'Od uvolnění',414,136,16,white,'right');
  draw(i,r);
  ctx.save();ctx.beginPath();ctx.roundRect(16,151,400,320,16);ctx.clip();
  ctx.drawImage(scene,16,151,400,320);ctx.restore();
  text('Posun bloku (mm)',18,504,16);
  text('Čas od uvolnění (s)',414,504,13,grey,'right');
  plot(r,i,511,154);
  line(680);
  if(i<cut){
   text('Oba bloky byly pět sekund ve stejné výšce.',18,710,15);
   text('Záporný posun znamená pokles.',18,739,15,grey)
  }else{
   text('Další posun od 2. sekundy',18,710,16,grey);
   const shift=s=>change(s[i].gap_mm-s[cut].gap_mm);
   const [a,b]=pairAt(r);
   text(shift(a),18,741,19,mint);
   text(shift(b),414,741,19,gold,'right')
  }
 }else{
  text('Jak se měnil posun bloku?',18,74,26);
  text('Záporná čísla znamenají pokles.',18,103,15,grey);
  for(const [idx,radius] of [48,38].entries()){
   const y=122+idx*284;
   ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(14,y,404,271,15);ctx.fill();
   text('Odstup '+fmt(radius/10,1)+' mm',28,y+28,16);
   text('Shora',281,y+28,15,mint,'right');
   text('Zdola',403,y+28,15,gold,'right');
   plot(radius,limit,y+35,134);
   for(const [k,[label,lo,hi]] of [['Po 2 s',0,cut],['Po 10 s',0,limit],['Jen 9–10 s',limit-hz,limit]].entries()){
    const top=y+191+k*30;
    text(label,28,top,15,grey);
    const [a,b]=pairAt(radius).map(s=>change(s[hi].gap_mm-s[lo].gap_mm));
    text(a,281,top,16,mint,'right');text(b,403,top,16,gold,'right')
   }
  }
  text('Svislá čára označuje konec měření v40.',18,711,15,sky);
  text('Výpočet mimo Unreal Engine',18,741,14,grey)
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


def frames():
    # 300 moving frames at 30 Hz plus one second at 0, 2 and 10 s.
    for r in (48,38):
        for i in range(0,duration*hz+1,2):
            still = f'scene-{r}-{i}' if i in (0,overlap*hz,duration*hz) else None
            yield [i,r], (30 if i == duration*hz else 31 if still else 1), still


if __name__ == '__main__':
    movie(build,'Klesani',paint,frames)

"""Final second of the hold, release and shared-scale recap."""
from series import build
from Lab.Hold.player.film import movie

paint = """([i,r,d])=>{
 const film=document.createElement('canvas');
 film.width=864;film.height=1536;
 const ctx=film.getContext('2d');ctx.scale(2,2);
 const text=(s,x,y,px,color=white,align='left')=>{
   ctx.font='600 '+px+'px system-ui';ctx.fillStyle=color;ctx.textAlign=align;ctx.fillText(s,x,y)
 };
 const way=d=>d==='down'?'Shora ↓':'Zdola ↑';
 ctx.fillStyle='#071821';ctx.fillRect(0,0,432,768);
 text('F L U I D J E N D A   /   4 0',18,30,12,mint);
 text('Blok 2,356 kg',414,30,14,grey,'right');
 if(i>=0){
  const [a,b]=pairAt(d,r).map(s=>s[i]);
  text('Vliv hloubky',18,73,30);
  text('Příjezd bloku',18,105,15,grey);
  text(way(d),126,105,16);
  text('Odstup '+fmt(r/10,1)+' mm',414,105,15,grey,'right');
  text(fmt(i/60,2)+' s',18,137,19,gold);
  text(i<release?'Pevná mezera':i===release?'Uvolnění bloku':'Volný pohyb',414,137,16,white,'right');
  draw(i,r,d);
  ctx.save();ctx.beginPath();ctx.roundRect(16,153,400,310,16);ctx.clip();
  ctx.drawImage(scene,16,153,400,310);ctx.restore();
  text('Posun bloku (mm)',18,498,16);
  text('Čas od příjezdu (s)',414,498,13,grey,'right');
  ctx.save();ctx.translate(14,504);graph(ctx,404,159,r,d,i,0,240);ctx.restore();
  ctx.fillStyle='#33586a';ctx.fillRect(18,677,396,1);
  if(i<=release){
   text('Klidový vztlak 19,87 N',18,704,15,sky);
   text('Tíha 23,11 N',414,704,15,white,'right');
   text('Při držení je nad blokem 32,5 mm vody.',18,738,16)
  }else{
   text('Rychlost vody pod blokem',18,704,15,grey);
   text(speed(a.layer_mm_s),18,738,19,mint);
   text(speed(b.layer_mm_s),414,738,19,gold,'right')
  }
 }else{
  text('Kam se blok posunul?',18,78,28);
  text('Po dvou sekundách volného pohybu',18,108,16,grey);
  const runs=[['down',48],['up',48],['down',38],['up',38]];
  const shift=(d,r)=>pairAt(d,r).map(s=>s[limit].shift_mm);
  const bound=Math.ceil(10*Math.max(...runs.flatMap(([d,r])=>shift(d,r).map(Math.abs))))/10;
  text('Pokles',18,160,14,grey);text('0 mm',196,160,14,grey,'center');text('Zvednutí',414,160,14,grey,'right');
  for(const [idx,[d,r]] of runs.entries()){
   const y=180+idx*121;
   ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(16,y,400,110,14);ctx.fill();
   text(way(d),30,y+26,16);text('Odstup '+fmt(r/10,1)+' mm',400,y+26,14,grey,'right');
   ctx.fillStyle='#628496';ctx.fillRect(195,y+37,2,63);
   shift(d,r).forEach((v,j)=>{
    const tone=j?gold:mint,h=y+52+32*j;
    text(j?'−30 mm':'Původní',30,h+5,14,tone);
    const x=196+v*92/bound;
    ctx.fillStyle=tone;ctx.fillRect(196,h-3,x-196,6);
    ctx.beginPath();ctx.arc(x,h,4,0,Math.PI*2);ctx.fill();
    text(change(v),400,h+5,14,tone,'right')
   })
  }
  text('Stejné ponoření, různé vzdálenosti ode dna.',18,696,15,grey);
  text('Měření mimo Unreal Engine',18,735,15,white);
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


if __name__ == '__main__':
    movie(build, 'Hloubka', paint)

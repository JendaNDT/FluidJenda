"""One-second slow start, twofold speed and a pause per pair. Shared final axis."""
from series import build, end, hz, trip
from Lab.Hold.player.film import movie

paint = """([i,r,p])=>{
 const film=document.createElement('canvas');
 film.width=1920;film.height=1080;
 const ctx=film.getContext('2d');ctx.scale(1.5,1.5);
 const label=(...args)=>text(ctx,...args);
 const line=y=>{ctx.fillStyle='#33586a';ctx.fillRect(44,y,1192,1)};
 const name=k=>'Odstup '+fmt(k/10,1)+' mm';
 const value=(k,q,j,f)=>series(k,q,j)[f].shift_mm;
 ctx.fillStyle='#071821';ctx.fillRect(0,0,1280,720);
 label('F L U I D J E N D A   /   4 5',44,48,17,tones[0]);
 label('Vliv počáteční rychlosti',44,106,42);
 label('Ponořený blok    ·    2,025 kg    /    2,025 l',1236,48,18,grey,'right');
 line(134);
 if(i>=0){
  label(name(r)+'     /     '+routes[p],1236,102,27,white,'right');
  label(eventLabel(i),44,185,25);
  label(clock(i),624,185,25,tones[1],'right');
  draw(i,r,p);
  ctx.save();ctx.beginPath();ctx.roundRect(44,211,580,290,18);ctx.clip();
  ctx.drawImage(scene,44,211,580,290);ctx.restore();
  label('Rozdíl poloh (µm)',660,185,25);
  label('Čas od uvolnění (s)',1236,185,17,grey,'right');
  ctx.save();ctx.translate(644,201);ctx.scale(1.45,1.45);graph(ctx,414,218,r,p,i,0,0,true);ctx.restore();
  line(536);
  label('Po vynulování minus původní poloha',44,585,19,grey);
  label(sign(measure(r,p,1,i,0,true),2)+' µm',44,636,34,'#c6e8ff');
  label('Vpravo jsme při uvolnění zastavili pohyb vody.',578,588,21);
  label('Polohy částic zůstaly stejné. Voda se může znovu rozproudit.',578,628,18,grey);
  label(i===limit?'Konečná poloha':i<hz?'Zpomalení 2×':'Zrychlení 2×',44,682,17,tones[0]);
  label('1 mm = 1 000 µm     /     CPU mimo Unreal Engine',1236,682,16,grey,'right')
 }else{
  label('Posun po 10 sekundách (mm)',1236,102,26,white,'right');
  const scale=138/Math.max(.001,...[48,38].flatMap(k=>paths.flatMap((_,q)=>directions.map((d,j)=>Math.abs(value(k,q,j,limit))))));
  [48,38].forEach((key,n)=>{
   const x=44+610*n,mid=x+286;
   ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(x,165,582,395,18);ctx.fill();
   label(name(key),x+23,211,26);
   label('pokles ←',mid-22,252,17,grey,'right');label('0',mid,252,17,grey,'center');label('→ vzestup',mid+22,252,17,grey);
   ctx.fillStyle='#7898a8';ctx.fillRect(mid,266,1,218);
   paths.forEach((g,q)=>{
    const y=329+110*q;
    label(['Shora','Zdola'][q],x+22,y,21);
    directions.forEach((d,j)=>{
     const v=value(key,q,j,limit),b=y-24+34*j,tone=tones[j];
     ctx.fillStyle=tone;ctx.fillRect(mid,b-6,v*scale,12);
     ctx.beginPath();ctx.arc(mid+v*scale,b,7,0,Math.PI*2);ctx.fill();
     label(sign(v,4),x+561,b+7,20,tone,'right')
    })
   });
   const span=j=>value(key,1,j,limit)-value(key,0,j,limit);
   label('Rozdíl mezi příjezdy (zdola − shora)',x+22,530,16,grey);
   directions.forEach((_,j)=>label(sign(span(j),4),x+441+119*j,530,18,tones[j],'right'))
  });
  label('●  Původní rychlosti',44,614,23,tones[0]);label('●  Po vynulování',390,614,23,tones[1]);
  label('Zásahem jsme změnili pouze rychlosti vody v okamžiku uvolnění.',44,658,19,grey);
  label('Výpočet na CPU mimo Unreal Engine',1236,658,17,grey,'right')
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


def frames():
    for r in trip.radii:
        for index,d in enumerate(('down','up')):
            for i in range(hz):
                yield [i,r,index],1,None
            for i in range(hz,end,4):
                yield [i,r,index],1,None
            yield [end,r,index],45,f'scene-{d}-{r}'


if __name__=='__main__':
    movie(build,'Rychlosti',paint,frames)

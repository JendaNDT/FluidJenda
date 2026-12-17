"""Show all six pairs at 2x, with the same position scale in the final chart."""
from series import build, trip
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
 label('F L U I D J E N D A   /   4 4',44,48,17,tones[0]);
 label('Vliv směru příjezdu',44,106,42);
 label('Ponořený blok    ·    2,025 kg    /    2,025 l',1236,48,18,grey,'right');
 line(134);
 if(i>=0){
  label(name(r)+'     /     '+routes[p],1236,102,27,white,'right');
  label(eventLabel(i),44,185,25);
  label(clock(i),624,185,25,tones[1],'right');
  draw(i,r,p);
  ctx.save();ctx.beginPath();ctx.roundRect(44,211,580,290,18);ctx.clip();
  ctx.drawImage(scene,44,211,580,290);ctx.restore();
  label('Posun bloku (mm)',660,185,25);
  label('Čas od uvolnění (s)',1236,185,17,grey,'right');
  ctx.save();ctx.translate(644,201);ctx.scale(1.45,1.45);graph(ctx,414,218,r,p,i,0,3);ctx.restore();
  line(536);
  label('Rozdíl poloh',44,591,23);
  label('Zdola minus shora',44,630,18,grey);
  label(sign(value(r,p,1,i)-value(r,p,0,i))+' mm',292,608,34,'#c6e8ff');
  label(['Oba bloky zůstaly při přípravě na místě.',
   'Oba bloky jsme zvedli o 2,5 mm a vrátili zpět.',
   'Oba bloky jsme spustili o 2,5 mm a vrátili zpět.'][p],660,591,21);
  label('Po dalších 5 s držení jsme je v čase 0 s uvolnili.',660,630,18,grey);
  label('Přehrávání 2×',44,684,16,tones[0]);
  label('Výpočet na CPU mimo Unreal Engine',1236,684,16,grey,'right')
 }else{
  label('Posun po 10 sekundách (mm)',1236,102,26,white,'right');
  const scale=153/Math.max(.001,...[48,38].flatMap(k=>paths.flatMap((_,q)=>directions.map((d,j)=>Math.abs(value(k,q,j,limit))))));
  [48,38].forEach((key,n)=>{
   const x=44+610*n,mid=x+311;
   ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(x,165,582,395,18);ctx.fill();
   label(name(key),x+23,211,26);
   label('pokles ←',mid-22,252,17,grey,'right');label('0',mid,252,17,grey,'center');label('→ vzestup',mid+22,252,17,grey);
   ctx.fillStyle='#7898a8';ctx.fillRect(mid,266,1,265);
   paths.forEach((g,q)=>{
    const y=314+91*q;
    label(['Kontrola','Nahoru ↑↓','Dolů ↓↑'][q],x+22,y,18);
    directions.forEach((d,j)=>{
     const v=value(key,q,j,limit),b=y-22+30*j,tone=tones[j];
     ctx.fillStyle=tone;ctx.fillRect(mid,b-6,v*scale,12);
     ctx.beginPath();ctx.arc(mid+v*scale,b,7,0,Math.PI*2);ctx.fill();
     label(sign(v),x+561,b+7,20,tone,'right')
    })
   })
  });
  label('●  Příjezd shora',44,614,23,tones[0]);label('●  Příjezd zdola',330,614,23,tones[1]);
  label('Šipky označují pohyb po příjezdu a před držením.',44,658,19,grey);
  label('Výpočet na CPU mimo Unreal Engine',1236,658,17,grey,'right')
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


def frames():
    for radius in trip.radii:
        for index,path in enumerate(trip.directions):
            for i in range(trip.release,trip.end+1,4):
                still = f'scene-{radius}-{path}' if i==trip.end else None
                count = 16 if i==trip.release else 15 if i==trip.end else 1
                yield [i,radius,index],count,still


if __name__=='__main__':
    movie(build,'Prijezd',paint,frames)

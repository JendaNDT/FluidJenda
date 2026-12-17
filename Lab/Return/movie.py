"""Show the round trip in slow motion, then the hold and release."""
from series import back, build, end, radii, release, leg as peak
from Lab.Hold.player.film import movie

paint = """([i,r])=>{
 const film=document.createElement('canvas');
 film.width=1920;film.height=1080;
 const ctx=film.getContext('2d');ctx.scale(1.5,1.5);
 const label=(...args)=>text(ctx,...args);
 const line=y=>{ctx.fillStyle='#33586a';ctx.fillRect(44,y,1192,1)};
 const name=k=>'Odstup '+fmt(k/10,1)+' mm';
 const value=(k,j,f)=>series(k,j)[f].shift_mm;
 const card=(x,y,w,h)=>{
  ctx.fillStyle=bg;ctx.beginPath();ctx.roundRect(x,y,w,h,18);ctx.fill()
 };
 ctx.fillStyle='#071821';ctx.fillRect(0,0,1280,720);
 label('F L U I D J E N D A   /   4 3',44,48,17,tones[0]);
 label('Návrat do stejné hloubky',44,106,42);
 label('Ponořený blok    ·    2,025 kg    /    2,025 l',1236,48,18,grey,'right');
 line(134);
 if(i>=0){
  const phase=i<=back?1:i<release?2:3;
  const mode=phase===2?2:0;
  label(name(r),1236,102,28,white,'right');
  label(eventLabel(i),44,185,25);
  label(clock(i),624,185,25,tones[2],'right');
  draw(i,r);
  ctx.save();ctx.beginPath();ctx.roundRect(44,211,580,314,18);ctx.clip();
  ctx.drawImage(scene,44,211,580,314);ctx.restore();
  label(mode===2?'Voda po odečtení tíhy (N)':'Posun bloku (mm)',660,185,25);
  label('Čas od uvolnění (s)',1236,185,17,grey,'right');
  ctx.save();ctx.translate(644,201);ctx.scale(1.45,1.45);graph(ctx,414,218,r,i,mode,phase);ctx.restore();
  const notes=[[],
   ['Dva bloky vychýlíme o 2,5 mm a vrátíme zpět. Kontrola zůstane na místě.',
    'Každý pokus začíná se stejnou polohou a rychlostí všech částic vody.'],
   ['Po návratu držíme bloky pět sekund ve výšce 47,5 mm nade dnem.',
    'Nad nulou převládá síla vody, pod ní tíha bloku. Uchycení obě síly vyrovnává.'],
   ['V čase 0 s jsme bloky uvolnili. Každý váží stejně jako voda, kterou vytlačil.',
    'Kladný posun znamená pohyb vzhůru. Směr v názvu označuje první pohyb před návratem.']][phase];
  line(556);
  label(notes[0],44,609,23);
  label(notes[1],44,654,19,grey);
  label(['','Zpomalení 10×','Zrychlení 2×','Skutečný čas'][phase],1236,609,21,tones[0],'right');
  label('CPU   /   480 kroků za sekundu',1236,654,16,grey,'right')
 }else{
  label('Posun po 10 sekundách (mm)',1236,102,26,white,'right');
  const scale=137/Math.max(.001,...[48,38].flatMap(k=>paths.map((_,j)=>Math.abs(value(k,j,limit)))));
  [48,38].forEach((key,n)=>{
   const x=44+610*n,mid=x+294;
   card(x,171,582,363);
   label(name(key),x+25,221,26);
   label('pokles ←',mid-22,264,17,grey,'right');
   label('0',mid,264,17,grey,'center');
   label('→ vzestup',mid+22,264,17,grey);
   ctx.fillStyle='#7898a8';ctx.fillRect(mid,280,1,206);
   paths.forEach((p,j)=>{
    const a=value(key,j,limit),b=322+j*69,tone=tones[j];
    label(names[j],x+25,b,19,tone);
    ctx.fillStyle=tone;ctx.fillRect(mid,b-14,a*scale,16);
    ctx.beginPath();ctx.arc(mid+a*scale,b-6,9,0,Math.PI*2);ctx.fill();
    label(sign(a),x+557,b,24,tone,'right')
   })
  });
  line(566);
  label('Před uvolněním jsme všechny bloky drželi pět sekund ve stejné hloubce.',44,614,23);
  label('Šipky ukazují pořadí pohybů před držením. Kontrolní blok jsme nevychýlili.',44,658,19,grey);
  label('Výpočet na CPU mimo Unreal Engine',1236,658,17,grey,'right')
 }
 return film.toDataURL('image/jpeg',.94).split(',')[1]
}"""


def frames():
    for radius in radii:
        for i in range(back):
            yield [i,radius], 20 if i==peak else 5, f'scene-{radius}-{i}' if i==peak else None
        for i in range(back,release,4):
            yield [i,radius], 1, None
        for i in range(release,end+1,2):
            still = f'scene-{radius}-{i}' if i in (release,end) else None
            yield [i,radius], 31 if i==release else 30 if i==end else 1, still


if __name__=='__main__':
    movie(build,'Navrat',paint,frames)

function text(ctx,s,x,y,size,color=white,align='left'){
 ctx.font='600 '+size+'px system-ui';ctx.fillStyle=color;ctx.textAlign=align;ctx.fillText(s,x,y)
}
function draw(i,r,p){
 c.setTransform(2,0,0,2,0,0);c.fillStyle=bg;c.fillRect(0,0,600,300);
 directions.forEach((g,j)=>{
  const v=series(r,p,j)[i],tone=tones[j],x=10+j*296,center=x+142;
  text(c,names[j],center,32,21,tone,'center');
  const raw=atob(v.section),word=k=>raw.charCodeAt(k)+256*raw.charCodeAt(k+1);
  const s=3.55,floor=244,edge=floor-(47.5+v.shift_mm)*s;
  c.save();c.beginPath();c.roundRect(x,47,284,198,10);c.clip();
  c.fillStyle='#061d2a';c.fillRect(x,47,284,198);
  for(let k=0;k<raw.length;k+=4){
   const a=center+(word(k)*.1-35)*s,b=floor-word(k+2)*.1*s;
   c.fillStyle='#60b4dc';c.beginPath();c.arc(a,b,9,0,Math.PI*2);c.fill()
  }
  c.fillStyle=tone+'36';c.fillRect(x,47,284,edge-47);
  c.fillStyle=tone;c.fillRect(x,edge-4,284,4);
  c.fillStyle=white;for(let a=x+2;a<x+284;a+=13)c.fillRect(a,floor-47.5*s-1,7,1.5);
  c.restore();
  text(c,sign(v.shift_mm)+' mm',center,281,24,white,'center')
 })
}

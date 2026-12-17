const bounds=new Map();
function domain(r,p,m,range,diff){
 const id=[r,p,m,range,diff].join('/');
 if(!bounds.has(id)){
  const [lo,hi]=views[range];
  let low=0,high=0;
  for(let j=0;j<2;j++)for(let k=lo;k<=hi;k++){
   const v=measure(r,p,j,k,m,diff);low=Math.min(low,v);high=Math.max(high,v)
  }
  const span=high-low;
  const unit=Math.max(.0001,10**Math.floor(Math.log10(Math.max(.0001,span)))/5);
  bounds.set(id,span?[Math.floor(low/unit-.4)*unit,Math.ceil(high/unit+.4)*unit]:[-1,1])
 }
 return bounds.get(id)
}
function graph(ctx,w,h,r,p,i,mode,range,diff=false){
 const [lo,hi]=views[range],[low,high]=domain(r,p,mode,range,diff);
 const x=k=>56+(w-72)*(k-lo)/(hi-lo),y=v=>h-32-(v-low)/(high-low)*(h-48);
 function line(a,b,u,v,tone){
  ctx.strokeStyle=tone;ctx.lineWidth=1;ctx.beginPath();ctx.moveTo(a,b);ctx.lineTo(u,v);ctx.stroke()
 }
 ctx.save();ctx.font='13px system-ui';ctx.textAlign='right';
 for(const v of [low,low/2,0,high/2,high]){
  if(v!==0 && Math.abs(y(v)-y(0))<17)continue;
  if((v===low/2||v===high/2)&&Math.abs(y(v)-y(0))<25)continue;
  const places=high-low<.02?4:high-low<.2?3:high-low<5?2:1;
  ctx.fillStyle=grey;ctx.fillText(fmt(v,places),51,y(v)+4,49);
  line(x(lo),y(v),x(hi),y(v),'#33586a')
 }
 ctx.setLineDash([4,3]);line(x(lo),y(0),x(hi),y(0),grey);ctx.setLineDash([]);
 if(lo<release && hi>release)line(x(release),8,x(release),h-28,'#83cfff');
 line(x(i),8,x(i),h-28,'#b4cfdb95');
 directions.forEach((g,j)=>{
  const tone=tones[j];
  ctx.setLineDash(j?[7,4]:[]);
  ctx.strokeStyle=tone;ctx.lineWidth=2.3;ctx.beginPath();
  for(let k=lo;k<=hi;k++)ctx.lineTo(x(k),y(measure(r,p,j,k,mode,diff)));
  ctx.stroke();ctx.setLineDash([]);
  ctx.fillStyle=tone;ctx.beginPath();ctx.arc(x(i),y(measure(r,p,j,i,mode,diff)),6-2*j,0,Math.PI*2);ctx.fill()
 });
 ctx.textAlign='center';
 for(const k of ticks[range]){
  ctx.fillStyle=grey;ctx.fillText(fmt((k-release)/hz,digits[range]),x(k),h-8)
 }
 ctx.restore()
}

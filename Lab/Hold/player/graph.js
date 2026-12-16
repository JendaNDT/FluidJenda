function graph(ctx,w,h,r,d,i,mode,first){
 const series=pairAt(d,r),key=keys[mode];
 const values=series.flatMap(a=>a.slice(first).map(v=>v[key]));
 if(mode===1)values.push(19.86525,23.11236);
 if(mode===2)values.push(0);
 if(mode===3)values.push(...distances);
 const low0=Math.min(...values),high0=Math.max(...values);
 const stride=mode===0 ? .025 : mode===3 ? .1 : high0-low0<6 ? .5 : 1;
 const low=mode===2?0:Math.floor(low0/stride-.1)*stride;
 const high=Math.ceil(high0/stride+.1)*stride;
 const x=k=>46+(w-62)*(k-first)/(limit-first),y=v=>h-32-(v-low)/(high-low)*(h-48);
 const rule=(a,b,u,v,tone,size=1)=>{
   ctx.strokeStyle=tone;ctx.lineWidth=size;ctx.beginPath();ctx.moveTo(a,b);ctx.lineTo(u,v);ctx.stroke()
 };
 ctx.save();ctx.font='12px system-ui';ctx.textAlign='right';
 for(const v of [low,(low+high)/2,high]){
   ctx.fillStyle=grey;ctx.fillText(fmt(v,mode===0?2:mode===3?2:1),40,y(v)+4);
   rule(x(first),y(v),x(limit),y(v),'#33586a')
 }
 ctx.setLineDash([4,3]);rule(x(release),10,x(release),h-28,grey);
 const ref=(n,tone)=>rule(x(first),y(n),x(limit),y(n),tone);
 if(mode===0)ref(originMM,sky);
 if(mode===1){ref(19.86525,sky);ref(23.11236,white)}
 if(mode===3)distances.forEach(v=>ref(v,grey));
 ctx.setLineDash([]);
 rule(x(i),8,x(i),h-28,'#b4cfdb95');
 series.forEach((s,j)=>{
   const color=j?gold:mint;
   ctx.setLineDash(j?[6,3]:[]);
   ctx.strokeStyle=color;ctx.lineWidth=2;ctx.beginPath();
   for(let k=first;k<=limit;k++)ctx.lineTo(x(k),y(s[k][key]));
   ctx.stroke();ctx.setLineDash([]);
   ctx.fillStyle=color;ctx.beginPath();ctx.arc(x(i),y(s[i][key]),j?3:5,0,Math.PI*2);ctx.fill()
 });
 ctx.textAlign='center';ctx.fillStyle=grey;
 for(let k=first;k<=limit;k+=first?30:60)ctx.fillText(fmt(k/60,k%60?1:0),x(k),h-8);
 ctx.restore()
}

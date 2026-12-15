function setupUnderpass(){
 const box=by('underpass'),tick=by('rainTime'),mode=by('rainCase'),pipe=by('rainPipe');
 const switches=['rainRiver','rainValve','rainPump'].map(by);
 const key='FluidJenda.underpass.v1';
 let trace=[],timer=0,slot;
 const selected=()=>[+mode.value,+pipe.value,...switches.map(b=>Number(b.getAttribute('aria-pressed')==='true'))];
 const config=()=>({version:1,values:selected(),time:+tick.value});
 function restoreSlot(){
  try{
   const data=JSON.parse(localStorage.getItem(key)),v=data?.values;
   if(data?.version===1&&Array.isArray(v)&&v.length===5&&[0,1,2,3].includes(v[0])&&[0,30,60,90,120].includes(v[1])
    &&v.slice(2).every(a=>a===0||a===1)&&Number.isInteger(data.time)&&data.time>=0&&data.time<=300)slot=data
  }catch{}
  by('rainLoad').disabled=!slot
 }
 function stop(){
  clearInterval(timer);timer=0;by('rainPlay').textContent='Přehrát'
 }
 function render(){
  const t=+tick.value,v=trace[t],end=trace[300];
  by('rainNow').textContent=t+' s';
  tick.setAttribute('aria-valuetext',t+' sekund');
  by('rainDepth').textContent=fmt(v[1],2)+' cm';
  by('rainVolume').textContent=fmt(v[0],2)+' m³';
  by('rainPeak').textContent=fmt(end[2],2)+' m³';
  by('rainDuration').textContent=fmt(end[3])+' s';
  by('rainFinal').textContent=fmt(end[0],2)+' m³';
  by('rainStatus').textContent=['Odtok stačí','Omezuje vpusť','Omezuje potrubí','Vzdutí řeky'][v[13]];
  by('rainStatus').style.color=v[13]?'var(--sand)':'var(--mint)';
  by('rainLine').setAttribute('x1',t+10);by('rainLine').setAttribute('x2',t+10);
  by('rainDot').setAttribute('cx',t+10);by('rainDot').setAttribute('cy',y(v[0]));
  const h=Math.min(64,v[1]*9);
  by('rainWater').setAttribute('height',h);by('rainWater').setAttribute('y',102-h);
  const items=[['Počáteční zásoba v půdě',12],['Déšť nebo přítok',4],['Z řeky',5],['Na vozovce',0],
    ['V půdě',6],['V šachtě',7],['Odvedeno potrubím',8],['Odčerpáno',9],['Výpar',10],['Odchylka bilance',11]];
  by('rainLedger').replaceChildren(...items.map(([name,i])=>{
   const row=document.createElement('div'),b=document.createElement('b');
   row.className='row';b.textContent=fmt(Math.abs(v[i])<1e-8?0:v[i],3)+' m³';row.append(name,b);return row
  }))
 }
 let y;
 function compute(){
  stop();
  const ptr=sim.underpass(...selected());
  if(!ptr){by('rainStatus').textContent='Chyba výpočtu';return}
  const numbers=new Float64Array(sim.memory.buffer,ptr,301*15);
  trace=Array.from({length:301},(_,i)=>numbers.slice(i*15,i*15+15));
  const top=Math.max(22,Math.ceil(trace[300][2]*1.12));
  y=x=>96-85*x/top;
  const line=trace.map((r,t)=>(t?'L':'M')+(10+t)+' '+y(r[0])).join(' ');
  by('rainCurve').setAttribute('d',line);
  by('rainArea').setAttribute('d',line+' L310 96H10Z');
  by('rainLimit').setAttribute('transform','translate(0 '+y(12)+')');
  by('rainNote').textContent=+mode.value<2?'Přiteče 27 m³ vody. Odtok vede přímo do potrubí.':
   'Déšť 108 mm/h trvá 150 s. Ze střech odtéká voda přímo, na zemi se část vsákne. Šachta pojme 1,5 m³.';
  render()
 }
 mode.onchange=pipe.onchange=compute;
 switches.forEach(b=>b.onclick=()=>{b.setAttribute('aria-pressed',String(b.getAttribute('aria-pressed')!=='true'));compute()});
 tick.oninput=()=>{stop();render()};
 by('rainPlot').onclick=e=>{
  const svg=by('rainPlot'),p=svg.createSVGPoint();p.x=e.clientX;p.y=e.clientY;
  tick.value=Math.round(p.matrixTransform(svg.getScreenCTM().inverse()).x-10);tick.oninput()
 };
 by('rainPlay').onclick=()=>{
  if(timer){stop();return}
  if(+tick.value>=300)tick.value=0;
  render();by('rainPlay').textContent='Pauza';
  timer=setInterval(()=>{tick.value=+tick.value+1;render();if(+tick.value>=300)stop()},50)
 };
 by('rainSave').onclick=()=>{
  stop();slot=config();by('rainLoad').disabled=false;
  try{localStorage.setItem(key,JSON.stringify(slot));by('rainMessage').textContent='Uloženo v tomto prohlížeči.'}
  catch{by('rainMessage').textContent='Uloženo do zavření stránky.'}
 };
 by('rainLoad').onclick=()=>{
  if(!slot)return;
  mode.value=slot.values[0];pipe.value=slot.values[1];tick.value=slot.time;
  switches.forEach((b,i)=>b.setAttribute('aria-pressed',String(!!slot.values[i+2])));
  compute();by('rainMessage').textContent='Scéna obnovena.'
 };
 by('showRain').onclick=()=>{
  playing=false;update();compute();box.showModal();box.scrollTop=0
 };
 by('closeRain').onclick=()=>box.close();box.onclose=stop;
 document.addEventListener('visibilitychange',()=>{if(document.hidden)stop()});
 restoreSlot();
 if(location.hash==='#podjezd')by('showRain').click()
}

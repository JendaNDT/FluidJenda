// Runs in an isolated worker with its own wasm memory. The forcing is the
// measured discharge through the 25 cm grid's gate at 0.1 second intervals.
function runFordWorker(){
 self.onmessage=async({data:{module,rates,mode}})=>{
  try{
   const stub=()=>8;
   const instance=await WebAssembly.instantiate(module,{wasi_snapshot_preview1:{fd_close:stub,fd_write:stub,fd_seek:stub}});
   const engine=instance.exports;
   engine._initialize();
   for(let t=1;t<=600;++t){
    const address=engine.fordStep(rates[t-1]??0,mode);
    if(!address)throw Error();
    const [depth,low,high,balance,added]=new Float64Array(engine.memory.buffer,address,5);
    if(![depth,balance,added].every(Number.isFinite)||Math.abs(balance)>1e-7)throw Error();
    self.postMessage({t,depth,low,high,added})
   }
  }catch{self.postMessage({failed:true})}
 }
}

function setupFord(module){
 const {grids:original,parent,fixed,rates}=__FORD_DATA__;
 const adaptive=[original[1],parent,original[2]];
 let grids=original;
 const bedStudy=()=>grids!==original;
 const size=cm=>fmt(cm,Number.isInteger(cm)?0:1);
 const slider=by('fordTick'),canvas=by('fordPlot'),panel=by('fordStudy');
 const shades=['#f5c780','#a6b0ff','#86e5ce'];
 const limit=()=>Number(by('fordLimit').value);
 const events=grid=>grid.events[limit()];
 const ranges=['whole','rise','fall'];
 const hint='Graf je připravený. Volitelný přepočet na telefonu může trvat několik minut. Zavřením přehledu ho zastavíš.';
 const time=t=>fmt(t/10)+' s';
 const costs=original.map(g=>size(g.cm)+' cm → '+fmt(g.seconds,2)+' s');
 by('fordCost').textContent='Čas výpočtu jedné minuty na cloudovém CPU (medián tří běhů) · '+costs.join('  /  ');
 let range='fall',worker=null;
 function plot(){
  if(panel.hidden||!by('comparison').open)return;
  const w=canvas.clientWidth,h=canvas.clientHeight,scale=window.devicePixelRatio||1;
  canvas.width=Math.round(w*scale);canvas.height=Math.round(h*scale);
  const c=canvas.getContext('2d');c.scale(scale,scale);
  const lo=Number(slider.min),hi=Number(slider.max),tick=Number(slider.value);
  const floor=range==='fall'?10:0;
  const top=range==='fall'?limit()+10:range==='rise'?60:80;
  const x=t=>35+(w-53)*(t-lo)/(hi-lo),y=cm=>11+(h-36)*(top-cm)/(top-floor);
  c.font='11px system-ui';c.fillStyle='#b5caca';c.lineWidth=1;c.textAlign='right';
  const bands=range==='fall'&&limit()===30?3:4;
  for(let i=0;i<=bands;i++){
   const cm=floor+(top-floor)*i/bands;
   c.fillText(cm+(i===bands?' cm':''),31,y(cm)+4);
   c.strokeStyle='#2d4249';c.beginPath();c.moveTo(x(lo),y(cm));c.lineTo(x(hi),y(cm));c.stroke();
  }
  c.textAlign='center';
  for(let i=0;i<=4;i++){
   const t=lo+(hi-lo)*i/4;
   c.fillText(fmt(t/10,t%10?1:0)+' s',x(t),h-7)
  }
  c.save();c.beginPath();c.rect(x(lo),8,x(hi)-x(lo),h-30);c.clip();
  const boundary=range==='fall'?limit()-3:limit();
  c.strokeStyle='#ff987d';c.setLineDash([5,4]);c.beginPath();
  c.moveTo(x(lo),y(boundary));c.lineTo(x(hi),y(boundary));c.stroke();c.setLineDash([]);
  grids.forEach((g,i)=>{
   c.strokeStyle=shades[i];c.lineWidth=2;c.beginPath();
   for(let t=lo;t<=hi;t++)c.lineTo(x(t),y(g.depths[t]));
   c.stroke()
  });
  c.strokeStyle='#fff9';c.lineWidth=1.5;c.beginPath();c.moveTo(x(tick),8);c.lineTo(x(tick),h-22);c.stroke();
  c.restore();
  grids.forEach((g,i)=>{
   const at=y(g.depths[tick]);
   if(at>=8&&at<=h-22){c.fillStyle=shades[i];c.beginPath();c.arc(x(tick),at,3.8,0,Math.PI*2);c.fill()}
  })
 }
 function showTime(){
  const t=Number(slider.value);
  by('fordTime').textContent=time(t);
  slider.setAttribute('aria-valuetext',time(t));
  const table=by('fordData');table.replaceChildren();
  grids.forEach((g,i)=>{
   const [closed,below,open]=events(g);
   const row=table.insertRow(),title=document.createElement('th');
   title.scope='row';row.append(title);
   const dot=document.createElement('span');dot.className='dot';dot.style.background=shades[i];
   title.append(dot,bedStudy()?size(g.cm)+' / '+size(i===1?25:g.cm):size(g.cm)+' cm');
   row.insertCell().textContent=fmt(g.depths[t])+' cm';
   const status=row.insertCell();
   const shut=t>=closed&&t<open;
   status.textContent=shut?(t>=below?'Prodleva':'Zavřeno'):'Volno';
   status.style.color=shut?(t>=below?'var(--sand)':'var(--alert)'):'var(--mint)';
   row.insertCell().textContent=time(range==='rise'?closed:open);
  });
  if(bedStudy()){
   const mm=(grids[1].depths[t]-grids[2].depths[t])*10;
   by('bedDelta').textContent=Math.abs(mm)<.05?'Rozdíl hloubek na síti 12,5 cm je pod 0,05 mm.':
    'Na převzatém dně je voda o '+fmt(Math.abs(mm))+' mm '+(mm>0?'hlubší':'mělčí')+' než na jemném dně.';
  }
  plot()
 }
 function effect(){
  const index=range==='rise'?0:2;
  const [,inherited,fine]=grids.map(g=>events(g)[index]);
  const event=index===0?'zavře':'otevře';
  const delta=inherited-fine;
  if(range==='whole'){
   const [start,,end]=events(grids[1]);
   return 'Na převzatém dně je brod zavřený od '+time(start)+' do '+time(end)+'. Přerušovaná čára značí mez '+limit()+' cm.';
  }
  return 'S jemnějším dnem se brod na síti 12,5 cm '+event+
   (delta?' o '+time(Math.abs(delta))+(delta>0?' dřív.':' později.'):' ve stejný čas.');
 }
 function view(next,keepTime=false){
  const previous=slider.value;
  range=next;
  const [closed,below,open]=events(grids[2]);
  const start=limit()===20?380:340;
  const [min,max,t]=range==='whole'?[0,600,200]:range==='rise'?[60,100,closed]:[start,start+120,open];
  slider.min=min;slider.max=max;slider.value=keepTime?previous:t;
  for(const name of ranges)by(name).setAttribute('aria-pressed',name===range);
  by('fordEvent').textContent=range==='rise'?'Zavření':'Otevření';
  by('fordConclusion').textContent=bedStudy()?effect():{
   rise:'Na síti 12,5 cm se brod zavře v čase '+time(closed)+'. Přerušovaná čára značí mez '+limit()+' cm.',
   fall:'Na síti 12,5 cm klesne hloubka pod '+(limit()-3)+' cm v čase '+time(below)+'. Po 2 s se brod otevře v čase '+time(open)+'.',
   whole:'Na síti 12,5 cm je brod zavřený od '+time(closed)+' do '+time(open)+'. Přerušovaná čára značí mez '+limit()+' cm pro zavření.'
  }[range];
  showTime()
 }
 function stop(text,elapsed=''){
  by('computeTime').textContent=elapsed;
  if(worker){worker.terminate();worker=null}
  by('compute').textContent=bedStudy()?'Přepočítat převzaté dno':'Přepočítat 12,5 cm';
  by('fordProgress').hidden=true;
  by('computeInfo').textContent=text;
 }
 function compute(){
  if(worker){stop('Přepočet zastaven. Graf dál ukazuje uložené měření.');return}
  const failed=()=>stop('Přepočet se nezdařil. Uložené výsledky jsou dál dostupné.');
  let url;
  try{
   const source='('+runFordWorker.toString()+')()';
   url=URL.createObjectURL(new Blob([source],{type:'text/javascript'}));
   const job=new Worker(url);worker=job;
   by('fordProgress').hidden=false;by('fordProgress').value=0;
   by('computeInfo').textContent='Spouštím samostatný výpočet 480 × 256 buněk…';
   by('compute').textContent='Zastavit přepočet';
   by('computeTime').textContent='';
   const mode=grids===fixed?2:bedStudy()?1:0;
   const start=performance.now(),reference=grids[mode?1:2];
   let gap=0,misses=0;
   job.onmessage=({data})=>{
    if(worker!==job)return;
    const {t,depth,low,high,added}=data;
    if(data.failed){failed();return}
    const closed=key=>t>=reference.events[key][0]&&t<reference.events[key][2];
    if(!!low!==closed(20)||!!high!==closed(30))misses++;
    gap=Math.max(gap,Math.abs(100*depth-reference.depths[t]));
    by('fordProgress').value=t;
    by('computeTime').textContent=time(t)+' / 60 s';
    by('computeInfo').textContent='Nový výpočet · hloubka '+fmt(100*depth)+' cm, přítok celkem '+fmt(added,2)+' m³.';
    if(t===600){
     const result=misses?'Odlišný stav v '+misses+' krocích.':'Průjezdnost se shoduje v každém kroku.';
     const elapsed=fmt((performance.now()-start)/1000)+' s';
     stop(result+' Největší rozdíl hloubky '+(gap<.0001?'pod 0,001':fmt(gap*10,3))+' mm.',elapsed)
    }
   };
   job.onerror=e=>{e.preventDefault();if(worker===job)failed()};
   job.postMessage({module,rates,mode})
  }catch{failed()}finally{if(url)URL.revokeObjectURL(url)}
 }
 const resetDrives=setupDrives();
 function select(tab,next=original){
  const local=tab==='showBed'||tab==='showFord';
  const keepTime=local&&!panel.hidden;
  if(keepTime&&grids===next)return;
  grids=next;
  stop(hint);
  panel.hidden=!local;
  by('valleyStudy').hidden=tab!=='showValley';
  by('tripStudy').hidden=tab!=='showTrips';
  for(const name of ['showValley','showFord','showBed','showTrips'])by(name).setAttribute('aria-pressed',name===tab);
  by('fordIntro').hidden=by('fordCost').hidden=bedStudy();
  by('bedOptions').hidden=by('bedDelta').hidden=!bedStudy();
  by('adaptive').setAttribute('aria-pressed',grids===adaptive);
  by('fixedStep').setAttribute('aria-pressed',grids===fixed);
  by('fordHeader').textContent=bedStudy()?'Voda / dno':'Buňka';
  if(local)view(range,keepTime);
  by('comparison').scrollTop=0
 }
 function reset(){
  by('fordLimit').selectedIndex=by('profile').selectedIndex;
  range='fall';select('showValley');resetDrives()
 }
 for(const name of ranges)by(name).onclick=()=>view(name);
 slider.oninput=showTime;
 by('fordLimit').onchange=()=>view(range);
 by('compute').onclick=compute;
 by('showFord').onclick=()=>select('showFord');
 by('showBed').onclick=()=>select('showBed',bedStudy()?grids:adaptive);
 by('adaptive').onclick=()=>select('showBed',adaptive);
 by('fixedStep').onclick=()=>select('showBed',fixed);
 by('showTrips').onclick=()=>select('showTrips');
 by('showValley').onclick=()=>select('showValley');
 by('comparison').addEventListener('close',()=>stop(hint));
 window.addEventListener('resize',plot);
 return {reset}
}

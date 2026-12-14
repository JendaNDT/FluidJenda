// The worker receives only a private binary snapshot and the compiled module.
// It does not import any reference drives, browser storage or live scene data.
function forecastWorker(){
 self.onmessage=async({data:{module,snapshot}})=>{
  try{
   const stub=()=>8;
   const instance=await WebAssembly.instantiate(module,{wasi_snapshot_preview1:{fd_close:stub,fd_write:stub,fd_seek:stub}});
   const engine=instance.exports;
   engine._initialize();
   const ptr=engine.buffer(snapshot.length);
   if(!ptr)throw Error();
   new Uint8Array(engine.memory.buffer,ptr,snapshot.length).set(snapshot);
   const count=engine.forecastStart();
   if(count!==120)throw Error();
   for(let i=1;i<=count;i++){
    const address=engine.forecastStep();
    if(!address)throw Error();
    const values=new Float64Array(engine.memory.buffer,address,25);
    if(values[0]!==i)throw Error();
    if(i===count){
     const result=Array.from(values.subarray(1));
     if(!result.every(Number.isFinite))throw Error();
     self.postMessage({result})
    }else if(i%4===0)self.postMessage({tick:i})
   }
  }catch{self.postMessage({failed:true})}
 }
}

let forecastUI;
function setupForecast(module){
 const button=by('forecast'),panel=by('outlook'),progress=by('forecastProgress'),info=by('forecastInfo');
 const wheels=['levé přední','pravé přední','levé zadní','pravé zadní'];
 const hint='Při výpočtu se scéna pozastaví. Vůz vyjede teď a jede 4 m/s.';
 let worker=null,report=null;
 function assumptions(){
  if(m[9]>=0)return 'Průrva se vyvíjí podle dosavadního scénáře.';
  if(m[17])return 'Výpust se zavře v čase '+fmt(m[17])+' s.';
  if(m[8]!==m[16])return 'Výpust míří na '+fmt(100*m[16],0)+' %.';
  if(!m[8])return 'Výpust zůstane zavřená.';
  return 'Výpust zůstane otevřená na '+fmt(100*m[8],0)+' %.'
 }
 function stop(){
  if(worker)worker.terminate();
  worker=null;progress.hidden=true
 }
 function invalidate(){
  if(!worker&&!report)return;
  stop();report=null;panel.hidden=true;info.textContent=hint
 }
 function render(){
  const moving=m[22]===1;
  button.disabled=moving;
  const profile=by('profile').selectedIndex,offset=profile*12;
  const values=report?.result;
  const choice=values?gridChoice([values[offset],values[offset+6]]):-1;
  const comparison=report&&liveAgreement(report.start,profile,values);
  by('driveB').classList.toggle('primary',choice===0&&!comparison.split);
  by('driveC').classList.toggle('primary',choice===1&&!comparison.split);
  button.textContent=worker?'Zrušit výpočet':report?'Přepočítat průjezd':'Předpovědět průjezd · 12 s';
  if(moving){info.textContent='Nový odjezd lze spočítat po skončení jízdy.';return}
  if(!report){
   if(!worker)info.textContent=hint;
   return
  }
  const size=by('res').selectedOptions[0].textContent;
  by('forecastChoice').textContent=comparison.split?'Nejistá volba trasy':['Projet brodem B','Zvolit objížďku C','Počkat'][choice];
  by('forecastChoice').style.color=comparison.split?'var(--sand)':colors[choice];
  by('gridAgreement').dataset.state=comparison.state;
  by('gridAgreement').textContent=comparison.detail;
  by('gridSizeLabel').textContent='Předpověď na síti '+size;
  by('forecastTime').textContent='Odjezd v '+fmt(report.start)+' s';
  for(const [i,letter] of ['B','C'].entries()){
   const pos=offset+i*6;
   const [stopped,end,distance,depth,peak,wheel]=values.slice(pos,pos+6);
   const status=by('forecast'+letter);
   status.textContent=stopped?'Zastaví za '+fmt(end-report.start,2)+' s':'Projede za 12 s';
   status.style.color=stopped?'var(--alert)':'var(--mint)';
   const details=depth?'Maximum '+fmt(100*depth,2)+' cm · '+wheels[wheel]+' kolo v čase '+fmt(peak,2)+' s.':'Kola zůstanou suchá.';
   by('peak'+letter).textContent=(stopped?'Ujede '+fmt(distance)+' m. ':'')+details
  }
  info.textContent='Bez dalších zásahů. '+report.gate+' Výpočet trval '+fmt(report.duration,2)+' s.';
  panel.hidden=false
 }
 function fail(){
  invalidate();render();
  info.textContent='Předpověď není dostupná. Stav scény zůstal zachovaný.'
 }
 function launch(){
  if(worker){invalidate();render();return}
  if(m[22]===1)return;
  playing=false;elapsed=0;invalidate();update();
  const start=m[0],gate=assumptions(),begin=performance.now();
  let url;
  try{
   const length=sim.pack(),ptr=sim.buffer(length);
   if(!ptr)throw Error();
   const snapshot=new Uint8Array(sim.memory.buffer,ptr,length).slice();
   url=URL.createObjectURL(new Blob(['('+forecastWorker.toString()+')()'],{type:'text/javascript'}));
   const job=new Worker(url);worker=job;
   progress.hidden=false;progress.value=0;
   info.textContent='Počítám obě trasy na kopii scény…';
   render();
   job.onmessage=({data})=>{
    if(worker!==job)return;
    if(data.failed){fail();return}
    if(data.result){
     stop();
     report={start,gate,result:data.result,duration:(performance.now()-begin)/1000};
     render()
    }else progress.value=data.tick
   };
   job.onerror=e=>{e.preventDefault();if(worker===job)fail()};
   job.onmessageerror=()=>{if(worker===job)fail()};
   job.postMessage({module,snapshot},[snapshot.buffer])
  }catch{fail()}finally{if(url)URL.revokeObjectURL(url)}
 }
 button.onclick=launch;
 return {invalidate,render}
}

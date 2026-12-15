// Passive, full-length tracks. These measurements do not affect the live drive.
function setupBypass(){
 const {runs,wave,replay}=__BYPASS_DATA__;
 runs.bed[125]=runs.area[125];
 const grids=[250,125],names=['Levé přední','Pravé přední','Levé zadní','Pravé zadní'];
 const colours=['var(--mint)','var(--sand)'];
 const descriptions={
  bed:'Voda má v obou výpočtech síť 12,5 cm. Mění se jen dno pod hrází. Pod koly měříme stejnou plochu 25 × 25 cm.',
  cell:'Pod každým kolem čteme jednu buňku jako ve hře. Obě sítě měří po každém centimetru jízdy.',
  linear:'Hloubku v místě kola dopočítáme ze čtyř sousedních buněk podle vzdálenosti od jejich středů.',
  area:'Na obou sítích měříme stejný čtverec 25 × 25 cm. Na jemné síti zprůměrujeme čtyři buňky.'
 };
 const slider=by('bypassTick'),plot=by('bypassPlot');
 const buttons=by('bypassMethods').querySelectorAll('button');
 const time=t=>fmt(t/10)+' s';
 const depth=h=>(h<.2&&Math.round(h*100000)===20000?'< ':'')+fmt(h*100,3)+' cm';
 const signed=h=>(h>0?'+':'')+fmt(h*1000,2)+' mm';
 const maximum=r=>Math.max(...r.peak);
 let method='cell',matched=false,study='sampling',synced=true;
 const old=runs.area[250],parent=runs.bed[250],fineBed=runs.bed[125];
 const differs=(a,b)=>(a.hit<0)!==(b.hit<0);
 const disputes=old.filter((v,j)=>differs(v,fineBed[j])).length;
 const separate=old.filter((v,j)=>differs(v,parent[j])).length;
 const remaining=old.filter((v,j)=>differs(v,fineBed[j])&&differs(v,parent[j])).length;
 const extra=old.filter((v,j)=>!differs(v,fineBed[j])&&differs(v,parent[j])).length;

 function draw(target,values,index,start,step){
  const end=values[0].length-1;
  const low=Math.floor(Math.min(20,...values.flat())),high=Math.ceil(Math.max(20,...values.flat()));
  const x=i=>35+i*288/end,y=v=>113-98*(v-low)/(high-low);
  let svg='';
  for(const v of [low,20,high]){
   const colour=v===20?'var(--alert)':'var(--muted)';
   svg+='<text x="26" y="'+(y(v)+4)+'" text-anchor="end" fill="'+colour+'">'+v+'</text>'+
    '<path d="M35 '+y(v)+'H323" stroke="'+colour+'" stroke-opacity="'+(v===20 ? .95 : .2)+'" stroke-dasharray="4 4"/>'
  }
  for(let i=0;i<=end;i+=end/6)
   svg+='<text x="'+x(i)+'" y="133" text-anchor="middle" fill="var(--muted)">'+(start+i*step)+' s</text>';
  svg+='<path d="M'+x(index)+' 10V118" stroke="var(--text)" stroke-opacity=".65"/>';
  values.forEach((v,g)=>{
   const d=v.map((h,i)=>(i?'L':'M')+x(i).toFixed(1)+' '+y(h).toFixed(2)).join('');
   svg+='<path d="'+d+'" stroke="'+colours[g]+'" stroke-width="2.4" stroke-dasharray="'+(g&&study!=='sampling'?'6 3':'none')+'" fill="none" stroke-linejoin="round"/>';
   const px=x(index),py=y(v[index]);
   svg+=(g?'<rect x="'+(px-4)+'" y="'+(py-4)+'" width="8" height="8"':'<circle cx="'+px+'" cy="'+py+'" r="4.5"')+
    ' stroke="#0e1e24" stroke-width="1.5" fill="'+colours[g]+'"/>'
  });
  target.innerHTML='<g font-size="12">'+svg+'</g>'
 }

 const waveSlider=by('bpWaveTick'),wavePlot=by('bpWavePlot');
 function crossings(){
  by('bpCrossings').hidden=study!=='propagation';
  if(study!=='propagation')return;
  for(const g of grids){
   const column=g===125?2:synced?1:0;
   const rise=replay.findIndex(r=>r[column]>=20000);
   const fall=rise<0?-1:replay.findIndex((r,j)=>j>rise&&r[column]<20000);
   for(const [event,t] of [['Rise',rise],['Fall',fall]]){
    const button=by('bp'+event+g);
    button.textContent=t<0?'—':time(t);
    button.disabled=t<0;
    button.onclick=()=>atWave(t)
   }
  }
 }
 function atWave(t){
  waveSlider.value=t;
  const propagation=study==='propagation';
  const traces=propagation?replay.map(r=>[r[synced?1:0],r[2]]):wave;
  const j=Number(waveSlider.value),[a,b]=traces[j];
  by('bpWaveValues').querySelectorAll('.bpAxis').forEach(el=>el.textContent=propagation?'Síť':'Dno');
  by('bpWaveTime').textContent=time(j);
  waveSlider.setAttribute('aria-valuetext',time(j));
  by('bpWaveEarlier').disabled=j===0;
  by('bpWaveLater').disabled=j===720;
  by('bpWave250').textContent=depth(a/100000);
  by('bpWave125').textContent=depth(b/100000);
  by('bpWaveDelta').textContent='Změna hloubky při zjemnění '+(propagation?'vodní sítě':'dna')+' je '+signed((b-a)/100000)+'.';
  draw(wavePlot,[0,1].map(n=>traces.map(pair=>pair[n]/1000)),j,0,.1)
 }
 function clicked(e,svg,length){
  const box=svg.getBoundingClientRect();
  return Math.round(((e.clientX-box.left)*340/box.width-35)*length/288)
 }
 waveSlider.oninput=()=>atWave(waveSlider.value);
 by('bpWaveEarlier').onclick=()=>atWave(Number(waveSlider.value)-1);
 by('bpWaveLater').onclick=()=>atWave(Number(waveSlider.value)+1);
 wavePlot.onclick=e=>atWave(clicked(e,wavePlot,720));
 by('bpWave').ontoggle=()=>{if(by('bpWave').open)atWave(waveSlider.value)};

 function wheels(series,i){
  const fine=runs.cell[125][i],k=fine.peak.indexOf(maximum(fine));
  by('bpPeaks').setAttribute('aria-pressed',!matched);
  by('bpMatched').setAttribute('aria-pressed',matched);
  const moment=(540+i)/10+fine.step/400;
  by('bypassMoment').textContent=matched?
   'Čas '+fmt(moment,4)+' s od průrvy. Vůz ujel '+fmt(fine.step/100,2)+' m. Zde bylo maximum při čtení jedné buňky na síti s detailním dnem.':
   'Každé kolo má vlastní maximum. Může ho dosáhnout jindy než ostatní kola.';
  const body=by('bypassWheels').tBodies[0];
  body.replaceChildren();
  names.forEach((name,j)=>{
   const row=body.insertRow(),th=document.createElement('th');
   th.scope='row';th.textContent=name;row.append(th);
   if(matched&&j===k)row.className='focus';
   grids.forEach(g=>{
    const cell=row.insertCell(),h=series[g][i][matched?'matched':'peak'][j];
    cell.textContent=depth(h);
    if(h>=.2)cell.className='stop'
   })
  });
  const note=by('bypassBreakdown');
  note.hidden=!matched;
  if(matched&&study==='propagation'){
   const a=runs.replay.coarse[i].matched[k],b=runs.replay.matched[i].matched[k],c=runs.replay.fine[i].matched[k];
   note.textContent=names[k]+' kolo · Na síti 25 cm změnilo zkrácení kroku hloubku o '+signed(b-a)+
    '. Při stejných krocích se po zjemnění sítě změnila o '+signed(c-b)+'.'
  }else if(matched&&study==='terrain'){
   const a=old[i].matched[k],b=parent[i].matched[k],c=fineBed[i].matched[k];
   note.textContent=names[k]+' kolo · Při nezměněném dně 25 cm se po zjemnění vodní sítě změnila hloubka o '+
    signed(b-a)+'. Po zjemnění dna na stejné vodní síti se změnila o '+signed(c-b)+'. Dohromady '+signed(c-a)+'.'
  }else if(matched){
   const coarse=runs.cell[250][i].matched[k],mean=runs.area[125][i].matched[k],point=fine.matched[k];
   note.textContent=names[k]+' kolo · Při stejné ploše je rozdíl sítí '+signed(mean-coarse)+
    '. Při odečtu z jedné jemné buňky místo průměru se hodnota změní o '+signed(point-mean)+
    '. Celkový rozdíl při čtení z buněk je '+signed(point-coarse)+'.'
  }
 }

 function render(){
  const sampling=study==='sampling',terrain=study==='terrain',propagation=study==='propagation';
  const tick=Number(slider.value),i=tick-540,key=terrain?'bed':method;
  const series=propagation?{250:synced?runs.replay.matched:runs.replay.coarse,125:runs.replay.fine}:runs[key];
  by('bpSampling').setAttribute('aria-pressed',sampling);
  by('bpTerrain').setAttribute('aria-pressed',terrain);
  by('bpPropagation').setAttribute('aria-pressed',propagation);
  by('bpWaveModes').hidden=!propagation;
  by('bpSynced').setAttribute('aria-pressed',synced);
  by('bpNative').setAttribute('aria-pressed',!synced);
  by('bypassMethods').hidden=by('bpOriginal').hidden=!sampling;
  by('bpWave').hidden=by('bpReference').hidden=sampling;
  crossings();
  if(!sampling&&by('bpWave').open)atWave(waveSlider.value);
  by('bpHeading').textContent=terrain?'Dno':propagation?'Síť':'Buňka';
  by('bypassWheels').rows[0].cells[0].textContent=terrain?'Kolo / dno':'Kolo';
  by('bypassTime').textContent=time(tick);
  slider.setAttribute('aria-valuetext',time(tick));
  by('bypassEarlier').disabled=tick===540;
  by('bypassLater').disabled=tick===600;
  buttons.forEach(b=>b.setAttribute('aria-pressed',method===b.dataset.method));
  by('bypassMethod').textContent=propagation?
   'Stejný přítok i hybnost za hrází, stejné dno 25 cm. '+
   (synced?'Obě sítě počítají ve stejných časových krocích.':'Každá síť si volí délku kroku mezi změnami přítoku.'):
   descriptions[key];
  for(const g of grids){
   const r=series[g][i],pass=by('bpPass'+g),button=by('bpFirst'+g);
   by('bpMax'+g).textContent=depth(maximum(r));
   pass.textContent=r.hit<0?'Projede':'Zastaví';
   pass.className=r.hit<0?'pass':'stop';
   const first=series[g].findIndex(x=>x.hit<0);
   button.textContent=first<0?'Žádný':time(540+first);
   button.setAttribute('aria-label','První průjezd '+(terrain?'při rozlišení dna ':'na síti ')+fmt(g/10,g===250?0:1)+' cm, '+button.textContent);
   button.disabled=first<0;
   button.onclick=()=>jump(540+first)
  }
  const changes=series[250].filter((r,j)=>(r.hit<0)!==(series[125][j].hit<0)).length;
  const difference=maximum(series[125][i])-maximum(series[250][i]);
  if(terrain){
   const verdict=old[i].hit<0?'projede':'zastaví';
   by('bpReference').textContent='Původní síť 25 cm s dnem 25 cm · '+depth(maximum(old[i]))+', vůz '+verdict+
    '. Z původních '+disputes+' neshod zbývá při převzetí dna '+remaining+'. Počet nových neshod je '+extra+'.';
   by('bypassDelta').textContent='Změna maxima po zjemnění dna je '+signed(difference)+
    '. Rozdílný výsledek jízdy u '+changes+' z 61 odjezdů.'
  }else{
   by('bypassDelta').textContent='Změna maxima při přechodu z 25 na 12,5 cm je '+signed(difference)+
    '. Sítě se liší v průjezdnosti u '+changes+' z 61 odjezdů.';
   if(propagation)by('bpReference').textContent='Když každá síť počítala i průrvu, lišilo se '+separate+
    ' z 61 jízd. Teď obě přehrávají záznam průrvy ze sítě 25 cm. Pod koly měříme plochu 25 × 25 cm.';
  }
  const recorded=referenceDepths.breach[20][tick];
  by('bpOriginal').textContent='Při běžné jízdě měříme po krocích simulace jen do zastavení nebo cíle. '+
   'Pro tento odjezd jsme na síti 25 cm zaznamenali '+depth(recorded[1]/100000)+
   ' a na 12,5 cm '+depth(recorded[3]/100000)+'.';
  draw(plot,grids.map(g=>series[g].map(r=>100*maximum(r))),i,54,.1);
  wheels(series,i)
 }
 function jump(t){slider.value=t;render()}
 slider.oninput=render;
 by('bypassEarlier').onclick=()=>{slider.stepDown();render()};
 by('bypassLater').onclick=()=>{slider.stepUp();render()};
 by('bpTerrain').onclick=()=>{study='terrain';render()};
 by('bpSampling').onclick=()=>{study='sampling';by('bpWave').open=false;render()};
 by('bpPropagation').onclick=()=>{study='propagation';render()};
 by('bpNative').onclick=()=>{synced=false;render()};
 by('bpSynced').onclick=()=>{synced=true;render()};
 by('bpPeaks').onclick=()=>{matched=false;render()};
 by('bpMatched').onclick=()=>{matched=true;render()};
 buttons.forEach(b=>b.onclick=()=>{method=b.dataset.method;render()});
 plot.onclick=e=>jump(540+clicked(e,plot,60));
 return {show(tick){
  method='cell';matched=false;study='sampling';synced=true;
  by('bpWave').open=false;waveSlider.value=200;
  jump(tick>=540&&tick<=600?tick:576)
 }}
}

// Compare two fine replays against the same 25 cm solution. The clock
// control (index 2) is used only to isolate the effect of time stepping.
function setupShift(){
 const position=__SHIFT_DATA__,boundary=__GHOST_DATA__;
 let frames,trips,first,changes,views,ghost,view;
 const picker=by('cutTime'),plot=by('cutPlot'),slider=by('cutSlider'),tick=by('cutTick');
 const buttons=Array.from(by('cutRanges').children);
 const places={0:'Hráz',4:'Nový vstup',29:'Brod',54:'Zatáčka',65:'Pravá stopa'};
 const time=t=>fmt(t/10)+' s';
 const signed=(v,d=2)=>Math.abs(v)<.5*10**(-d)?fmt(0,d):(v>0?'+':'')+fmt(v,d);
 const choices=[0,1,3];
 const count=(a,b)=>trips[a].filter((h,j)=>(h<.2)!==(trips[b][j]<.2)).length;

 function linePlot(rows,selected){
  const [lo,hi]=views[view];
  const series=[1,3].map(k=>rows.slice(lo,hi+1).map(pair=>pair[k]?(pair[k][0]-pair[0][0])*1000:null));
  const values=series.flat().filter(v=>v!==null);
  const low=Math.min(0,...values),high=Math.max(0,...values),span=high-low||1;
  const x=i=>43+282*(i-lo)/(hi-lo),y=h=>107-(h-low)*89/span;
  let svg='';
  for(const v of new Set([low,0,high])){
   if(v&&Math.abs(y(v)-y(0))<13)continue;
   svg+='<text x="38" y="'+(y(v)+4)+'" text-anchor="end" fill="var(--muted)">'+fmt(v,span<10?1:0)+'</text>'+
    '<path d="M43 '+y(v)+'H325" stroke="var(--muted)" stroke-opacity="'+(v ? .24 : .75)+'"/>'
  }
  for(const i of view===3?[lo,20,40,60,80]:[lo,lo+2,lo+4,lo+6,lo+8,hi])
   svg+='<text x="'+x(i)+'" y="130" text-anchor="middle" fill="var(--muted)">'+i+' m</text>';
  svg+='<path d="M'+x(selected)+' 12V114" stroke="var(--text)" stroke-opacity=".7"/>';
  series.forEach((v,k)=>{
   const colour=k?'var(--sand)':'var(--mint)';
   let d='';
   v.forEach((h,j)=>{if(h!==null)d+=(d?'L':'M')+x(lo+j).toFixed(2)+' '+y(h).toFixed(2)});
   svg+='<path d="'+d+'" stroke="'+colour+'" stroke-width="2.35" stroke-dasharray="'+(k?'6 3':'none')+'" fill="none" stroke-linejoin="round"/>';
   const h=v[selected-lo];
   if(h!==null)svg+='<circle cx="'+x(selected)+'" cy="'+y(h)+'" r="4" fill="'+colour+'" stroke="#0e1e24" stroke-width="1.5"/>'
  });
  plot.innerHTML='<g font-size="11.5">'+svg+'</g>'
 }

 function addRow(body,name,content){
  const row=body.insertRow(),th=document.createElement('th');
  th.scope='row';th.textContent=name;row.append(th);
  choices.forEach(i=>content(row.insertCell(),i));
  return row
 }
 function inlet(body){
  const labels=ghost?['Kontrola','Pevný tok',null,'Z buněk']:['0 m','0 m',null,'4 m'];
  addRow(body,'Vstup',(cell,k)=>cell.textContent=labels[k])
 }
 function balance(){
  const {budget,means}=boundary,body=by('cutBudget').querySelector('tbody');
  const windowBody=by('cutWindow').querySelector('tbody');
  windowBody.replaceChildren();
  ['Vstup · 4 m','Za vstupem · 5 m','Zatáčka · 54 m','Most · 65 m'].forEach((label,i)=>{
   const row=windowBody.insertRow(),th=document.createElement('th');
   th.scope='row';th.textContent=label;row.append(th);
   means[i].forEach(value=>row.insertCell().textContent=fmt(value*1000,2))
  });
  body.replaceChildren();
  const labels=['Dovnitř · m³','Zpět · m³','Čistý přítok · m³','Zásoba · m³','Odtok · m³','Hybnost x · m⁴/s','Hybnost y · m⁴/s'];
  labels.forEach((label,i)=>{
   const row=body.insertRow(),th=document.createElement('th');
   th.scope='row';th.textContent=label;row.append(th);
   if(i===2)row.className='emphasis';
   budget.forEach(values=>row.insertCell().textContent=fmt(values[i],3))
  });
  const a=budget[0][2],diff=budget[1][2]-a;
  by('cutBudgetNote').textContent='Změna čistého přítoku při použití pomocných buněk je '+
   signed(diff,3)+' m³ ('+signed(100*diff/a)+' %).'
 }
 function render(){
  const [lo,hi]=views[view],i=Number(slider.value),rows=frames[picker.value],pair=rows[i];
  buttons.forEach((b,j)=>b.setAttribute('aria-pressed',j===view));
  by('cutPrev').disabled=i===lo;by('cutNext').disabled=i===hi;
  by('cutPlace').textContent=ghost&&i===4?'Vstup':places[i]||'x = '+(36+i)+' m';
  by('cutDistance').textContent=i+' m od hráze';
  slider.setAttribute('aria-valuetext',by('cutDistance').textContent);
  linePlot(rows,i);
  const body=by('cutData').tBodies[0];
  body.replaceChildren();inlet(body);
  const field=(label,value)=>addRow(body,label,(cell,k)=>cell.textContent=pair[k]?value(k):'—');
  field('Hloubka · cm',k=>fmt(pair[k][0]*100,2));
  field('Rozdíl · mm',k=>k?signed((pair[k][0]-pair[0][0])*1000):'—').className='emphasis';
  field('Zásoba · m³',k=>fmt(pair[k][1],3));
  const delta=pair[3]?(pair[3][0]-pair[1][0])*1000:0;
  let local='Toto místo leží před novým vstupem.';
  if(ghost){
   const diff=Math.abs(pair[3][0]-pair[0][0])-Math.abs(pair[1][0]-pair[0][0]);
   local='Rozdíl vůči síti 25 cm se '+(Math.abs(diff)<.000005?'nezměnil.':
    (diff<0?'zmenšil':'zvětšil')+' o '+fmt(Math.abs(diff)*1000,2)+' mm.')
  }else if(pair[3])local='Posun změnil hloubku na jemné síti o '+signed(delta)+' mm.';
  by('cutResult').textContent=local+(changes.length?
   ' U objížďky se výsledek změnil u '+changes.length+' z 61 odjezdů.':
   ' Všech 61 odjezdů na jemné síti dopadlo stejně.')
 }
 function select(j){
  view=j;
  const [lo,hi,focus]=views[j];
  slider.min=lo;slider.max=hi;slider.value=focus;render()
 }
 function sample(stride){
  const study=ghost?boundary:position;
  trips=stride===1?study.trips:study.sampled[stride];
  first=trips.map(series=>series.findIndex(h=>h<.2));
  changes=trips[1].map((h,i)=>(h<.2)!==(trips[3][i]<.2)?i:-1).filter(i=>i>=0);
  for(const button of by('cutStrides').children)
   button.setAttribute('aria-pressed',Number(button.dataset.stride)===stride)
 }
 for(const button of by('cutStrides').children){
  button.onclick=()=>{sample(Number(button.dataset.stride));drive();render()}
 }
 by('cutEdge').onclick=()=>{tick.value=584;drive()};
 function drive(){
  const i=Number(tick.value)-540,body=by('cutDrive').tBodies[0];
  by('cutDeparture').textContent=time(i+540);
  tick.setAttribute('aria-valuetext',time(i+540));
  by('cutEarlier').disabled=i===0;by('cutLater').disabled=i===60;
  body.replaceChildren();inlet(body);
  addRow(body,'Max. · cm',(cell,k)=>cell.textContent=fmt(trips[k][i]*100,ghost&&i===44?4:3));
  addRow(body,'Výsledek',(cell,k)=>{
   const pass=trips[k][i]<.2;
   cell.textContent=pass?'Projede':'Zastaví';cell.className=pass?'pass':'stop'
  });
  addRow(body,'První průjezd',(cell,k)=>{
   const b=document.createElement('button');
   b.textContent=first[k]<0?'Žádná':time(first[k]+540);b.disabled=first[k]<0;
   b.onclick=()=>{tick.value=first[k]+540;drive()};cell.append(b)
  });
  const different=count(1,2);
  const methods=ghost?['s pevným tokem','s pomocnými buňkami']:['před posunem','po posunu'];
  by('cutClock').textContent='Počet neshod se sítí 25 cm je '+methods[0]+' '+count(0,1)+', '+methods[1]+' '+count(0,3)+
   '. '+(different?'Počet změn při úpravě časového kroku je '+different+'.':
    'Samotná změna časového kroku simulace neovlivnila výsledek žádné jízdy.');
  if(ghost&&i===44)by('cutClock').textContent+=' Při odečtu po 10 ms vůz mine maximum pod pravým předním kolem. Limit se posuzuje z nezaokrouhlené hodnoty.'
 }
 plot.onclick=e=>{
  const bounds=plot.getBoundingClientRect(),[lo,hi]=views[view];
  slider.value=Math.round(lo+((e.clientX-bounds.left)*340/bounds.width-43)*(hi-lo)/282);
  render()
 };
 picker.onchange=slider.oninput=render;tick.oninput=drive;
 buttons.forEach((b,j)=>b.onclick=()=>select(j));
 by('cutPrev').onclick=()=>{slider.stepDown();render()};
 by('cutNext').onclick=()=>{slider.stepUp();render()};
 by('cutEarlier').onclick=()=>{tick.stepDown();drive()};
 by('cutLater').onclick=()=>{tick.stepUp();drive()};
 return {show(usingGhost){
  ghost=usingGhost;
  frames=(ghost?boundary:position).frames;
  by('cutSampling').hidden=!ghost;
  sample(1);
  const start=ghost?4:0;
  views=[[start,start+10,4],[49,59,54],[60,70,65],[start,91,4]];
  by('cutHeading').textContent=ghost?'Přítok 4 m za hrází':'Vstup o 4 m dál';
  const legend=by('cutLegend').children;
  legend[0].textContent=ghost?'Pevný tok':'Od hráze';
  legend[1].textContent=ghost?'Pomocné buňky':'Od 4. metru';
  by('cutGhostHow').hidden=by('cutWindow').hidden=by('cutBudget').hidden=!ghost;
  by('cutShiftHow').hidden=ghost;
  if(ghost)balance();
  picker.replaceChildren();
  Object.keys(frames).forEach(t=>picker.add(new Option(time(t),t)));
  picker.value='611';tick.value=changes.length?540+changes[0]:540+Math.max(0,first[1]-1);
  by('cutWindow').open=by('cutBudget').open=by('cutHow').open=by('cutJourneys').open=false;
  select(0);drive()
 }}
}

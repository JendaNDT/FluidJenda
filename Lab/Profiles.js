// Passive matched-clock measurements. Indices are metres east of the dam.
function setupProfiles(){
 const {times,profiles}=__PROFILE_DATA__;
 const picker=by('reachTime'),slider=by('reachDistance'),plot=by('reachPlot');
 const buttons=Array.from(by('reachModes').children);
 const metrics=[
  ['Hloubka','cm',100,2,'Hloubka od dna 3,5 m od osy koryta na straně pravé stopy.'],
  ['Přítok','m³/s',1,3,'Průměrný průtok přes celou šířku na začátku úseku.'],
  ['Zásoba','m³',1,3,'Objem vody v metrovém úseku za vybraným řezem.'],
  ['Pokles','mm/s',1000,2,'Pokles za jednu sekundu na první měrce. Záporná hodnota znamená růst hladiny.'],
  ['Osa','cm',100,2],['Druhá strana','cm',100,2],['Plocha','m²',1,3],['Odtok','m³/s',1,3]
 ];
 const end=profiles.length-1,landmarks=[[0,'Hráz'],[29,'Brod'],[65,'Objížďka']];
 const shortcuts=[by('reachDam'),by('reachFord'),by('reachBypass')];
 const left=43,right=329;
 let zoom=true;
 const start=()=>zoom?48:0,finish=()=>zoom?69:end;
 const x=i=>left+(right-left)*(i-start())/(finish()-start());
 const signed=(v,d)=>Math.abs(v)<.5*10**(-d)?fmt(0,d):(v>0?'+':'')+fmt(v,d);
 const instant=t=>t===null?'—':fmt(t)+' s';
 let metric=0;
 times.forEach(t=>picker.add(new Option(instant(t/10),t)));

 function graph(values,index){
  const max=Math.max(...values.map(Math.abs))||1;
  const min=Math.min(0,...values),high=Math.max(0,...values);
  const y=v=>Math.min(109,Math.max(21,109-(v-min)*88/(high-min||1)));
  const path=values.map((v,i)=>(i?'L':'M')+x(i+start()).toFixed(2)+' '+y(v).toFixed(2)).join('');
  const cut=y(0);
  let svg='<defs><linearGradient id="reachSign" x1="0" x2="0" y1="21" y2="109" gradientUnits="userSpaceOnUse">'+
    '<stop offset="'+(cut-21)/88+'" stop-color="var(--mint)"/><stop offset="'+(cut-21)/88+'" stop-color="var(--sand)"/></linearGradient></defs>';
  for(const [i,name] of landmarks){
   if(i<start()||i>finish())continue;
   svg+='<text x="'+x(i)+'" y="12" text-anchor="'+(i?'middle':'start')+'" fill="var(--muted)">'+name+'</text>'+
    '<path d="M'+x(i)+' 17V115" stroke="var(--muted)" stroke-opacity=".35" stroke-dasharray="3 4"/>'
  }
  for(const v of [min,0,high].filter((v,i,a)=>a.indexOf(v)===i)){
   if(v&&Math.abs(y(v)-cut)<12)continue;
   svg+='<text x="38" y="'+(y(v)+4)+'" text-anchor="end" fill="var(--muted)">'+fmt(v,max<1?2:max<10?1:0)+'</text>'+
    '<path d="M43 '+y(v)+'H329" stroke="var(--muted)" stroke-opacity="'+(v ? .2 : .8)+'"/>'
  }
  for(const i of zoom?[48,53,58,63,68]:[0,20,40,60,80])
   svg+='<text x="'+x(i)+'" y="134" text-anchor="middle" fill="var(--muted)">'+i+' m</text>';
  svg+='<path d="'+path+' L329 '+cut+'H43Z" fill="url(#reachSign)" opacity=".18"/>'+
   '<path d="'+path+'" stroke="url(#reachSign)" stroke-width="2.1" fill="none" stroke-linejoin="round"/>'+
   '<path d="M'+x(index)+' 17V117" stroke="var(--text)" stroke-opacity=".85"/>'+
   '<circle cx="'+x(index)+'" cy="'+y(values[index-start()])+'" r="4.3" stroke="#0e1e24" stroke-width="1.5" fill="var(--text)"/>';
  plot.innerHTML='<g font-size="11.5">'+svg+'</g>';
  plot.setAttribute('aria-label',metrics[metric][0]+' · rozdíl mezi sítěmi podle vzdálenosti od hráze v metrech')
 }

 function render(){
  const i=Number(slider.value),t=times.indexOf(Number(picker.value));
  const pair=profiles[i],a=pair[0].data[t],b=pair[1].data[t];
  const landmark=landmarks.find(([j])=>i===j);
  const title=landmark?landmark[1]+' · '+i+' m':i+' m od hráze';
  by('reachTitle').textContent=title;
  by('reachX').textContent='x = '+(36+i)+' m';
  slider.setAttribute('aria-valuetext',title);
  by('reachEarlier').disabled=i===start();
  by('reachLater').disabled=i===finish();
  shortcuts.forEach((button,j)=>button.setAttribute('aria-pressed',i===landmarks[j][0]));
  buttons.forEach((button,j)=>button.setAttribute('aria-pressed',metric===j));
  by('reachZoom').textContent=zoom?'Celý tok':'Okolí mostu';
  by('reachLegend').textContent=metrics[metric][4]+' Kladný rozdíl znamená vyšší hodnotu na síti 12,5 cm.';
  const factor=[1000,1,1,1000][metric],unit=['mm','m³/s','m³','mm/s'][metric];
  const values=profiles.slice(start(),finish()+1).map(([p,q])=>(q.data[t][metric]-p.data[t][metric])*factor);
  const delta=values[i-start()];
  const biggest=values.reduce((best,v,j)=>Math.abs(v)>Math.abs(values[best])?j:best,0);
  by('reachMax').onclick=()=>jump(biggest+start());
  const output=by('reachValue');
  output.textContent=signed(delta,metric===1||metric===2?3:2)+' '+unit;
  output.style.color=delta>0?'var(--mint)':delta<0?'var(--sand)':'var(--text)';
  graph(values,i);

  const body=by('reachTable').tBodies[0];
  body.replaceChildren();
  for(const k of [0,4,5,3,1,7,2,6]){
   const [label,u,scale,places]=metrics[k];
   const row=body.insertRow(),th=document.createElement('th');
   th.scope='row';th.textContent=label+' · '+u;row.append(th);
   if(k===metric)row.className='chosen';
   for(const series of [a,b])row.insertCell().textContent=fmt(series[k]*scale,places);
   const diff=(b[k]-a[k])*scale,cell=row.insertCell();
   cell.textContent=signed(diff,places);
   if(Math.abs(diff)>=.5*10**(-places))cell.className=diff>0?'positive':'negative'
  }
  const crossings=j=>pair.map(p=>instant(p.crossings[j])).join(' a ');
  const note=by('reachNote');
  if(i===65){
   note.textContent='V pravé stopě klesne voda pod 20 cm nad mostovkou v časech '+crossings(0)+
    ' (25 a 12,5 cm). Ve zvoleném čase je nad mostovkou '+
    [a,b].map(r=>fmt(Math.max(0,r[0]-.65)*100,2)+' cm').join(' a ')+'.'
  }else if(i===0){
   note.textContent='Tady přehráváme shodný přítok z hráze. Rozdíl v prvním metru může ovlivnit způsob zadání přítoku na hranici výřezu.'
  }else{
   note.textContent='Měrná plocha začíná '+i+' m od hráze. Zásoba zahrnuje celý úsek od '+i+' do '+(i+1)+' m přes celou šířku údolí.'
  }
  by('reachTiming').textContent='Plocha je zaplněná část průřezu. Pod 70 % maxima hrubší sítě klesla naposledy v časech '+
   crossings(1)+' (25 a 12,5 cm). Pomlčka značí, že do 72 s nemáme úplný přechod.'
 }
 function jump(i){
  slider.min=start();slider.max=finish();slider.value=i;
  render()
 }
 plot.onclick=e=>{
  const box=plot.getBoundingClientRect();
  const fraction=((e.clientX-box.left)*340/box.width-left)/(right-left);
  jump(Math.min(finish(),Math.max(start(),Math.round(start()+fraction*(finish()-start())))))
 };
 by('reachZoom').onclick=()=>{
  zoom=!zoom;
  const i=Number(slider.value);
  jump(i<start()||i>finish()?65:i)
 };
 by('reachEarlier').onclick=()=>jump(Number(slider.value)-1);
 by('reachLater').onclick=()=>jump(Number(slider.value)+1);
 slider.oninput=()=>jump(slider.value);
 picker.onchange=render;
 shortcuts.forEach((button,j)=>button.onclick=()=>{
  zoom=j===2;jump(landmarks[j][0])
 });
 buttons.forEach((button,j)=>button.onclick=()=>{metric=j;render()});
 return {show(){
  metric=0;zoom=true;picker.value='611';by('reachDetails').open=false;jump(65)
 }}
}

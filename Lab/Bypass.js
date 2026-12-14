// Passive, full-length tracks. These measurements do not affect the live drive.
function setupBypass(){
 const runs=__BYPASS_DATA__;
 const grids=[250,125],names=['Levé přední','Pravé přední','Levé zadní','Pravé zadní'];
 const colours=['var(--mint)','var(--sand)'];
 const descriptions={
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
 let method='cell',matched=false;

 function draw(series,index){
  const values=grids.map(g=>series[g].map(r=>100*maximum(r)));
  const low=Math.floor(Math.min(20,...values.flat())),high=Math.ceil(Math.max(20,...values.flat()));
  const x=i=>35+i*4.8,y=v=>113-98*(v-low)/(high-low);
  let svg='';
  for(const v of [low,20,high]){
   const colour=v===20?'var(--alert)':'var(--muted)';
   svg+='<text x="26" y="'+(y(v)+4)+'" text-anchor="end" fill="'+colour+'">'+v+'</text>'+
    '<path d="M35 '+y(v)+'H323" stroke="'+colour+'" stroke-opacity="'+(v===20 ? .95 : .2)+'" stroke-dasharray="4 4"/>'
  }
  for(let i=0;i<=60;i+=10)
   svg+='<text x="'+x(i)+'" y="133" text-anchor="middle" fill="var(--muted)">'+(54+i/10)+' s</text>';
  svg+='<path d="M'+x(index)+' 10V118" stroke="var(--text)" stroke-opacity=".65"/>';
  values.forEach((v,g)=>{
   const d=v.map((h,i)=>(i?'L':'M')+x(i).toFixed(1)+' '+y(h).toFixed(2)).join('');
   svg+='<path d="'+d+'" stroke="'+colours[g]+'" stroke-width="2.4" fill="none" stroke-linejoin="round"/>';
   const px=x(index),py=y(v[index]);
   svg+=(g?'<rect x="'+(px-4)+'" y="'+(py-4)+'" width="8" height="8"':'<circle cx="'+px+'" cy="'+py+'" r="4.5"')+
    ' stroke="#0e1e24" stroke-width="1.5" fill="'+colours[g]+'"/>'
  });
  plot.innerHTML='<g font-size="12">'+svg+'</g>'
 }

 function wheels(series,i){
  const fine=runs.cell[125][i],k=fine.peak.indexOf(maximum(fine));
  by('bpPeaks').setAttribute('aria-pressed',!matched);
  by('bpMatched').setAttribute('aria-pressed',matched);
  const moment=(540+i)/10+fine.step/400;
  by('bypassMoment').textContent=matched?
   'Čas '+fmt(moment,4)+' s od průrvy. Vůz ujel '+fmt(fine.step/100,2)+' m. Tady naměřila síť 12,5 cm při čtení jedné buňky největší hloubku.':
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
  if(matched){
   const coarse=runs.cell[250][i].matched[k],mean=runs.area[125][i].matched[k],point=fine.matched[k];
   note.textContent=names[k]+' kolo · Při stejné ploše je rozdíl sítí '+signed(mean-coarse)+
    '. Při odečtu z jedné jemné buňky místo průměru se hodnota změní o '+signed(point-mean)+
    '. Celkový rozdíl při čtení z buněk je '+signed(point-coarse)+'.'
  }
 }

 function render(){
  const tick=Number(slider.value),i=tick-540,series=runs[method];
  by('bypassTime').textContent=time(tick);
  slider.setAttribute('aria-valuetext',time(tick));
  by('bypassEarlier').disabled=tick===540;
  by('bypassLater').disabled=tick===600;
  buttons.forEach(b=>b.setAttribute('aria-pressed',method===b.dataset.method));
  by('bypassMethod').textContent=descriptions[method];
  for(const g of grids){
   const r=series[g][i],pass=by('bpPass'+g),button=by('bpFirst'+g);
   by('bpMax'+g).textContent=depth(maximum(r));
   pass.textContent=r.hit<0?'Projede':'Zastaví';
   pass.className=r.hit<0?'pass':'stop';
   const first=series[g].findIndex(x=>x.hit<0);
   button.textContent=first<0?'Žádný':time(540+first);
   button.setAttribute('aria-label','První průjezd na síti '+fmt(g/10,g===250?0:1)+' cm, '+button.textContent);
   button.disabled=first<0;
   button.onclick=()=>jump(540+first)
  }
  const changes=series[250].filter((r,j)=>(r.hit<0)!==(series[125][j].hit<0)).length;
  const difference=maximum(series[125][i])-maximum(series[250][i]);
  by('bypassDelta').textContent='Změna maxima při přechodu z 25 na 12,5 cm je '+signed(difference)+
   '. Sítě se liší v průjezdnosti u '+changes+' z 61 odjezdů.';
  const recorded=referenceDepths.breach[20][tick];
  by('bpOriginal').textContent='Při běžné jízdě měříme po krocích simulace jen do zastavení nebo cíle. '+
   'Pro tento odjezd jsme na síti 25 cm zaznamenali '+depth(recorded[1]/100000)+
   ' a na 12,5 cm '+depth(recorded[3]/100000)+'.';
  draw(series,i);
  wheels(series,i)
 }
 function jump(t){slider.value=t;render()}
 slider.oninput=render;
 by('bypassEarlier').onclick=()=>{slider.stepDown();render()};
 by('bypassLater').onclick=()=>{slider.stepUp();render()};
 by('bpPeaks').onclick=()=>{matched=false;render()};
 by('bpMatched').onclick=()=>{matched=true;render()};
 buttons.forEach(b=>b.onclick=()=>{method=b.dataset.method;render()});
 plot.onclick=e=>{
  const box=plot.getBoundingClientRect();
  jump(540+Math.round(((e.clientX-box.left)*340/box.width-35)/4.8))
 };
 return {show(tick){
  method='cell';matched=false;
  jump(tick>=540&&tick<=600?tick:576)
 }}
}

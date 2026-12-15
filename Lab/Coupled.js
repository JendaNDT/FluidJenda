// The ledger and vehicle have independent clocks. Keep the 25 cm run
// paired with its own experiment when switching the upstream boundary.
function setupCoupled(){
 const {depths,volumes,peaks,placement}=__COUPLED_DATA__;
 const picker=by('joinCase'),tick=by('joinTick'),start=by('joinStart'),sample=by('joinSample');
 const buttons=group=>Array.from(by(group).children);
 const places=['Vstup · 4 m','Za ním · 5 m','Zatáčka · 54 m','Most · 65 m'];
 const labels={control:'25 cm',mixed:'Spojení','cut-control':'25 cm',ghost:'Záznam',replay:'Spojení'};
 const time=t=>fmt(t/10)+' s',amount=x=>fmt(x,3)+' m³';
 const active=(b,on)=>b.setAttribute('aria-pressed',String(on));
 const local=()=>picker.value==='local';
 const modes=()=>local()?['mixed','local']:picker.value==='mixed'?['control','mixed']:['cut-control','ghost','replay'];
 const heads=()=>local()?['4 m','48 m']:modes().map(k=>labels[k]);
 const period=by('placePeriod');
 period.add(new Option('Celých 72 s','0'));
 for(let end=12;end<=72;end+=12)period.add(new Option((end-12)+'–'+end+' s',String(end)));

 function table(id,head,rows){
  const grid=by(id).querySelector('table');
  grid.replaceChildren();
  function add(section,values,isHead=false){
   const line=section.insertRow();
   values.forEach((v,i)=>{
    const cell=document.createElement(isHead||!i?'th':'td');
    if(!i||isHead)cell.scope=isHead?'col':'row';
    cell.textContent=v;
    if(v==='Projede'||v==='Zastaví')cell.className=v==='Projede'?'pass':'stop';
    line.append(cell)
   });
   return line
  }
  if(head)add(grid.createTHead(),head,true);
  const body=grid.createTBody();
  rows.forEach(row=>add(body,row))
 }

 function performanceView(){
  const keys=modes(),end=Number(period.value);
  const stats=keys.map(k=>placement.stats[k]);
  const times=stats.map(d=>d.seconds.slice(end?end-12:0,end||72).reduce((a,b)=>a+b,0));
  const [base,next]=times,ratio=(base-next)/base;
  by('placeBase').textContent=fmt(base,2)+' s';
  by('placeLocal').textContent=fmt(next,2)+' s';
  by('placeBars').querySelectorAll('i').forEach((bar,i)=>bar.style.width=100*times[i]/Math.max(...times)+'%');
  by('placeSaving').textContent='O '+fmt(100*Math.abs(ratio))+' % '+(ratio>=0?'kratší':'delší')+' výpočet';
  by('placeSummary').textContent='Při zjemnění od 48 m ubylo '+fmt(100*(1-stats[1].cells/stats[0].cells))+
   ' % buněk. Časy pocházejí z jednoho jádra procesoru.';
  table('placePerf',['Celých 72 s',...heads()],[
   ['Buňky',...stats.map(d=>fmt(d.cells,0))],['Kroky',...stats.map(d=>fmt(d.steps,0))]
  ]);
  const different=peaks.local.filter((row,i)=>(row[0]<.2)!==(peaks.mixed[i][0]<.2)).length;
  by('placeRides').textContent='Změnil se výsledek '+different+' z 61 jízd při měření po 1 cm.'
 }

 function compareSection(t){
  const pair=modes().map(k=>placement.series[k][t]);
  const row=(label,i)=>[label,...pair.map(data=>amount(data[i]))];
  table('joinVolume',['Oblast',...heads()],[
   row('Do 48 m',0),row('Od 48 m',2),row('Odteklo',3),
   ['Na začátku',...modes().map(k=>amount(placement.series[k][0][0]))]
  ]);
  by('joinVolume').querySelector('tbody tr:last-child').className='emphasis';
  by('joinNote').textContent='Čistý přenos 48 m za hrází je '+amount(pair[0][1])+' a '+amount(pair[1][1])+
   '. Horní část zahrnuje i nádrž.';
  table('joinGauges',['Hloubka · cm',...heads()],
   ['Řez · 48 m','Za ním · 49 m',...places.slice(2)].map((label,i)=>[label,...pair.map(d=>fmt(100*d[i+4],2))]));
  const gap=i=>{
   const delta=1000*(pair[1][i]-pair[0][i]);
   return (Math.abs(delta)<.005?'0,00':(delta>0?'+':'−')+fmt(Math.abs(delta),2))+' mm'
  };
  by('joinDelta').textContent='Změna po posunu hranice v zatáčce '+gap(6)+', u mostu '+gap(7)+'.'
 }

 function render(){
  const t=Number(tick.value),mode=picker.value,full=mode==='mixed',keys=modes();
  by('placeTick').textContent=time(t);
  by('joinTime').textContent=time(t);
  tick.setAttribute('aria-valuetext',time(t));
  by('joinPrev').disabled=t===0;by('joinNext').disabled=t===720;
  buttons('joinTimes').forEach(b=>active(b,Number(b.dataset.t)===t));
  if(local()){compareSection(t);return}
  const [up,net,back,down,lost,dam]=volumes[mode][t];
  const supply=full?volumes.mixed[0][0]:dam;
  by('joinFwd').textContent=amount(net+back);
  by('joinBack').textContent=amount(back);
  by('joinNet').textContent=amount(net);
  table('joinVolume',null,[
   [full?'Nádrž a horní úsek':'Horní úsek · 4 m',amount(up)],
   ['Dolní úsek',amount(down)],['Odteklo z mapy',amount(lost)],
   [full?'Počáteční objem':'Přes hráz od začátku',amount(supply)]
  ]);
  by('joinVolume').querySelector('tr:last-child').className='emphasis';
  by('joinNote').textContent=(full?'Přes hráz uvnitř této oblasti prošlo '+amount(dam)+'. ':
   'Horní úsek napájí záznam průtoku přes hráz. ')+
   'Součet obou zásob a odtoku odpovídá poslednímu řádku před zaokrouhlením.';
  table('joinGauges',['Místo · cm',...heads()],
   places.map((label,j)=>[label,...keys.map(k=>fmt(depths[k][t][j]*100,2))]));
  const delta=(depths[mode][t][3]-depths[keys[0]][t][3])*1000;
  by('joinDelta').textContent='U mostu se hloubka po propojení sítí oproti výpočtu na 25 cm '+
   (Math.abs(delta)<.005?'nezměnila.':(delta>0?'zvětšila':'zmenšila')+' o '+fmt(Math.abs(delta),2)+' mm.')
 }

 function drive(){
  const i=Number(start.value)-540,keys=modes(),mode=picker.value,s=Number(sample.value);
  const height=(k,j)=>peaks[k][j][s];
  const passes=(k,j)=>height(k,j)<.2;
  const first=k=>peaks[k].findIndex((_,j)=>passes(k,j));
  const changes=k=>peaks[k].filter((_,j)=>passes(k,j)!==passes(mode,j)).length;
  by('joinDeparture').textContent=time(540+i);
  start.setAttribute('aria-valuetext',time(540+i));
  by('joinEarlier').disabled=i===0;by('joinLater').disabled=i===60;
  table('joinTrips',['Výpočet',...heads()],[
   ['Max. · cm',...keys.map(k=>fmt(height(k,i)*100,4))],
   ['Výsledek',...keys.map(k=>passes(k,i)?'Projede':'Zastaví')],
   ['Poprvé',...keys.map(k=>first(k)<0?'—':time(first(k)+540))]
  ]);
  const margin=(height(mode,i)-.2)*1000;
  by('joinMargin').textContent=(local()?'Při zjemnění od 48 m a odjezdu v ':'Při odjezdu v ')+time(540+i)+' je maximum '+
   (Math.abs(margin)<.0005?'na hranici 20 cm.':fmt(Math.abs(margin),3)+' mm '+(margin<0?'pod':'nad')+' limitem 20 cm.');
  by('joinFirst').textContent=local()?'První průjezd při zjemnění od 48 m':'První průjezd s propojením';
  by('joinDiff').textContent=(local()?'Oproti zjemnění od 4 m':'Oproti síti 25 cm')+' se výsledek liší u '+
   changes(keys[0])+' z 61 jízd.'+
   (mode==='replay'?' Oproti jednosměrnému přehrání se liší u '+changes('ghost')+' jízd.':'');
  by('joinFirst').disabled=first(mode)<0;
  by('joinFirst').onclick=()=>{start.value=540+first(mode);drive()}
 }

 function panel(selected){
  buttons('joinPanels').forEach(b=>{
   const id=b.getAttribute('aria-controls');
   active(b,id===selected);by(id).hidden=id!==selected
  });
  by('joinClock').hidden=local()&&selected!=='joinGauges'&&selected!=='joinVolume'
 }
 function changeCase(){
  const isLocal=local();
  for(const id of ['placePick','placeTime','placeHelp','placeMap'])by(id).hidden=!isLocal;
  by('joinHelp').hidden=by('joinFlow').hidden=isLocal;
  const shortcut=buttons('joinTimes')[1];
  shortcut.dataset.t=isLocal?'175':'200';
  shortcut.textContent=isLocal?'17,5 s':'20 s';
  if(isLocal){
   by('joinClock').before(by('joinPanels'));
   period.value='0';performanceView();panel('placePerf')
  }else{
   by('joinClock').after(by('joinPanels'));
   by('joinClock').hidden=false;
   if(!by('placePerf').hidden)panel('joinVolume')
  }
  render();drive()
 }
 function slider(input,prev,next,fn){
  input.oninput=fn;
  by(prev).onclick=()=>{input.stepDown();fn()};
  by(next).onclick=()=>{input.stepUp();fn()}
 }
 slider(tick,'joinPrev','joinNext',render);
 slider(start,'joinEarlier','joinLater',drive);
 buttons('joinTimes').forEach(b=>b.onclick=()=>{tick.value=b.dataset.t;render()});
 buttons('joinPanels').forEach(b=>b.onclick=()=>panel(b.getAttribute('aria-controls')));
 picker.onchange=changeCase;
 period.onchange=performanceView;
 sample.onchange=drive;
 return {show(){
  picker.value='mixed';tick.value=720;sample.value='0';
  start.value=540+Math.max(0,peaks.mixed.findIndex(values=>values[0]<.2));
  by('joinHow').open=false;
  panel('joinVolume');changeCase()
 },placement(){
  picker.value='local';tick.value=611;
  start.value=540+Math.max(0,peaks.local.findIndex(values=>values[0]<.2));
  changeCase()
 }}
}

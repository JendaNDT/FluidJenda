// The ledger and vehicle have independent clocks. Keep the 25 cm run
// paired with its own experiment when switching the upstream boundary.
function setupCoupled(){
 const adaptive=__COUPLED_DATA__;
 const {depths,volumes,fixed}=adaptive;
 let {peaks,placement}=adaptive;
 const picker=by('joinCase'),tick=by('joinTick'),start=by('joinStart'),sample=by('joinSample');
 const buttons=group=>Array.from(by(group).children);
 const places=['Vstup · 4 m','Za ním · 5 m','Zatáčka · 54 m','Most · 65 m'];
 const labels={control:'25 cm',mixed:'Spojení','cut-control':'25 cm',ghost:'Záznam',replay:'Spojení'};
 const time=t=>fmt(t/10)+' s',amount=x=>fmt(x,3)+' m³';
 const active=(b,on)=>b.setAttribute('aria-pressed',String(on));
 const local=()=>picker.value==='local';
 const approach=()=>picker.value==='upstream'||picker.value==='fixed';
 const uniform=()=>picker.value==='uniform'||approach();
 const compareMaps=()=>local()||uniform();
 const modes=()=>approach()?['mixed','upstream','uniform']:({
  mixed:['control','mixed'],replay:['cut-control','ghost','replay'],
  local:['mixed','local'],uniform:['mixed','local','uniform']
 })[picker.value];
 const heads=()=>approach()?['Za','Před','Celá']:uniform()?['4 m','48 m','Celá']:local()?['4 m','48 m']:modes().map(k=>labels[k]);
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
  const keys=modes().slice(0,2),end=Number(period.value);
  const pair=approach()?placement.approach:placement.stats;
  const stats=keys.map(k=>pair[k]);
  by('placeA').textContent=approach()?'Za hrází':'Od 4 m';
  by('placeB').textContent=approach()?'Před hrází':'Od 48 m';
  const times=stats.map(d=>d.seconds.slice(end?end-12:0,end||72).reduce((a,b)=>a+b,0));
  const [base,next]=times,ratio=(base-next)/base;
  by('placeBase').textContent=fmt(base,2)+' s';
  by('placeLocal').textContent=fmt(next,2)+' s';
  by('placeBars').querySelectorAll('i').forEach((bar,i)=>bar.style.width=100*times[i]/Math.max(...times)+'%');
  by('placeSaving').textContent='O '+fmt(100*Math.abs(ratio))+' % '+(ratio>=0?'kratší':'delší')+' výpočet';
  by('placeSummary').textContent=(approach()?'Při zjemnění před hrází přibylo ':'Při zjemnění od 48 m ubylo ')+
   fmt(100*Math.abs(1-stats[1].cells/stats[0].cells))+' % buněk. Časy pocházejí z jednoho jádra procesoru.';
  table('placePerf',['Celých 72 s',...heads().slice(0,2)],[
   ['Buňky',...stats.map(d=>fmt(d.cells,0))],['Kroky',...stats.map(d=>fmt(d.steps,0))]
  ]);
  const different=peaks[keys[1]].filter((row,i)=>(row[0]<.2)!==(peaks.mixed[i][0]<.2)).length;
  by('placeRides').textContent='Změnil se výsledek '+different+' z 61 jízd při měření po 1 cm.'
 }

 function compareSection(t){
  const data=modes().map(k=>placement.series[k][t]);
  const volume=v=>uniform()?fmt(v,2):amount(v);
  const row=(label,i)=>[label,...data.map(d=>volume(d[i]))];
  table('joinVolume',[uniform()?'Objem · m³':'Oblast',...heads()],[
   row('Do 48 m',0),row('Od 48 m',2),row('Odteklo',3),
   ['Na začátku',...modes().map(k=>volume(placement.series[k][0][0]))]
  ]);
  by('joinVolume').querySelector('tbody tr:last-child').className='emphasis';
  by('joinNote').textContent=uniform()?
   'Na celé jemné síti prošlo řezem 48 m za hrází čistých '+amount(data[2][1])+'. Horní část zahrnuje i nádrž.':
   'Čistý přenos 48 m za hrází je '+amount(data[0][1])+' a '+amount(data[1][1])+'. Horní část zahrnuje i nádrž.';
  table('joinGauges',['Hloubka · cm',...heads()],
   ['Řez · 48 m','Za ním · 49 m',...places.slice(2)].map((label,i)=>[label,...data.map(d=>fmt(100*d[i+4],2))]));
  const gap=diff=>{
   const delta=1000*diff;
   return (Math.abs(delta)<.005?'0,00':(delta>0?'+':'−')+fmt(Math.abs(delta),2))+' mm'
  };
  by('joinDelta').textContent=approach()?
   'Rozdíl u mostu proti celé jemné síti při zjemnění za hrází je '+gap(data[0][7]-data[2][7])+
   ', před hrází je '+gap(data[1][7]-data[2][7])+'.':uniform()?
   'Rozdíl u mostu proti celé jemné síti při zjemnění od 4 m je '+gap(data[0][7]-data[2][7])+
   ', od 48 m je '+gap(data[1][7]-data[2][7])+'.':
   'Změna po posunu hranice v zatáčce '+gap(data[1][6]-data[0][6])+', u mostu '+gap(data[1][7]-data[0][7])+'.'
 }

 function render(){
  const t=Number(tick.value),mode=picker.value,full=mode==='mixed',keys=modes();
  by('placeTick').textContent=time(t);
  by('joinTime').textContent=time(t);
  tick.setAttribute('aria-valuetext',time(t));
  by('joinPrev').disabled=t===0;by('joinNext').disabled=t===720;
  buttons('joinTimes').forEach(b=>active(b,Number(b.dataset.t)===t));
  if(compareMaps()){compareSection(t);return}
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

 // The three rows share the same 61 departure times. Reuse the marks
 // while dragging the slider and rebuild when the study or sample rate changes.
 function drawReference(i,passes){
  const grid=by('refTracks'),keys=modes(),names=heads();
  const version=picker.value+sample.value;
  if(grid.dataset.sample!==version){
   grid.dataset.sample=version;
   grid.replaceChildren();
   keys.forEach((key,n)=>{
    const label=document.createElement('b'),track=document.createElement('div');
    label.textContent=names[n];track.className='refLine';
    for(let j=0;j<61;j++){
     const cell=document.createElement('i');
     cell.classList.toggle('halt',!passes(key,j));track.append(cell)
    }
    track.onclick=e=>{
     const rect=track.getBoundingClientRect();
     start.value=540+Math.max(0,Math.min(60,Math.floor(61*(e.clientX-rect.left)/rect.width)));
     drive()
    };
    grid.append(label,track)
   })
  }
  grid.querySelectorAll('.mark').forEach(cell=>cell.classList.remove('mark'));
  grid.querySelectorAll('.refLine').forEach(track=>track.children[i].classList.add('mark'));
  const disputed=[],different=[];
  for(let j=0;j<61;j++){
   const a=passes('mixed',j),b=passes(keys[1],j),ref=passes('uniform',j);
   if(a!==b)disputed.push(j);
   if(a!==ref||b!==ref)different.push(j)
  }
  const matches=disputed.filter(j=>passes('mixed',j)===passes('uniform',j)).length;
  const unanimous=different.length-disputed.length;
  const winner=matches===disputed.length?'4 m':matches===0?'48 m':'';
  const resolved=disputed.length-matches;
  by('joinDiff').textContent=approach()?
   'Zjemnění před hrází vyřešilo '+resolved+' z '+(resolved+unanimous)+' původních neshod s referencí. '+
   (matches?'Počet nových neshod je '+matches+'.':'Žádná nová neshoda nepřibyla.'):
   (disputed.length&&winner?
   'Ve všech '+disputed.length+' sporných jízdách se s referencí shodla varianta od '+winner+'. ':
   'Shoda u sporných odjezdů je '+matches+' z '+disputed.length+' pro 4 m a '+(disputed.length-matches)+' z '+disputed.length+' pro 48 m. ')+
   (unanimous?'U dalších '+unanimous+' odjezdů se od reference liší obě varianty.':'');
  by('refNext').disabled=!different.length;
  by('refNext').onclick=()=>{
   start.value=540+(different.find(j=>j>i)??different[0]);drive()
  }
 }

 function drive(){
  const i=Number(start.value)-540,keys=modes(),mode=uniform()?'uniform':picker.value,s=Number(sample.value);
  const height=(k,j)=>peaks[k][j][s];
  const passes=(k,j)=>height(k,j)<.2;
  const first=k=>peaks[k].findIndex((_,j)=>passes(k,j));
  const changes=k=>peaks[k].filter((_,j)=>passes(k,j)!==passes(mode,j)).length;
  by('joinDeparture').textContent=time(540+i);
  start.setAttribute('aria-valuetext',time(540+i));
  by('joinEarlier').disabled=i===0;by('joinLater').disabled=i===60;
  const rows=[
   ['Max. · cm',...keys.map(k=>fmt(height(k,i)*100,4))],
   ['Výsledek',...keys.map(k=>passes(k,i)?'Projede':'Zastaví')],
   ['Poprvé',...keys.map(k=>first(k)<0?'—':time(first(k)+540))]
  ];
  if(uniform()){
   rows.push(['Shoda',...keys.slice(0,2).map(k=>(61-changes(k))+' / 61'),'—']);
   drawReference(i,passes);
   if(approach()){
    const changed=keys.map(k=>fixed.peaks[k].filter((v,j)=>(v[s]<.2)!==(adaptive.peaks[k][j][s]<.2)).length);
    by('clockDiff').textContent=changed.every(n=>n===0)?
     'Pevný krok vody nezměnil výsledek žádné z 61 jízd na žádné síti.':
     'Po sjednocení kroku vody se z 61 jízd změnilo '+changed[0]+
     ' ve sloupci Za, '+changed[1]+' ve sloupci Před a '+changed[2]+' na celé síti.'
   }
  }
  table('joinTrips',['Výpočet',...heads()],rows);
  const margin=(height(mode,i)-.2)*1000;
  by('joinMargin').textContent=(uniform()?'Na celé jemné síti při odjezdu v ':local()?'Při zjemnění od 48 m a odjezdu v ':'Při odjezdu v ')+time(540+i)+' je maximum '+
   (Math.abs(margin)<.0005?'na hranici 20 cm.':fmt(Math.abs(margin),3)+' mm '+(margin<0?'pod':'nad')+' limitem 20 cm.');
  by('joinFirst').textContent=uniform()?'První průjezd na celé jemné síti':local()?'První průjezd při zjemnění od 48 m':'První průjezd s propojením';
  if(!uniform())by('joinDiff').textContent=(local()?'Oproti zjemnění od 4 m':'Oproti síti 25 cm')+' se výsledek liší u '+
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
  by('joinClock').hidden=compareMaps()&&selected!=='joinGauges'&&selected!=='joinVolume'
 }
 function changeCase(){
  const shared=compareMaps();
  ({peaks,placement}=picker.value==='fixed'?fixed:adaptive);
  by('clockMode').value=picker.value;
  by('waterClock').hidden=by('clockDiff').hidden=!approach();
  by('placeHelp').hidden=by('placeMap').hidden=!local();
  by('placePick').hidden=by('timingHelp').hidden=!(local()||approach());
  by('refHeader').hidden=picker.value!=='uniform';
  by('approachHeader').hidden=by('approachHelp').hidden=!approach();
  for(const id of ['refBand','refHelp','refNext'])by(id).hidden=!uniform();
  by('joinStudy').classList.toggle('reference',uniform());
  by('joinTitle').textContent=approach()?'Jemná síť':uniform()?'Celá síť 12,5 cm':'Propojené sítě';
  by('placeTime').hidden=!shared;
  by('joinHelp').hidden=by('joinFlow').hidden=shared;
  const shortcut=buttons('joinTimes')[1];
  shortcut.dataset.t=shared?'175':'200';
  shortcut.textContent=shared?'17,5 s':'20 s';
  if(shared){
   by('joinClock').before(by('joinPanels'));
   if(local()||approach()){
    period.value='0';performanceView()
   }
   panel(local()?'placePerf':'joinTrips')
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
 by('clockMode').onchange=()=>{
  const visible=buttons('joinPanels').find(b=>b.getAttribute('aria-pressed')==='true');
  const end=period.value;
  picker.value=by('clockMode').value;changeCase();
  period.value=end;performanceView();panel(visible.getAttribute('aria-controls'))
 };
 period.onchange=performanceView;
 sample.onchange=drive;
 return {show(){
  picker.value='mixed';tick.value=720;sample.value='0';
  start.value=540+Math.max(0,adaptive.peaks.mixed.findIndex(values=>values[0]<.2));
  by('joinHow').open=false;
  panel('joinVolume');changeCase()
 },placement(){
  picker.value='local';tick.value=611;
  start.value=540+Math.max(0,adaptive.peaks.local.findIndex(values=>values[0]<.2));
  changeCase()
 },reference(atDam,constant=false){
  picker.value=constant?'fixed':atDam?'upstream':'uniform';tick.value=611;sample.value='0';
  const peaks=(constant?fixed:adaptive).peaks;
  const other=atDam?peaks.uniform:peaks.local;
  start.value=540+Math.max(0,other.findIndex((values,j)=>(values[0]<.2)!==(peaks.mixed[j][0]<.2)));
  changeCase()
 }}
}

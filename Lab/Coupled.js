// The ledger and vehicle have independent clocks. Keep the 25 cm run
// paired with its own experiment when switching the upstream boundary.
function setupCoupled(){
 const {depths,volumes,peaks}=__COUPLED_DATA__;
 const picker=by('joinCase'),tick=by('joinTick'),start=by('joinStart'),sample=by('joinSample');
 const buttons=group=>Array.from(by(group).children);
 const places=['Vstup · 4 m','Za ním · 5 m','Zatáčka · 54 m','Most · 65 m'];
 const labels={control:'25 cm',mixed:'Spojení','cut-control':'25 cm',ghost:'Záznam',replay:'Spojení'};
 const time=t=>fmt(t/10)+' s',amount=x=>fmt(x,3)+' m³';
 const active=(b,on)=>b.setAttribute('aria-pressed',String(on));
 const modes=()=>picker.value==='mixed'?['control','mixed']:['cut-control','ghost','replay'];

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

 function render(){
  const t=Number(tick.value),mode=picker.value,full=mode==='mixed',keys=modes();
  const [up,net,back,down,lost,dam]=volumes[mode][t];
  const supply=full?volumes.mixed[0][0]:dam;
  by('joinTime').textContent=time(t);
  tick.setAttribute('aria-valuetext',time(t));
  by('joinPrev').disabled=t===0;by('joinNext').disabled=t===720;
  buttons('joinTimes').forEach(b=>active(b,Number(b.dataset.t)===t));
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
  table('joinGauges',['Místo · cm',...keys.map(k=>labels[k])],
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
  table('joinTrips',['Výpočet',...keys.map(k=>labels[k])],[
   ['Max. · cm',...keys.map(k=>fmt(height(k,i)*100,4))],
   ['Výsledek',...keys.map(k=>passes(k,i)?'Projede':'Zastaví')],
   ['Poprvé',...keys.map(k=>first(k)<0?'—':time(first(k)+540))]
  ]);
  const margin=(height(mode,i)-.2)*1000;
  by('joinMargin').textContent='Propojené sítě při odjezdu v '+time(540+i)+' dávají maximum '+
   (Math.abs(margin)<.0005?'na hranici 20 cm.':fmt(Math.abs(margin),3)+' mm '+(margin<0?'pod':'nad')+' limitem 20 cm.');
  by('joinDiff').textContent='Oproti síti 25 cm se výsledek liší u '+changes(keys[0])+' z 61 jízd.'+
   (mode==='replay'?' Oproti jednosměrnému přehrání se liší u '+changes('ghost')+' jízd.':'');
  by('joinFirst').disabled=first(mode)<0;
  by('joinFirst').onclick=()=>{start.value=540+first(mode);drive()}
 }

 function panel(selected){
  buttons('joinPanels').forEach((b,j)=>{
   active(b,j===selected);by(b.getAttribute('aria-controls')).hidden=j!==selected
  })
 }
 function slider(input,prev,next,fn){
  input.oninput=fn;
  by(prev).onclick=()=>{input.stepDown();fn()};
  by(next).onclick=()=>{input.stepUp();fn()}
 }
 slider(tick,'joinPrev','joinNext',render);
 slider(start,'joinEarlier','joinLater',drive);
 buttons('joinTimes').forEach(b=>b.onclick=()=>{tick.value=b.dataset.t;render()});
 buttons('joinPanels').forEach((b,j)=>b.onclick=()=>panel(j));
 picker.onchange=()=>{render();drive()};
 sample.onchange=drive;
 return {show(){
  picker.value='mixed';tick.value=720;sample.value='0';
  start.value=540+Math.max(0,peaks.mixed.findIndex(values=>values[0]<.2));
  by('joinHow').open=false;
  panel(0);render();drive()
 }}
}

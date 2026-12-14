// Each trip contains route status at departure, actual outcome, time of the
// largest sample (ms), its wheel and four simultaneous readings (0.1 mm).
function setupDrives(){
 const data=__DRIVE_DATA__;
 const sizes=['25 / 25','12,5 / 25','12,5 / 12,5'];
 const slider=by('departure'),limit=by('tripLimit');
 const seconds=(s,n=1)=>fmt(s,n)+' s';
 const depth=h=>fmt(h/100,2)+' cm';
 const rows=sizes.map((size,i)=>{
  const row=document.createElement('button');
  row.className='tripColumns';
  row.setAttribute('aria-controls','wheelCard');
  row.onclick=()=>{selected=i;render()};
  for(let k=0;k<4;k++)row.append(document.createElement('span'));
  row.children[0].textContent=size;
  by('tripRows').append(row);
  return row
 });
 let selected=2,changes=[];
 function render(){
  const t=Number(slider.value),grids=data[limit.value];
  by('tripTime').textContent=seconds(t/10);
  slider.setAttribute('aria-valuetext',seconds(t/10));
  by('earlier').disabled=t===0;by('later').disabled=t===600;
  grids.forEach((trips,i)=>{
   const [closed,stopped,,, ...water]=trips[t];
   const row=rows[i],cells=row.children;
   row.setAttribute('aria-pressed',selected===i);
   cells[1].textContent=closed?'Zavřeno':'Volno';
   cells[2].textContent=stopped?'Zastavil':'Projel';
   cells[2].className=stopped?'stop':'pass';
   cells[3].textContent=depth(Math.max(...water))
  });
  const [closed,stopped,ms,wheel,...water]=grids[selected][t];
  const elapsed=ms/1000-t/10;
  by('tripStatus').textContent=stopped?'Zastavil po '+seconds(elapsed,2):'Projel za 12 s';
  by('tripDistance').textContent=fmt(stopped?4*elapsed:48)+' m';
  water.forEach((h,k)=>{
   const colour=k===wheel?(stopped?'var(--alert)':'var(--mint)'):'';
   const label=by('wheel'+k);
   label.textContent=depth(h);
   label.style.color=colour;
   by('tyre'+k).style.fill=colour
  });
  by('tripNote').textContent='Čas simulace '+seconds(ms/1000,3)+' · '+(stopped?
   'Hranice '+limit.value+' cm dosažena.':'Největší hloubka během jízdy.');
  const first=grids[selected].findIndex(trip=>!trip[1]);
  const result=first<0?'Žádný vůz neprojel.':'První úspěšný odjezd v čase '+seconds(first/10)+'.';
  by('tripConclusion').textContent=result+(closed&&!stopped?
   ' Při zvoleném odjezdu byl brod zavřený. Pod koly zůstala voda pod limitem.':
   !closed&&stopped?' Při zvoleném odjezdu bylo volno, během jízdy voda dosáhla limitu.':'');
 }
 function choose(){
  const grids=data[limit.value];
  changes=[];
  for(let t=0;t<=600;++t)
   if(grids.some(trips=>trips[t][1]!==grids[0][t][1]))changes.push(t);
  by('jumpTrip').disabled=!changes.length;
  by('tripCount').textContent='Neshoda u '+changes.length+' z 601 odjezdů';
  slider.value=changes[0]??0;
  render()
 }
 by('jumpTrip').onclick=()=>{
  slider.value=changes.find(t=>t>Number(slider.value))??changes[0];
  render()
 };
 by('earlier').onclick=()=>{slider.stepDown();render()};
 by('later').onclick=()=>{slider.stepUp();render()};
 slider.oninput=render;limit.onchange=choose;
 return ()=>{limit.selectedIndex=by('profile').selectedIndex;selected=2;choose()}
}

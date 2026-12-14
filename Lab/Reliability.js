// End tick (inclusive) and [B stopped, C stopped], coarsest grid first.
// These recordings never feed the live water solve.
const {windows:referenceJourneys,depths:referenceDepths,costs:referenceCosts}=__RELIABILITY_DATA__;
const gridLabels=['1 m','50 cm','25 cm','12,5 cm'];
let referenceCase=null;

// Track the intervention history. Restoring a slider to its old position
// cannot undo a wave. Saves without a known history remain unclassified.
function knownScenario(candidate){
 if(m[18]||m[19])return null;
 if(candidate==='breach'&&m[9]===0)return candidate;
 if(m[9]!==-1||m[8]!==m[16])return null;
 if(candidate==='closed'&&!m[8]&&!m[17])return candidate;
 if(candidate==='pulse20'&&(m[0]<20?m[8]===1&&m[17]===20:!m[8]&&!m[17]))return candidate;
 return null
}
function gridChoice([b,c]){return !b?0:!c?1:2}
function compareJourneys(pairs){
 const choices=pairs.map(gridChoice);
 const split=choices.some(c=>c!==choices[0]);
 const lines=[];
 for(const [road,name] of ['Brod B','Objížďka C'].entries()){
  const pass=gridLabels.filter((_,i)=>!pairs[i][road]);
  if(pass.length&&pass.length<gridLabels.length){
   const sizes=pass.length===1?'síti '+pass[0]:'sítích '+pass.slice(0,-1).join(', ')+' a '+pass[pass.length-1];
   lines.push(name+' · vůz projede jen na '+sizes+'.')
  }
 }
 const common=['Brodem projede na všech čtyřech sítích.',
               'Na všech čtyřech sítích vůz projede jen objížďkou C.',
               'Na všech čtyřech sítích vůz zastaví na obou trasách.'];
 if(!split)lines.push(common[choices[0]]);
 else if(pairs.every(pair=>!pair[1]))lines.push('Objížďkou projede na všech čtyřech.');
 else if(pairs.every(pair=>pair[0]))lines.push('V brodu zastaví na všech čtyřech.');
 return {choices,split,detail:lines.join(' ')}
}

function liveAgreement(start,profile,result){
 const tick=Math.round(start*10),scenario=knownScenario(referenceCase);
 const unknown=detail=>({state:'unknown',detail,split:false});
 if(!scenario)return unknown('Pro tento průběh nemáme srovnání sítí.');
 if(tick>600)return unknown('Sítě jsme porovnali pro odjezdy do 60,0 s.');
 const periods=referenceJourneys[scenario][profile?30:20];
 const [,pairs]=periods.find(([end])=>tick<=end);
 const current=pairs[[1,2,4].indexOf(res)];
 if(!current||current.some((stop,i)=>stop!==result[12*profile+6*i]))
  return unknown('Výpočet se liší od záznamu. Shodu sítí nelze potvrdit.');
 const comparison=compareJourneys(pairs);
 return {...comparison,state:comparison.split?'split':'match'}
}

// Highlight all grids, the 24 previously disputed choices, or differences
// between the two finest grids. Keep all four rows visible for context.
function setupDepartures(){
 const slider=by('gridTick'),container=by('gridPeriods');
 const seconds=t=>fmt(t/10)+' s';
 const buttons=[],filters=[by('gridAll'),by('gridOriginal'),by('gridRefined')];
 let periods,focus=0;
 function differs(choices){
  return focus?choices[focus]!==choices[focus+1]:choices.some(c=>c!==choices[0])
 }
 function explain(choices){
  const names=['brod B','objížďka C','čekání'];
  const selected=choices[focus],next=choices[focus+1];
  if(selected===next)return 'Obě vybrané sítě se shodují. Volba pro tento odjezd je '+names[next]+'.';
  if(focus===1){
   const match=choices[3]===selected?'50 cm':choices[3]===next?'25 cm':'';
   if(match)return 'Síť 12,5 cm se shoduje se sítí '+match+'. Na obou vychází '+names[choices[3]]+'.';
   return 'Každá ze tří jemnějších sítí vede k jiné volbě.'
  }
  return 'Na síti 25 cm vychází '+names[selected]+', na 12,5 cm '+names[next]+'.'
 }
 function details(tick,pairs){
  const scenario=by('sampleCase').value,limit=by('sampleLimit').value;
  const peaks=referenceDepths[scenario][limit][tick];
  for(const [i,size] of [250,125].entries()){
   const [time,memory]=referenceCosts[scenario][size];
   by('cost'+size).textContent=fmt(time)+' s';
   by('rss'+size).textContent=memory===null?'—':fmt(memory/1024)+' MiB';
   for(const [road,name] of ['B','C'].entries()){
    const cell=by('depth'+name+size),stopped=pairs[i+2][road],h=peaks[2*i+road]/1000;
    // Just below the threshold may round to the threshold itself.
    cell.textContent=(!stopped&&h===Number(limit)?'< ':'')+fmt(h,3)+' cm';
    cell.className=stopped?'stop':'pass'
   }
  }
 }
 function render(){
  const tick=Number(slider.value),[,pairs]=periods.find(([end])=>tick<=end);
  const {choices,detail}=compareJourneys(pairs),split=differs(choices);
  by('gridTime').textContent=seconds(tick);
  slider.setAttribute('aria-valuetext',seconds(tick));
  by('gridEarlier').disabled=tick===0;
  by('gridLater').disabled=tick===600;
  by('gridVerdict').textContent=split?(focus?'Rozdílná volba':'Nejistá volba trasy'):'Shoda ve volbě trasy';
  by('gridVerdict').dataset.state=split?'split':'match';
  by('gridExplanation').textContent=focus?explain(choices):detail;
  const table=by('gridResults');
  table.replaceChildren();
  pairs.forEach((pair,i)=>{
   const row=table.insertRow();
   if(focus&&(i===focus||i===focus+1))row.className='emphasis';
   const label=document.createElement('th');
   label.scope='row';label.textContent=gridLabels[i];row.append(label);
   for(const stopped of pair){
    const cell=row.insertCell();
    cell.className=stopped?'stop':'pass';
    cell.textContent=stopped?'Zastaví':'Projede'
   }
   row.insertCell().textContent=['B','C','Počkat'][choices[i]]
  });
  details(tick,pairs);
  for(const {button,first,last} of buttons)
   button.setAttribute('aria-pressed',first<=tick&&tick<=last)
 }
 function select(jump=false){
  periods=referenceJourneys[by('sampleCase').value][by('sampleLimit').value];
  filters.forEach((button,i)=>button.setAttribute('aria-pressed',focus===i));
  const ranges=[];
  let start=0,count=0;
  for(const [end,pairs] of periods){
   if(differs(pairs.map(gridChoice))){
    const previous=ranges[ranges.length-1];
    if(previous&&previous.last===start-1)previous.last=end;
    else ranges.push({first:start,last:end});
    count+=end-start+1
   }
   start=end+1
  }
  by('gridCount').textContent=count?'Rozdílná volba u '+count+' z 601 odjezdů':'Shodná volba u všech 601 odjezdů';
  by('gridNote').textContent=(count?'Klepni na interval pro první sporný odjezd. ':'')+
   'Síť 12,5 cm se počítala předem pro celé Údolí. Jízda trvá až 12 s.';
  container.replaceChildren();buttons.length=0;
  const bands=['#497f77 0%'];
  for(const {first,last} of ranges){
   const button=document.createElement('button');
   button.textContent=first===last?seconds(first):fmt(first/10)+'–'+seconds(last);
   button.onclick=()=>{slider.value=first;render()};
   buttons.push({button,first,last});container.append(button);
   const from=100*first/601+'%',to=100*(last+1)/601+'%';
   bands.push('#497f77 '+from,'var(--sand) '+from,'var(--sand) '+to,'#497f77 '+to)
  }
  slider.style.setProperty('--bands','linear-gradient(to right,'+bands.join(',')+',#497f77 100%)');
  if(jump&&ranges.length)slider.value=ranges[0].first;
  render()
 }
 by('gridEarlier').onclick=()=>{slider.stepDown();render()};
 by('gridLater').onclick=()=>{slider.stepUp();render()};
 slider.oninput=render;
 filters.forEach((button,i)=>button.onclick=()=>{focus=i;select(true)});
 return {select,reset(){focus=0;by('gridDetails').open=false}}
}

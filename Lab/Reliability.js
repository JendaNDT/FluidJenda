// End tick (inclusive) and [B stopped, C stopped] on 1 m, 50 cm and 25 cm.
// These recordings never feed the live water solve.
const referenceJourneys=__RELIABILITY_DATA__;
const gridLabels=['1 m','50 cm','25 cm'];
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
  if(pass.length===1||pass.length===2)
   lines.push(name+' · vůz projede jen na '+(pass.length===1?'síti ':'sítích ')+pass.join(' a ')+'.')
 }
 const common=['Brodem projede na všech třech sítích.',
               'Na všech třech sítích vůz projede jen objížďkou C.',
               'Na všech třech sítích vůz zastaví na obou trasách.'];
 if(!split)lines.push(common[choices[0]]);
 else if(pairs.every(pair=>!pair[1]))lines.push('Objížďkou projede na všech třech.');
 else if(pairs.every(pair=>pair[0]))lines.push('V brodu zastaví na všech třech.');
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

function setupDepartures(){
 const slider=by('gridTick'),container=by('gridPeriods');
 const seconds=t=>fmt(t/10)+' s';
 const buttons=[];
 let periods;
 function render(){
  const tick=Number(slider.value),[,pairs]=periods.find(([end])=>tick<=end);
  const {choices,split,detail}=compareJourneys(pairs);
  by('gridTime').textContent=seconds(tick);
  slider.setAttribute('aria-valuetext',seconds(tick));
  by('gridEarlier').disabled=tick===0;
  by('gridLater').disabled=tick===600;
  by('gridVerdict').textContent=split?'Nejistá volba trasy':'Shoda ve volbě trasy';
  by('gridVerdict').dataset.state=split?'split':'match';
  by('gridExplanation').textContent=detail;
  const table=by('gridResults');
  table.replaceChildren();
  pairs.forEach((pair,i)=>{
   const row=table.insertRow();
   const label=document.createElement('th');
   label.scope='row';label.textContent=gridLabels[i];row.append(label);
   for(const stopped of pair){
    const cell=row.insertCell();
    cell.className=stopped?'stop':'pass';
    cell.textContent=stopped?'Zastaví':'Projede'
   }
   row.insertCell().textContent=['B','C','Počkat'][choices[i]]
  });
  for(const {button,first,last} of buttons)
   button.setAttribute('aria-pressed',first<=tick&&tick<=last)
 }
 function select(){
  periods=referenceJourneys[by('sampleCase').value][by('sampleLimit').value];
  const ranges=[];
  let start=0,count=0;
  for(const [end,pairs] of periods){
   if(compareJourneys(pairs).split){
    const previous=ranges[ranges.length-1];
    if(previous&&previous.last===start-1)previous.last=end;
    else ranges.push({first:start,last:end});
    count+=end-start+1
   }
   start=end+1
  }
  by('gridCount').textContent=count?'Rozdílná volba u '+count+' z 601 odjezdů':'Shodná volba u všech 601 odjezdů';
  by('gridNote').textContent=(count?'Klepni na interval pro první sporný odjezd. ':'')+
   'Vůz jede 4 m/s po dobu až 12 s. I při shodě ve volbě trasy se mohou hloubky lišit.';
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
  render()
 }
 by('gridEarlier').onclick=()=>{slider.stepDown();render()};
 by('gridLater').onclick=()=>{slider.stepUp();render()};
 slider.oninput=render;
 return select
}

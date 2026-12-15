function setupTracks(){
 const box=by('tracksLab'),soil=by('trackSoil'),passes=by('trackPasses'),litres=by('trackLitres'),link=by('trackLink');
 let connected=false,slot;
 const key='FluidJenda.tracks.v1';
 function updateTracks(){
  const ptr=sim.tracks(+soil.value,+passes.value,+litres.value,Number(connected));
  if(!ptr){by('trackNotice').textContent='Chyba výpočtu';return}
  const [depth,bank,capacity,spill,a,b,left,right]=new Float64Array(sim.memory.buffer,ptr,8);
  link.setAttribute('aria-pressed',String(connected));
  link.textContent=connected?'Oddělit koleje':'Propojit u dna';
  by('trackCount').textContent=passes.value;
  by('trackAdd').textContent=litres.value+' l';
  by('trackDepth').textContent=fmt(depth*100,2)+' cm';
  by('trackCapacity').textContent=fmt(capacity*1000)+' l';
  by('trackSpill').textContent=fmt(spill*1000)+' l';
  by('trackBanks').textContent=fmt(bank*1000)+' l';
  by('trackHeights').textContent=fmt(100*left,2)+' / '+fmt(100*right,2)+' cm';
  by('trackLV').textContent=fmt(1000*a)+' l';by('trackRV').textContent=fmt(1000*b)+' l';
  const base=48+depth*875,crest=48-bank*125;
  by('trackBed').setAttribute('d',`M0 48H21L34 ${crest}L48 48V${base}H118V48L132 ${crest}L145 48H175L188 ${crest}L202 48V${base}H272V48L286 ${crest}L299 48H320V144H0Z`);
  for(const [id,value] of [['trackLeft',left],['trackRight',right]]){
   by(id).setAttribute('y',base-value*875);
   by(id).setAttribute('height',value*875)
  }
  by('trackTube').setAttribute('d',connected?`M118 ${base}H202`:'')
 }
 function restore(v){
  soil.value=v[0];passes.value=v[1];litres.value=v[2];connected=v[3];updateTracks()
 }
 try{
  const v=JSON.parse(localStorage.getItem(key));
  if(Array.isArray(v)&&v.length===4&&[0,1].includes(v[0])&&Number.isInteger(v[1])&&v[1]>=0&&v[1]<=25
   &&Number.isInteger(v[2])&&v[2]>=0&&v[2]<=450&&v[2]%5===0&&typeof v[3]==='boolean')slot=v
 }catch{}
 by('trackLoad').disabled=!slot;
 by('trackSave').onclick=()=>{
  slot=[+soil.value,+passes.value,+litres.value,connected];by('trackLoad').disabled=false;
  try{localStorage.setItem(key,JSON.stringify(slot));by('trackNotice').textContent='Koleje uloženy.'}
  catch{by('trackNotice').textContent='Uloženo do zavření stránky.'}
 };
 by('trackLoad').onclick=()=>{restore(slot);by('trackNotice').textContent='Koleje obnoveny.'};
 by('trackExample').onclick=()=>restore([1,8,150,false]);
 link.onclick=()=>{connected=!connected;updateTracks()};
 soil.onchange=passes.oninput=litres.oninput=updateTracks;
 by('showTracks').onclick=()=>{playing=false;update();updateTracks();box.showModal();box.scrollTop=0};
 by('tracksClose').onclick=()=>box.close();
 if(location.hash==='#koleje')by('showTracks').click()
}

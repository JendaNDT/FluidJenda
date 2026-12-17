function pause(){playing=false;cancelAnimationFrame(raf);el('play').textContent='Přehrát'}
function tick(t){
 const end=views[view][1];
 const next=Math.min(end,from+Math.floor(Math.max(0,t-started)*hz*.001*Number(el('speed').value)));
 if(frame!==next){frame=next;render()}
 if(frame===end)pause();else raf=requestAnimationFrame(tick)
}
function seek(i){
 pause();frame=i;
 const [lo,hi]=views[view];if(i<lo||i>hi){view=0;el('speed').value='1'}
 render()
}
function group(sel,set){
 buttons(sel).forEach((b,j)=>b.onclick=()=>{set(j);render()})
}
group('#radius',j=>radius=j?38:48);
group('nav',j=>tab=j);
function choosePhase(j){
 view=j;el('speed').value=j===1?'.1':'1';seek(views[j][0])
}
buttons('#phase').forEach((b,j)=>b.onclick=()=>choosePhase(j));

function pause(){playing=false;cancelAnimationFrame(raf);el('play').textContent='Přehrát'}
function tick(t){
 const next=Math.min(limit,from+Math.floor(Math.max(0,t-start)*.06*Number(el('speed').value)));
 if(frame!==next){frame=next;render()}
 if(frame===limit)pause();else raf=requestAnimationFrame(tick)
}
function seek(i){pause();frame=i;if(i<240)zoom=false;render()}
function group(sel,set){
 const list=buttons(sel);
 list.forEach((b,j)=>b.onclick=()=>{
  list.forEach((q,k)=>q.setAttribute('aria-pressed',j===k));set(j);render()
 });
 list[0].click()
}
group('nav',n=>tab=n);
group('#radius',n=>radius=n?38:48);
group('#direction',n=>direction=n?'up':'down');
el('speed').onchange=()=>{from=frame;start=performance.now()};
el('scrub').oninput=e=>seek(+e.target.value);
el('end').onclick=()=>seek(limit);
el('start').onclick=()=>seek(0);
el('jump').onclick=()=>seek(release);
el('zoom').onclick=()=>{zoom=!zoom;seek(zoom?Math.max(frame,240):frame)};
el('play').onclick=()=>{
 if(playing)return pause();
 if(frame===limit)seek(zoom?240:0);
 from=frame;start=performance.now();playing=true;el('play').textContent='Pauza';raf=requestAnimationFrame(tick)
};
function cursor(e){
 const b=el('chart').getBoundingClientRect(),first=zoom?240:0;
 seek(first+Math.round((limit-first)*Math.max(0,Math.min(1,(e.clientX-b.left-46)/(b.width-62)))))
}
el('chart').onpointerdown=e=>{el('chart').setPointerCapture(e.pointerId);cursor(e)};
el('chart').onpointermove=e=>{if(el('chart').hasPointerCapture(e.pointerId))cursor(e)};
window.addEventListener('resize',render)

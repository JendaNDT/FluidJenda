el('ref').onclick=()=>{relative=!relative;render()};
el('speed').onchange=()=>{from=frame;started=performance.now()};
el('scrub').oninput=e=>seek(+e.target.value);
el('sub').oninput=details;
el('start').onclick=()=>choosePhase(0);
el('jump').onclick=()=>seek(release);
el('end').onclick=()=>seek(limit);
el('play').onclick=()=>{
 if(playing)return pause();
 if(frame===views[view][1])seek(views[view][0]);
 from=frame;started=performance.now();playing=true;el('play').textContent='Pauza';raf=requestAnimationFrame(tick)
};
function cursor(e){
 const b=el('chart').getBoundingClientRect(),[lo,hi]=views[view];
 seek(lo+Math.round((hi-lo)*Math.max(0,Math.min(1,(e.clientX-b.left-56)/(b.width-72)))))
}
el('chart').onpointerdown=e=>{el('chart').setPointerCapture(e.pointerId);cursor(e)};
el('chart').onpointermove=e=>{if(el('chart').hasPointerCapture(e.pointerId))cursor(e)};
document.addEventListener('click',e=>{
 if(e.detail && e.target.closest('button'))e.target.closest('button').blur()
});
window.addEventListener('keydown',e=>{
 if(e.altKey||e.ctrlKey||e.metaKey||e.target.matches('select,#sub,summary')||e.target.isContentEditable)return;
 const [lo,hi]=views[view],key=e.key.toLowerCase();
 if(key==='arrowleft'||key==='arrowright'){
  const delta=(key==='arrowright'?1:-1)*(e.shiftKey?hz:1);
  seek(Math.min(hi,Math.max(lo,frame+delta)))
 }else if(key==='home'||key==='end')seek(key==='home'?lo:hi);
 else if(key===' '){
  if(e.target.matches('button:focus-visible')&&e.target.id!=='play')return;
  if(!e.repeat)el('play').click()
 }else if(key==='u')seek(release);
 else if(key==='r'){if(!e.repeat)el('ref').click()}
 else if(/^Digit[1-4]$/.test(e.code))choosePhase(Number(e.code.slice(-1))-1);
 else if(/^[1-4]$/.test(key))choosePhase(Number(key)-1);
 else return;
 e.preventDefault()
});
window.addEventListener('resize',render);

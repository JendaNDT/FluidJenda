const el=id=>document.getElementById(id),scene=el('scene'),c=scene.getContext('2d');
const sky='#80d6ff',mint='#7fecc4',gold='#ffcb82',white='#f0fbff',grey='#b4cfdb',bg='#102d3d';
const fmt=(n,d=0)=>(Math.abs(n)<.5*10**(-d)?0:n).toFixed(d).replace('.',',');
const mm=n=>fmt(n,3)+' mm', force=n=>fmt(n,2)+' N', speed=n=>fmt(n,2)+' mm/s';
const change=n=>(n>=.0005?'+':'')+mm(n);
const release=300,limit=420;
const buttons=sel=>[...document.querySelectorAll(sel+' button')];
let tab=0,frame=release,radius=48,direction='down',playing=false,start=0,from=0,raf,zoom=true;

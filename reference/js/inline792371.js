
(()=>{
/* Интро «Sanya Studio». Загрузка игры стартует только после ролика: загрузчик (внизу страницы) ждёт window.__intro. */
const st=window.setTimeout.bind(window),ct=window.clearTimeout.bind(window); /* нативные: загрузчик ниже подменяет setTimeout на время сборки мира */
const sp=document.getElementById('sp'),v=document.getElementById('spv'),src=document.getElementById('sp-src');
let done=0,url='',wd=0,go;
window.__intro=new Promise(r=>go=r);
const finish=()=>{if(done)return;done=1;ct(wd);sp.classList.add('out');go();
 st(()=>{try{v.pause();v.removeAttribute('src');v.load()}catch(e){}sp.remove();if(url)URL.revokeObjectURL(url)},700)};
try{if(sessionStorage.getItem('dg_ni')==='1'){sessionStorage.removeItem('dg_ni');src.remove();return finish()}}catch(e){}
try{const b=atob((src.textContent||'').trim()),n=b.length,u=new Uint8Array(n);for(let i=0;i<n;i++)u[i]=b.charCodeAt(i);url=URL.createObjectURL(new Blob([u],{type:'video/mp4'}))}catch(e){}
src.remove();
if(!url)return finish();
v.addEventListener('ended',finish);
v.addEventListener('error',finish);
/* страховка: если ролик не стартовал (например, экономия энергии в iOS) — не держим игру */
wd=st(finish,5000);
v.addEventListener('playing',()=>{ct(wd);wd=st(finish,(isFinite(v.duration)&&v.duration>0?v.duration:3)*1000+2000)},{once:true});
v.src=url;
try{const p=v.play();if(p&&p.catch)p.catch(finish)}catch(e){finish()}
})();
(()=>{
/* Горизонтальный экран. Браузер разрешает зафиксировать ориентацию только в полноэкранном режиме (Android);
   на iPhone это невозможно в принципе — там показываем подсказку «Поверните телефон». Только на сенсорных устройствах. */
const R=document.getElementById('rot'),so=screen.orientation;
const touch=matchMedia('(pointer:coarse)').matches||(navigator.maxTouchPoints>0&&!matchMedia('(pointer:fine)').matches);
if(!R||!touch)return;
const de=document.documentElement,isFS=()=>document.fullscreenElement||document.webkitFullscreenElement,
 reqFS=de.requestFullscreen||de.webkitRequestFullscreen,canLock=!!(so&&so.lock&&reqFS);
const lock=()=>{try{const p=so&&so.lock&&so.lock('landscape');if(p&&p.catch)p.catch(()=>{})}catch(e){}};
const unlock=()=>{try{so&&so.unlock&&so.unlock()}catch(e){}};
const fch=()=>isFS()?lock():unlock();
document.addEventListener('fullscreenchange',fch);document.addEventListener('webkitfullscreenchange',fch);
lock(); /* в установленном PWA и некоторых браузерах работает и без полного экрана */
const goFS=()=>{if(isFS()||!reqFS)return lock();try{const p=reqFS.call(de);if(p&&p.then)p.then(lock,()=>{})}catch(e){}};
document.getElementById('rot-s').textContent=canLock?'Коснитесь экрана — игра повернётся сама':'Игра рассчитана на горизонтальный экран. Включите поворот экрана и поверните телефон';
let dis=0;try{dis=sessionStorage.getItem('dg_rot')}catch(e){}
const upd=()=>{R.hidden=!(innerHeight>innerWidth&&!dis)};
R.addEventListener('click',e=>{if(!e.target.closest('#rot-x'))goFS()});
document.getElementById('rot-x').addEventListener('click',()=>{dis=1;try{sessionStorage.setItem('dg_rot','1')}catch(e){}upd()});
addEventListener('resize',upd);addEventListener('orientationchange',upd);
const mq=matchMedia('(orientation:portrait)');mq.addEventListener?mq.addEventListener('change',upd):mq.addListener&&mq.addListener(upd);
upd();
})();

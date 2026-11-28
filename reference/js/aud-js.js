
(()=>{
/* Музыка: меню (Menu_Soundtrack.mp3) и бег (run_music.mp3). Файлы вшиты в страницу ниже. */
const SK='digger_gp5_set',V={menu:.5,run:.55},RI={menu:.4,run:4},RO={menu:.8,run:2.2},A={},T={menu:0,run:0},EV=['pointerdown','pointerup','touchend','mousedown','click','keydown'];
let cfg={menu:1,run:1},ctx='load',runF=0,lastRun=0,hid=0,armed=0,primed=0,prepped=0,live=0,tm=0,lt=0,volOK=true;
try{const s=JSON.parse(localStorage.getItem(SK)||'null');if(s){cfg.menu=s.menu==0?0:1;cfg.run=s.run==0?0:1}}catch(e){}
try{const a=new Audio();a.volume=.5;volOK=Math.abs(a.volume-.5)<.01}catch(e){}
const store=()=>{try{localStorage.setItem(SK,JSON.stringify(cfg))}catch(e){}};
const url=id=>{const el=document.getElementById(id);if(!el)return'';let u;try{const s=atob((el.textContent||'').trim()),n=s.length;u=new Uint8Array(n);for(let i=0;i<n;i++)u[i]=s.charCodeAt(i)}catch(e){return''}el.remove();return URL.createObjectURL(new Blob([u],{type:'audio/mpeg'}))};
/* браузеры не дают включить звук без касания: ждём первое касание/клавишу и пробуем снова */
function arm(){if(armed)return;armed=1;EV.forEach(e=>document.addEventListener(e,onG,true))}
function disarm(){if(!armed)return;armed=0;EV.forEach(e=>document.removeEventListener(e,onG,true))}
function onG(){disarm();prime();sync()}
/* iOS: «бегущий» трек нужно один раз запустить из касания, иначе позже он не включится сам */
function prime(){const a=A.run;if(primed||!a||T.run||!a.paused)return;primed=1;a.muted=true;let p;try{p=a.play()}catch(e){a.muted=false;primed=0;return}
 const done=()=>{if(!T.run){a.pause();try{a.currentTime=0}catch(e){}}a.muted=false};if(p&&p.then)p.then(done,()=>{a.muted=false;primed=0});else done()}
function play(k){const a=A[k];if(!a||!a.paused)return;if(volOK)a.volume=0;let p;try{p=a.play()}catch(e){return}if(p&&p.catch)p.catch(()=>{if(T[k])arm()})}
function step(){const n=performance.now(),dt=Math.min(.25,(n-lt)/1e3);lt=n;let go=0;
 for(const k in A){const a=A[k],t=T[k]*V[k];let v=a.volume;
  if(v!==t){const r=(t>v?RI[k]:RO[k])*dt;v=t>v?Math.min(t,v+r):Math.max(t,v-r);a.volume=Math.max(0,Math.min(1,v));go=1}
  if(!T[k]&&v<=.001&&!a.paused)a.pause()}
 if(!go){clearInterval(tm);tm=0}}
function sync(){if(!prepped||!live)return;
 const w={menu:ctx=='menu'&&cfg.menu&&!hid?1:0,run:ctx=='game'&&runF&&cfg.run&&!hid?1:0};
 for(const k in A){const a=A[k];T[k]=w[k];if(w[k]){if(a.paused)play(k)}else if(!volOK&&!a.paused)a.pause()}
 if(volOK&&!tm){lt=performance.now();tm=setInterval(step,33)}}
document.addEventListener('visibilitychange',()=>{hid=document.hidden?1:0;if(hid)for(const k in A){A[k].pause();if(volOK)A[k].volume=0}sync()});
window.AUD={
 /* декодируем вшитые mp3 в звуковые файлы в памяти (вызывается на экране загрузки) */
 prep(){if(prepped)return;prepped=1;[['menu','aud-menu'],['run','aud-run']].forEach(([k,id])=>{const src=url(id);if(!src)return;const a=new Audio();a.preload='auto';a.loop=true;a.volume=0;a.src=src;a.addEventListener('error',()=>console.warn('audio',k,a.error));A[k]=a})},
 /* загрузка закончилась — включаем музыку меню */
 ready(){live=1;if(ctx=='load')ctx='menu';sync()},
 /* игра началась — музыка меню затихает */
 game(){ctx='game';runF=0;sync()},
 /* вызывается каждый кадр: true, пока игрок бежит */
 run(f){const n=performance.now();if(f){lastRun=n;if(!runF){runF=1;sync()}}else if(runF&&n-lastRun>200){runF=0;sync()}},
 get(k){return cfg[k]?1:0},
 set(k,v){if(!(k in cfg))return;cfg[k]=v?1:0;store();sync()}};
})();

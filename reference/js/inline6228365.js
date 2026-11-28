
(()=>{
/* Экран загрузки: полоска двигается только когда реально закончен этап работы */
const q=s=>document.querySelector(s),L=q('#ld'),F=q('#ld .l-fl'),E=q('#ld .l-ed'),PC=q('#ld .l-pc'),LB=q('#ld .l-lb');
const raf=requestAnimationFrame.bind(window),st=setTimeout.bind(window),si=setInterval.bind(window),Q=[];
let hold=1,ERR=null,shown=0,base=0,TOT=1;
/* пока мир собирается, отложенные кадры и таймеры игры ждут — как и раньше, стартуют после сборки */
window.requestAnimationFrame=f=>hold?(Q.push([0,f]),0):raf(f);
window.setTimeout=(f,d,...a)=>hold?(Q.push([1,f,d,a]),0):st(f,d,...a);
window.setInterval=(f,d,...a)=>hold?(Q.push([2,f,d,a]),0):si(f,d,...a);
addEventListener('error',e=>{if(hold&&!ERR)ERR=e.error||new Error(e.message)});
const setP=p=>{p=Math.max(shown,Math.min(100,p));shown=p;F.style.clipPath='inset(0 '+(100-p)+'% 0 0)';E.style.left=p+'%';E.style.opacity=p>0&&p<100?1:0;PC.textContent=Math.round(p)+'%';L.setAttribute('aria-valuenow',Math.round(p))};
const yieldF=()=>new Promise(r=>{let d=0;const g=()=>d||(d=1,r());raf(()=>st(g,0));st(g,90)});
const run=(code,name)=>{ERR=null;const s=document.createElement('script');s.textContent=code+'\n//# sourceURL='+name;document.head.appendChild(s);s.remove();if(ERR)throw ERR};
const THREE_URL='https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js',THREE_SIZE=605000;
const fonts=async()=>{const l=q('#gf');await new Promise(r=>{if(!l||l.dataset.done)return r();l.addEventListener('load',r);l.addEventListener('error',r);st(r,2500)});
 await Promise.race([Promise.all([document.fonts.load('500 20px Oswald'),document.fonts.load('700 20px Oswald')]),new Promise(r=>st(r,2500))])};
const three=async rep=>{if(window.THREE)return;
 try{const r=await fetch(THREE_URL);if(!r.ok)throw 0;const rd=r.body.getReader(),parts=[];let n=0;
  for(;;){const x=await rd.read();if(x.done)break;parts.push(x.value);n+=x.value.length;rep(Math.min(.98,n/THREE_SIZE))}
  run(await new Blob(parts).text(),'three.min.js')}
 catch(e){if(window.THREE)return;await new Promise((ok,no)=>{const s=document.createElement('script');s.src=THREE_URL;s.onload=ok;s.onerror=()=>no(new Error('не удалось загрузить three.js — проверь интернет'));document.head.append(s)})}
 if(!window.THREE)throw new Error('three.js не запустился')};
const G=[["Иконки предметов", 3], ["Сцена и освещение", 4.06], ["Улица и инструменты", 3.31], ["Магазины и товары", 3.31], ["Рюкзак и сохранения", 4.74], ["Подъезд и убежища", 3.38], ["ФВУ и генераторы", 5.52], ["Город: гаражи, машины, люди", 3.86], ["Жители, день и ночь", 3.43], ["Небо, дождь, отражения", 3.58], ["Фонарик и ночной свет", 3.81], ["Модели машин", 7.44], ["Блики и солнце", 5.63], ["Дневной RTX-грейдинг", 1.5], ["Меню, дороги и дома", 3.94], ["Верстак и материалы", 1.5], ["Машина", 1.5], ["История деда", 1.5], ["Детали убежищ (RTX)", 1.5], ["Еда и вода (RTX)", 1.5], ["Атмосфера S.T.A.L.K.E.R. 2 (RTX)", 2]];
const chunk=k=>()=>run(document.getElementById('g'+k).textContent,'game-'+k+'.js');
const S=[['Шрифты',4,fonts],['Движок',24,three]];
G.forEach((g,k)=>S.push([g[0],g[1],k?chunk(k):async()=>{chunk(0)();await Promise.all(Object.values(IMG).map(u=>{const i=new Image();i.src=u;return i.decode().catch(()=>0)}))}]));
S.push(['Музыка',2,async()=>{await yieldF();window.AUD&&AUD.prep()}]);
S.push(['Компиляция шейдеров',9,()=>{try{R.compile(sc,cam);R.render(sc,cam)}catch(e){console.warn('warmup',e)}}]);
TOT=S.reduce((a,s)=>a+s[1],0);
const release=()=>{hold=0;window.requestAnimationFrame=raf;window.setTimeout=st;window.setInterval=si};
(async()=>{
 try{
  await window.__intro; /* сначала интро-видео */
  for(const s of S){LB.textContent=s[0]+'…';await yieldF();await s[2](f=>setP((base+f*s[1])/TOT*100));base+=s[1];setP(base/TOT*100)}
  release();Q.forEach(x=>x[0]?x[0]==1?st(x[1],x[2],...x[3]):si(x[1],x[2],...x[3]):raf(x[1]));
  LB.textContent='Готово';await yieldF();await yieldF();st(()=>{L.classList.add('out');window.AUD&&AUD.ready();st(()=>{L.remove();document.querySelectorAll('script[data-g]').forEach(s=>s.remove())},800)},400)
 }catch(e){console.error('загрузка',e);release();L.classList.add('bad');LB.textContent='Ошибка: '+((e&&e.message)||e)}
})();
q('#ld .l-rt').onclick=()=>location.reload();
})();

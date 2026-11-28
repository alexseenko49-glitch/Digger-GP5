const DN=140,dg=new T.BufferGeometry(),dp=new Float32Array(DN*3),dc=document.createElement('canvas');for(let i=0;i<DN*3;i++)dp[i]=(Math.random()-.5)*16;dg.setAttribute('position',new T.BufferAttribute(dp,3));
dc.width=dc.height=32;{const x=dc.getContext('2d'),g=x.createRadialGradient(16,16,0,16,16,16);g.addColorStop(0,'#fff');g.addColorStop(1,'#fff0');x.fillStyle=g;x.fillRect(0,0,32,32)}
const dust=new T.Points(dg,new T.PointsMaterial({size:.035,map:new T.CanvasTexture(dc),color:0xffe9c4,transparent:true,opacity:.6,depthWrite:false}));dust.frustumCulled=false;sc.add(dust);
function gfx(dt,t){const k=Z[zn].k;dome.position.copy(P);
 if(k=='out'){sun.position.set(P.x+40,60,P.z+25);sun.target.position.set(P.x,0,P.z);sun.target.updateMatrixWorld()}
 dust.visible=k=='dark';if(k=='dark'){const c=[P.x,P.y,P.z],r=[16,7,16];for(let i=0;i<DN;i++)for(let j=0;j<3;j++){const q=i*3+j;dp[q]+=Math.sin(t*.0004+i*1.7+j*2.3)*dt*.12;dp[q]=c[j]+(((dp[q]-c[j]+r[j]/2)%r[j]+r[j])%r[j]-r[j]/2)}dg.attributes.position.needsUpdate=true}}
sc.traverse(o=>{if(o.isMesh&&!o.material.isMeshBasicMaterial&&!o.castShadow&&!o.receiveShadow)o.castShadow=o.receiveShadow=true});
let GT=0,paused=0,pb0=0,pzV='main';const GS={q:0,sh:0,rtx:0};
const UIK='digger_gp5_hud';let UIH=0;try{UIH=JSON.parse(localStorage.getItem(UIK))==1?1:0}catch(e){}
function setUIH(v){UIH=v?1:0;document.body.classList.toggle('nohud',!!UIH);try{localStorage.setItem(UIK,UIH)}catch(e){}}setUIH(UIH);
function applyG(){const d=devicePixelRatio,ss=Math.min(GS.rtx?8192:[1024,2048,4096][GS.q],R.capabilities.maxTextureSize);R.setPixelRatio(GS.rtx?Math.min(d*2.5,4):[Math.min(d,1),Math.min(d,2),Math.min(d*1.5,3)][GS.q]);R.setSize(innerWidth,innerHeight);R.shadowMap.enabled=!!GS.sh;R.toneMappingExposure=GS.rtx?1.5:1.35;R.domElement.style.filter=GS.rtx?'contrast(1.1) saturate(1.2)':'';
for(const l of[sun,fl]){const m=ss>>(l==fl?1:0);l.shadow.mapSize.set(m,m);if(l.shadow.map){l.shadow.map.dispose();l.shadow.map=null}}
sc.traverse(o=>{if(o.material)(Array.isArray(o.material)?o.material:[o.material]).forEach(m=>m.needsUpdate=true)})}
const pzKB=matchMedia('(hover:hover) and (pointer:fine)').matches,pzAU=()=>window.AUD||{get:()=>1,set(){}},
pzIC={play:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M8 5v14l11-7z" style="fill:currentColor;stroke:none"/></svg>',
set:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 6h8.8M17.2 6H20M4 12h2.8M11.2 12H20M4 18h9.8M18.2 18H20"/><circle cx="15" cy="6" r="2.2"/><circle cx="9" cy="12" r="2.2"/><circle cx="16" cy="18" r="2.2"/></svg>',
save:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M12 4v10M8 10.5l4 4 4-4M5 19h14"/></svg>',
ok:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M5 12.5l4.5 4.5L19 7.5"/></svg>',
home:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M4 11.5L12 4l8 7.5M6.5 10v9.5h11V10M10 19.5v-5h4v5"/></svg>',
back:'<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M15 5l-7 7 7 7"/></svg>'};
let pzT=0;
function pzBtn(id,c,t,s,ic){return '<button class="pb'+c+'" id="'+id+'"><span class="pb-x"><span class="pb-t">'+t+'</span><span class="pb-s">'+s+'</span></span><i class="pb-i">'+pzIC[ic]+'</i></button>'}
function pzSw(id,t,d,on,w){return '<button class="sw" id="'+id+'" role="switch" aria-checked="'+(on?'true':'false')+'"><span class="sw-x"><span class="sw-t">'+t+'</span><span class="sw-d'+(w?' warn':'')+'">'+d+'</span></span><em class="sw-v">'+(on?'вкл':'выкл')+'</em><i class="sw-k"></i></button>'}
function pzSync(){[0,1,2].forEach(i=>{const b=$('q'+i),on=!GS.rtx&&GS.q==i;b.classList.toggle('on',on);b.setAttribute('aria-pressed',on?'true':'false')});
 const sw=(id,on)=>{const b=$(id);b.setAttribute('aria-checked',on?'true':'false');b.querySelector('.sw-v').textContent=on?'вкл':'выкл'};
 sw('shd',GS.sh);sw('rtx',GS.rtx);sw('swMenu',pzAU().get('menu'));sw('swRun',pzAU().get('run'));sw('swUi',UIH)}
function pzSave(){const b=$('pmSave');if(!b)return;save();const s=b.querySelector('.pb-s'),ic=b.querySelector('.pb-i');b.classList.add('ok');s.textContent='Сохранено';ic.innerHTML=pzIC.ok;clearTimeout(pzT);
 pzT=setTimeout(()=>{b.classList.remove('ok');s.textContent='Записать прогресс сейчас';ic.innerHTML=pzIC.save},2200)}
function pzHome(){$('ps').querySelectorAll('button').forEach(b=>b.disabled=true);$('pmHome').querySelector('.pb-s').textContent='Сохраняю и выхожу…';save();setTimeout(()=>location.reload(),150)}
function lgRow(){const c=window.DG_LANG,b=(id,l,t)=>'<button class="sg-b'+(c==l?' on':'')+'" id="'+id+'" lang="'+l+'" aria-pressed="'+(c==l?'true':'false')+'">'+t+'</button>';
 return '<section><h3>Язык</h3><div class="seg" style="grid-template-columns:repeat(3,minmax(0,1fr))" role="group" aria-label="Язык">'+b('lgRu','ru','Русский')+b('lgUk','uk','Українська')+b('lgEn','en','English')+'</div><div class="sw-d" style="margin:2px 2px 0">Игра перезапустится, прогресс сохранится</div></section>'}
function lgBind(){const go=l=>{if(l==window.DG_LANG)return;DG_SETLANG(l);$('ps').querySelectorAll('button').forEach(b=>b.disabled=true);try{save()}catch(e){}setTimeout(()=>location.reload(),150)};$('lgRu').onclick=()=>go('ru');$('lgUk').onclick=()=>go('uk');$('lgEn').onclick=()=>go('en')}
function drawPause(v){if(v)pzV=v;const o=$('ps');o.dataset.v=pzV;
 if(pzV=='set'){
  o.innerHTML='<div class="sp" role="dialog" aria-modal="true" aria-labelledby="pmT"><div class="sp-h"><button class="sp-x" id="stBack" aria-label="Назад">'+pzIC.back+'</button><h2 id="pmT">Настройки</h2></div><div class="sp-b">'
  +'<section><h3>Звук</h3>'+pzSw('swMenu','Музыка в главном меню','Играет по кругу, пока ты в меню',pzAU().get('menu'))+pzSw('swRun','Музыка при беге','Включается, пока ты бежишь',pzAU().get('run'))+'</section>'
  +'<section><h3>Графика</h3><div class="sg-t" id="sgT">Качество</div><div class="seg" role="group" aria-labelledby="sgT">'+['Низкое','Среднее','Высокое'].map((t,i)=>'<button class="sg-b" id="q'+i+'">'+t+'</button>').join('')+'</div>'
  +pzSw('shd','Тени','Красивее, но сильнее нагружает устройство',GS.sh)+pzSw('rtx','RTX-режим','⚠ Это может быть опасно для вашего устройства',GS.rtx,1)+'</section>'+'<section><h3>Интерфейс</h3>'+pzSw('swUi','Спрятать интерфейс',pzKB?'Без шкал и подсказок. Пауза — клавиша Esc':'Без шкал и кнопок. Пауза — едва заметный ⏸ сверху',UIH)+'</section>'+(pzKB&&window.DGK?DGK.row():'')+lgRow()+(window.CHX?CHX.row():'')+'</div></div>';
  [0,1,2].forEach(i=>$('q'+i).onclick=()=>{GS.q=i;GS.rtx=0;applyG();pzSync()});
  $('shd').onclick=()=>{GS.sh=!GS.sh;applyG();pzSync()};$('rtx').onclick=()=>{GS.rtx=!GS.rtx;applyG();pzSync()};
  $('swMenu').onclick=()=>{pzAU().set('menu',!pzAU().get('menu'));pzSync()};$('swRun').onclick=()=>{pzAU().set('run',!pzAU().get('run'));pzSync()};$('swUi').onclick=()=>{setUIH(!UIH);pzSync()};
  $('stBack').onclick=()=>drawPause('main');lgBind();window.DGK&&pzKB&&DGK.bind(()=>drawPause('keys'));window.CHX&&CHX.bind();pzSync();$('stBack').focus({preventScroll:true})}
 else if(pzV=='keys'&&window.DGK){DGK.draw(o,()=>drawPause('set'))}
 else{
  o.innerHTML='<div class="pm" role="dialog" aria-modal="true" aria-labelledby="pmT"><header><i class="pm-z"></i><h2 class="pm-t" id="pmT">Пауза</h2></header><div class="pm-b">'
  +pzBtn('pmBack',' pb-p','Обратно к игре',pzKB?'Клавиша Esc':'Продолжить с того же места','play')+pzBtn('pmSet','','Настройки','Графика и звук','set')
  +pzBtn('pmSave','','Сохранить','Записать прогресс сейчас','save')+pzBtn('pmHome',' pb-h','На главный экран','Прогресс сохранится','home')+'</div></div>';
  $('pmSave').querySelector('.pb-s').setAttribute('aria-live','polite');
  $('pmBack').onclick=()=>setPause(0);$('pmSet').onclick=()=>drawPause('set');$('pmSave').onclick=pzSave;$('pmHome').onclick=pzHome;$('pmBack').focus({preventScroll:true})}}
$('ps').addEventListener('keydown',e=>{const b=e.target&&e.target.closest&&e.target.closest('button');
 if(e.key==' '&&b){e.preventDefault();if(!e.repeat)b.click();return}
 if(e.key=='ArrowDown'||e.key=='ArrowUp'){const L=[...$('ps').querySelectorAll('button:not(:disabled)')],i=L.indexOf(document.activeElement);if(i<0)return;L[(i+(e.key=='ArrowDown'?1:L.length-1))%L.length].focus();e.preventDefault()}});
function setPause(v){v=!!v;if(v==!!paused||dead||$('s').style.pointerEvents!='none')return;paused=v;const o=$('ps');if(v){pb0=busy;busy=1;o.style.display='flex';drawPause('main')}else{o.style.display='none';busy=pb0}}
$('pb').addEventListener('touchstart',e=>{e.preventDefault();setPause(1)});$('pb').addEventListener('click',()=>setPause(1));
addEventListener('keydown',e=>{if(e.key=='Escape'||e.key=='p'||e.key=='P'){if(paused&&(pzV=='set'||pzV=='keys')&&e.key=='Escape'){drawPause(pzV=='keys'?'set':'main');return}setPause(!paused)}});
function greet(n){const B=Z[n].B;for(const c of CASH){const q=c.G.position;if(q.x>B[0]&&q.x<B[1]&&q.z>B[2]&&q.z<B[3]&&Math.abs(q.y-Z[n].y)<3){c.w=3.2;msg('Продавец: «Ооо, добро пожаловать в магазин! Что желаете купить?»',4200)}}}
function anim(dt){GT+=dt;for(const c of CASH){const G=c.G,u=G.userData,dx=P.x-G.position.x,dz=P.z-G.position.z,ok=zn!='out'&&Math.abs(P.y-G.position.y)<5&&Math.hypot(dx,dz)<9;let ty=c.ry0;if(ok){let e=Math.atan2(dx,dz)-c.ry0;e=Math.atan2(Math.sin(e),Math.cos(e));ty=c.ry0+Math.max(-1,Math.min(1,e))}
const e2=ty-G.rotation.y,k=Math.min(1,dt*6);G.rotation.y+=Math.atan2(Math.sin(e2),Math.cos(e2))*Math.min(1,dt*4);if(c.w>0)c.w-=dt;const w=c.w>0;
G.rotation.x=c.w>2.2?Math.sin((3.2-c.w)*Math.PI)*.15:0;u.t.scale.y=1+Math.sin(GT*2+G.position.x)*.012;
const A=u.AR[1],B=u.AR[-1];if(A){const tr=w?2.4+Math.sin(GT*11)*.3:.08;A.rotation.z+=(tr-A.rotation.z)*k}if(B)B.rotation.z+=(-.08+Math.sin(GT*1.5)*.02-B.rotation.z)*k}}
scat(new T.ConeGeometry(.08,.45,4),new T.MeshLambertMaterial({color:0xffffff}),6000,9,.2,[0x4f7a3a,0x5c8a40,0x3f6a2f,0x6a8f45]);
scat(new T.BoxGeometry(.28,.2,.22),new T.MeshLambertMaterial({color:0xffffff}),500,5.5,.1,[0x111111,0xdddddd,0x3a5a8a,0x8a5a2a,0x2a2a2a]);
Math.random=_R;

setInterval(save,6000);addEventListener('pagehide',save);document.addEventListener('visibilitychange',()=>document.hidden&&save());
/* ===== ДОПОЛНЕНИЕ: сидеть/лежать, день/ночь, ходьба, полиция, больница, картина ===== */
const SEATS={'Кровать':1,'Диван':1,'Кресло':1,'Стул':1};let SEAT=null,TOD=.25;
function sitOn(ht,n){const lie=n=='Кровать'||n=='Диван',b=ht.position;SEAT={x:P.x,z:P.z};busy=1;crouch=0;$('cb').textContent='Присесть';P.set(b.x,Z[zn].y+(lie?1.05:1.2),b.z);pitch=lie?.5:0;$('t').textContent='';msg((lie?'Ты лёг':'Ты сел')+'. «Действие» — встать',3500)}
function standUp(){const q=SEAT;SEAT=null;P.set(q.x,Z[zn].y+1.7,q.z);h=1.7;pitch=0;busy=0}

/* больница */
{const hr=room('hosp',-170,0,300,16,10,3.8,0xe8ecec,0xa8b8b8,'in');
ac(bx(1.2,2.2,.12,0x5a3a1e,-170,301.1,4.7),'Выйти на улицу',()=>tp('out',70,10,0));
[-174,-170,-166].forEach(x=>{const g=mkF('Кровать');g.position.set(x,300,-3.7);sc.add(g);g.updateMatrixWorld(true);const bb=new T.Box3().setFromObject(g);hr.R.push([bb.min.x,bb.max.x,bb.min.z,bb.max.z]);const ht=new T.Mesh(new T.BoxGeometry(1.5,.8,2.1),MB({}));ht.visible=false;ht.position.set(x,300.4,-3.7);sc.add(ht);ac(ht,'Кровать (лечь)',()=>sitOn(ht,'Кровать'))});
man(-166,300,1.8,0xe8e8f0,()=>msg('Медсестра: «Тебя привезли без сознания. Отдохни, потом можешь идти».',5000),Math.PI,1);
wl(bx(14,6,8,0xe6e6e6,70,3,16),rects);bx(14.3,.5,8.3,0x999999,70,6.2,16);
bx(2.6,.6,.1,0xcc2222,70,4.7,11.9);bx(.6,2.6,.1,0xcc2222,70,4.7,11.9);bx(5,1,.1,0,70,3.3,11.9,MB({map:tex('БОЛЬНИЦА','#eeeeee','#c22',256,64)}));
ac(bx(1.4,2.2,.15,0x9a2a2a,70,1.1,11.9),'Больница (войти)',()=>tp('hosp',-170,0,0))}
function revive(){const o=$('o');o.style.opacity=0;o.style.pointerEvents='none';o.innerHTML='';dead=0;an=null;wtm=-1;weld=null;$('w').textContent='';killNpc();window.SLD&&SLD.leave(1);SH.forEach(S=>S.objs&&S.objs.forEach(v=>v.visible=false));zn='hosp';env('in');P.set(-170,Z.hosp.y+1.05,-3.7);yaw=0;pitch=.6;h=1.7;SEAT={x:-170,z:-1.2};busy=1;hud();msg('Ты очнулся в больнице. Вещи потеряны, деньги поделены пополам. «Действие» — встать',6000)}
const _over=over;over=function(s){_over(s);const o=$('o'),b=o.querySelector('button');if(/арестов/.test(s))o.querySelector('h1').textContent='Арестован';else if(b)b.onclick=revive};
/* полицейский */
const cG=person({x:0,y:.1,z:6.5,c:0x1f3a6a,ry:Math.PI/2,f:0}),COP={G:cG,x:0,d:1,on:0,t:20};
{const m=new T.MeshPhongMaterial({color:0x14243f}),a=new T.Mesh(new T.CylinderGeometry(.14,.155,.1,12),m),b=new T.Mesh(new T.BoxGeometry(.2,.02,.12),m);a.position.set(0,1.9,0);b.position.set(0,1.83,.15);cG.add(a,b);cG.visible=false}
const _arr=arrive;arrive=function(d){const b=zn,px=P.x,pz=P.z;_arr(d);const sx=b=='out'?px:P.x,sz=b=='out'?pz:P.z;if((b=='out')!=(zn=='out')&&COP.on&&!dead&&Math.hypot(sx-COP.x,sz-cG.position.z)<30)setTimeout(()=>!dead&&over('Полицейский увидел, как ты лазишь в убежище, и арестовал тебя.'),700)};
/* день/ночь, ходьба жителей, патруль */
const cD=new T.Color(SKY),cN=new T.Color(0x070b18),cS=new T.Color(0xd8855a),cc=new T.Color(),gait=(G,s,t)=>{const u=G.userData,a=Math.sin(t*s)*.7;if(u.LG){u.LG[0].rotation.x=a;u.LG[1].rotation.x=-a}if(u.AR){if(u.AR[1])u.AR[1].rotation.x=a*.8;if(u.AR[-1])u.AR[-1].rotation.x=-a*.8}G.position.y=.1+Math.abs(Math.sin(t*s))*.04};
let LT=performance.now();(function tk(){requestAnimationFrame(tk);const n=performance.now(),dt=paused?0:Math.min((n-LT)/1e3,.1);LT=n;TOD=(TOD+dt/480)%1;
if(zn=='out'){const s=Math.sin(TOD*6.2832),day=Math.min(1,Math.max(0,s*1.6+.35)),dusk=1-Math.min(1,Math.abs(s)*4);cc.copy(cN).lerp(cD,day).lerp(cS,dusk*.45);sc.background.copy(cc);sc.fog.color.copy(cc);hemi.intensity=.14+.56*day;sun.intensity=.05+1.05*day;dome.material.color.setScalar(.1+.9*day)}
for(const w of WK)gait(w.G,w.s*5,n/1e3);
if(COP.on){COP.x+=COP.d*1.6*dt;cG.position.x=COP.x;gait(cG,8,n/1e3);if(Math.abs(COP.x)>168){COP.on=0;cG.visible=false;COP.t=40+Math.random()*60}}
else if((COP.t-=dt)<=0){COP.on=1;COP.d=Math.random()<.5?1:-1;COP.x=-COP.d*165;cG.position.set(COP.x,.1,Math.random()<.5?-6.5:6.5);cG.rotation.y=COP.d*Math.PI/2;cG.visible=true;if(zn=='out')msg('По улице ходит полицейский. Не лазь в убежище при нём!',4000)}})();
/* ===== ДОПОЛНЕНИЕ 2: ТЦ «Четверочка» ===== */
{const ML=room('mall',-60,80,300,90,80,9.6,0xd8d0c0,0xa8a090,'in'),sg=(t,bg,x,z,w)=>bx(w||12,1.2,.1,0,x,303.8,z,MB({map:tex(t,bg,'#ffffff',512,128)})),cn=(x,z,w,d)=>wl(bx(w,1,d,0x6a5a4a,x,300.5,z),ML.R),
sa=(x,z,n)=>{const g=mkF(n);g.position.set(x,300,z);sc.add(g);g.updateMatrixWorld(true);const bb=new T.Box3().setFromObject(g);ML.R.push([bb.min.x,bb.max.x,bb.min.z,bb.max.z]);if(SEATS[n]){const ht=new T.Mesh(new T.BoxGeometry(.6,.6,.6),MB({}));ht.visible=false;ht.position.set(x,300.4,z);sc.add(ht);ac(ht,n+' (сесть)',()=>sitOn(ht,n))}};
ac(bx(1.4,2.2,.12,0x5a3a1e,-60,301.1,119.7),'Выйти на улицу',()=>tp('out',-30,10,0));
sg('ЧЕТВЕРОЧКА','#d33',-80,40.4,14);[48,54,60].forEach(z=>{wl(bx(16,1.4,.8,0x6a5a4a,-80,300.7,z),ML.R);Object.keys(FP).forEach((n,j)=>itm(n,-87.2+j*2,301.4,z))});
[-86,-80,-74].forEach(x=>cn(x,70,2.4,1.1));man(-80,300,71.4,0x3a7a3a,()=>msg('Кассир: «Добро пожаловать в Четверочку! Продукты на полках — тапай, чтобы взять».',5000),Math.PI,1);
sg('АПТЕКА','#2a9a5a',-60,40.4,10);cn(-60,46,8,1);[0,1,2].forEach(j=>itm('Аптечка',-62+j*2,301.2,46,60));man(-60,300,44.6,0xe8e8f0,()=>msg('Фармацевт: «Аптечки по 60 грн — на прилавке».',4500),0,1);
sg('ОДЕЖДА','#2a5aaa',-42,40.4,10);[0x8a3a3a,0x3a5a8a,0x5a7a3a,0x7a6a2a].forEach((c,i)=>person({x:-46+i*2.4,y:0,z:44,c,ry:Math.PI*(i%2?.9:1.1),f:i%2}));
sg('ФУДКОРТ','#c86a10',-52,40.4,10);[[-64,56],[-56,56],[-64,64],[-56,64]].forEach(([x,z])=>{sa(x,z,'Стол');sa(x-1.4,z,'Стул');sa(x+1.4,z,'Стул')});
[-34,-34].forEach((x,i)=>sa(x,52+i*10,'Диван'));
man(-45,300,60,0x8a5a2a,()=>msg('Посетитель: «Тут можно присесть на диванах и стульях в фудкорте».',4000),0,0)}
/* вывеска и крылья ТЦ на улице */
wl(bx(8,5,8,0x3a7a3a,-43,2.5,16),rects);wl(bx(8,5,8,0x3a7a3a,-17,2.5,16),rects);bx(14.3,2.8,8.3,0x2a6a2a,-30,7.6,16);bx(13,1.8,.1,0,-30,7.7,11.8,MB({map:tex('ТЦ ЧЕТВЕРОЧКА','#1b6b2a','#ffffff',512,128)}));
const _tp=tp;tp=function(n,x,z,yw){return n=='chet'?_tp('mall',-60,116,0):_tp(n,x,z,yw)};
/* сохранение картины */
let LOADIMG=null;function setImg(g,u){new T.TextureLoader().load(u,t=>{const c=g.children[1],m=c.material;c.geometry.dispose();c.geometry=new T.BoxGeometry(1.05,.95,.02);m.map=t;m.color.set(0xffffff);m.needsUpdate=true})}
function pickImg(g,rec){const i=document.createElement('input');i.type='file';i.accept='image/png,image/jpeg';i.onchange=()=>{const f=i.files[0];if(!f)return;const im=new Image();im.onload=()=>{const k=Math.min(1,640/Math.max(im.width,im.height)),c=document.createElement('canvas');c.width=Math.max(1,im.width*k|0);c.height=Math.max(1,im.height*k|0);const x=c.getContext('2d');x.fillStyle='#fff';x.fillRect(0,0,c.width,c.height);x.drawImage(im,0,0,c.width,c.height);rec.img=c.toDataURL('image/jpeg',.82);setImg(g,rec.img);save();msg('Картина загружена и сохранена')};im.onerror=()=>msg('Не удалось открыть файл');im.src=URL.createObjectURL(f)};i.click()}

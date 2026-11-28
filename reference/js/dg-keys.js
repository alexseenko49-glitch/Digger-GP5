
(()=>{
/* ===== Переназначение клавиш: перехват нажатий до игры, замена на «стандартные» клавиши ===== */
const LS='digger_gp5_keys',tr=s=>window.DG_TR?DG_TR(s):s;
const A=[['fwd','Вперёд',0,['KeyW'],'w'],['back','Назад',0,['KeyS'],'s'],['left','Влево',0,['KeyA'],'a'],['right','Вправо',0,['KeyD'],'d'],
['run','Бег',0,['ShiftLeft','ShiftRight'],'Shift'],['jump','Прыжок',0,['Space'],' '],['crouch','Присесть',0,['KeyC'],'c'],
['use','Действие',1,['KeyE'],'e'],['bag','Рюкзак',1,['KeyI'],'i'],['shoot','Выстрел',1,['KeyF'],'f'],['thr','Бросить телефон',1,['KeyG'],'g'],['vid','Видео на телефоне',1,['KeyV'],'v'],
['tl','Поворот влево',2,['ArrowLeft'],'ArrowLeft'],['tr','Поворот вправо',2,['ArrowRight'],'ArrowRight'],['pause','Пауза',3,['KeyP'],'p']];
const GR=['Движение','Действия','Камера','Система'],DEF={},KEY={},NAME={};A.forEach(a=>{DEF[a[0]]=a[3];KEY[a[0]]=a[4];NAME[a[0]]=a[1]});
const OKC=/^(Key[A-Z]|Digit\d|Numpad.+|Space|Arrow(Up|Down|Left|Right)|Shift(Left|Right)|Backquote|Minus|Equal|Bracket(Left|Right)|Semicolon|Quote|Backslash|Comma|Period|Slash|IntlBackslash)$/;
const NM={Space:'Пробел',ShiftLeft:'Shift',ShiftRight:'Shift',ArrowUp:'↑',ArrowDown:'↓',ArrowLeft:'←',ArrowRight:'→',Backquote:'`',Minus:'-',Equal:'=',BracketLeft:'[',BracketRight:']',Semicolon:';',Quote:"'",Backslash:'\\',Comma:',',Period:'.',Slash:'/'};
let B={},R=new Map(),D=new Set(),act=0,LM=null,lis=null,guard=0;
try{const j=JSON.parse(localStorage.getItem(LS)||'{}');for(const k in j)if(DEF[k]&&typeof j[k]==='string'&&OKC.test(j[k])&&j[k]!==DEF[k][0])B[k]=j[k]}catch(e){}
const eff=id=>B[id]||DEF[id][0];
function rb(){R=new Map();D=new Set();for(const k in B){R.set(B[k],k);DEF[k].forEach(c=>{if(!/^Arrow/.test(c))D.add(c)})}act=R.size>0}
function save(){try{localStorage.setItem(LS,JSON.stringify(B))}catch(e){}}
function lab(c){const l=LM&&LM.get&&LM.get(c);if(l&&l.length===1)return l.toUpperCase();if(NM[c])return NM[c];if(/^Key./.test(c))return c.slice(3);if(/^Digit/.test(c))return c.slice(5);if(/^Numpad/.test(c))return 'Num '+c.slice(6);return c}
function put(id,c){if(c===DEF[id][0])delete B[id];else B[id]=c}
function set(id,c){const o=eff(id);let sw='';for(const a of A)if(a[0]!==id&&eff(a[0])===c){sw=a[0];put(sw,o);break}put(id,c);save();rb();return sw}
/* --- перехват --- */
const syn=new WeakSet(),dn=new Map(),hold=new Set();
const skip=e=>{const t=e.target,n=t&&t.nodeName;return n==='INPUT'||n==='TEXTAREA'||n==='SELECT'||!!(t&&t.isContentEditable)};
function send(t,e,k){const n=new KeyboardEvent(t,{key:k,code:k.length===1?(k===' '?'Space':'Key'+k.toUpperCase()):k,bubbles:true,cancelable:true,composed:true,repeat:!!e.repeat,shiftKey:k==='Shift'&&t==='keydown'});syn.add(n);(e.target&&e.target.dispatchEvent?e.target:document).dispatchEvent(n)}
function onKey(e){
 if(syn.has(e))return;const up=e.type==='keyup',c=e.code;
 if(lis&&!up){e.preventDefault();e.stopImmediatePropagation();hold.add(c);if(c==='Escape')lis('cancel');else if(c==='Backspace'||c==='Delete')lis('reset');else if(OKC.test(c))lis(c);return}
 if(up&&hold.has(c)){hold.delete(c);e.preventDefault();e.stopImmediatePropagation();return}
 if(up){if(!dn.has(c))return;const k=dn.get(c);dn.delete(c);e.stopImmediatePropagation();if(k)send('keyup',e,k);return}
 if(!act||e.ctrlKey||e.metaKey||e.altKey||skip(e))return;
 const id=R.get(c);let k=0;if(id)k=KEY[id];else if(!D.has(c))return;
 dn.set(c,k);e.stopImmediatePropagation();if(k)send('keydown',e,k)}
addEventListener('keydown',onKey,true);addEventListener('keyup',onKey,true);
addEventListener('blur',()=>{dn.clear();hold.clear()});
/* --- подписи клавиш в «Как играть» и на кнопках телефона --- */
function refresh(){document.querySelectorAll('kbd[data-kb]').forEach(k=>{k.textContent=lab(eff(k.dataset.kb))});
 for(const [s,id] of [['#phb button[data-a=t]','vid'],['#phb button[data-a=x]','thr']]){const b=document.querySelector(s);if(b)b.textContent=b.textContent.replace(/\([^)]*\)\s*$/,'('+lab(eff(id))+')')}}
try{navigator.keyboard&&navigator.keyboard.getLayoutMap&&navigator.keyboard.getLayoutMap().then(m=>{LM=m;refresh()}).catch(()=>0)}catch(e){}
document.addEventListener('DOMContentLoaded',refresh);addEventListener('load',refresh);
/* --- окно «Управление» --- */
const st=document.createElement('style');st.textContent='#ps[data-v=keys]{justify-content:center;align-items:center;padding:calc(env(safe-area-inset-top,0px) + 14px) 14px calc(env(safe-area-inset-bottom,0px) + 14px);background:rgba(5,4,3,.82)}'
+'#ps .kc{flex:none;min-width:46px;box-sizing:border-box;padding:7px 10px;text-align:center;border:1px solid rgba(255,255,255,.28);border-bottom-width:3px;border-radius:7px;background:rgba(255,255,255,.08);color:#fff;font:700 14px/1 Oswald,system-ui,sans-serif;letter-spacing:.08em;text-transform:uppercase}'
+'#ps .kb.mod .kc{border-color:#ffb04a;color:#ffd9a0}#ps .kb.on .kc{background:linear-gradient(#b86200,#8a4500);border-color:#ffb04a;color:#fff;animation:kbp 1s infinite}@keyframes kbp{50%{opacity:.55}}#ps .kb-i{min-height:2.7em;margin:10px 2px 0;color:#ffd9a0}';
document.head.appendChild(st);
const INFO='Нажми на действие, затем на новую клавишу. Esc — отмена, Backspace — по умолчанию.';
let root=null;
const info=t=>{const i=root&&root.querySelector('#kbInfo');if(i)i.textContent=tr(t)};
function paint(){if(!root)return;root.querySelectorAll('.kb').forEach(b=>{const id=b.dataset.id;b.classList.toggle('mod',!!B[id]);b.querySelector('.kc').textContent=lab(eff(id))})}
function cancel(){if(lis)lis('cancel')}
function listen(b){cancel();b.classList.add('on');b.querySelector('.kc').textContent='…';info('Нажми новую клавишу…');const id=b.dataset.id;
 lis=r=>{lis=null;guard=Date.now()+350;b.classList.remove('on');
  if(r==='cancel')info(INFO);else{const s=set(id,r==='reset'?DEF[id][0]:r);info(s?tr('Поменялись местами с')+' «'+tr(NAME[s])+'»':'Назначено')}
  paint();refresh()}}
window.DGK={
 row:()=>'<section><h3>Управление</h3><button class="sw" id="kbOpen"><span class="sw-x"><span class="sw-t">Переназначение клавиш</span><span class="sw-d">Свои клавиши для ходьбы, бега, прыжка и других действий</span></span><em class="sw-v">Настроить ›</em></button></section>',
 bind:f=>{const b=document.getElementById('kbOpen');if(b)b.onclick=f},
 refresh,cancel,
 draw:(o,back)=>{root=o;let h='<div class="sp" role="dialog" aria-modal="true" aria-labelledby="kbT"><div class="sp-h"><button class="sp-x" id="kbBack" aria-label="Назад"><svg viewBox="0 0 24 24" aria-hidden="true"><path d="M15 5l-7 7 7 7"/></svg></button><h2 id="kbT">Управление</h2></div><div class="sp-b"><div class="sw-d kb-i" id="kbInfo">'+INFO+'</div>';
  GR.forEach((g,i)=>{h+='<section><h3>'+g+'</h3>'+A.filter(a=>a[2]===i).map(a=>'<button class="sw kb" data-id="'+a[0]+'"><span class="sw-x"><span class="sw-t">'+a[1]+'</span></span><b class="kc"></b></button>').join('')+'</section>'});
  h+='<section><button class="sw" id="kbRs"><span class="sw-x"><span class="sw-t">Сбросить по умолчанию</span><span class="sw-d">Вернуть стандартные клавиши</span></span><em class="sw-v">Сброс</em></button></section></div></div>';
  o.innerHTML=h;paint();
  o.querySelectorAll('.kb').forEach(b=>b.onclick=()=>{if(Date.now()<guard)return;listen(b)});
  o.querySelector('#kbRs').onclick=()=>{cancel();B={};save();rb();paint();refresh();info('Клавиши сброшены')};
  const bk=o.querySelector('#kbBack');bk.onclick=()=>{cancel();root=null;back()};bk.focus({preventScroll:true})}};
rb();
/* --- геймпад (GamePad API): кнопки и стики посылают те же клавиши, что и клавиатура --- */
const GP_DZ=.3,GP_UDZ=.55,GP_REP1=420,GP_REP=160,GP_NX={up:'ArrowUp',down:'ArrowDown',left:'ArrowLeft',right:'ArrowRight'};
/* стандартная раскладка: 0 X, 1 O, 2 квадрат, 3 треугольник, 7 R2, 9 Options (☰). g — в игре, u — в меню (X = нажать, O = назад) */
const GP_BTN={0:{g:KEY.jump,u:'click'},1:{g:KEY.crouch,u:'Escape'},2:{g:KEY.use,u:KEY.use},3:{g:KEY.run},7:{g:KEY.bag,u:KEY.bag},9:{g:KEY.pause,u:KEY.pause}};
const gpSrc=new Map(),gpCnt=new Map(),gpPrev={};
let gpOn=0,gpDir=null,gpNext=0,gpShow=0,gpT=0;
const GP_PS=1.6;
const gpCss=document.createElement('style');gpCss.textContent='.gp-f{outline:3px solid #ffd9a0!important;outline-offset:3px!important;box-shadow:0 0 0 8px rgba(255,217,160,.28)!important}';document.head.appendChild(gpCss);
/* рамка-курсор нужна только при управлении с геймпада: мышь или клавиатура её убирают */
addEventListener('pointerdown',()=>{gpShow=0},true);
addEventListener('keydown',e=>{if(e.isTrusted)gpShow=0},true);
function gpRing(){const a=document.activeElement;document.querySelectorAll('.gp-f').forEach(x=>{if(x!==a||!gpShow)x.classList.remove('gp-f')});
 if(gpShow&&a&&a!==document.body&&a.classList)a.classList.add('gp-f')}
function gpFire(t,k){const c=k.length===1?(k===' '?'Space':'Key'+k.toUpperCase()):k==='Shift'?'ShiftLeft':k;
 const e=new KeyboardEvent(t,{key:k,code:c,bubbles:true,cancelable:true,composed:true,shiftKey:k==='Shift'&&t==='keydown'});
 syn.add(e);(document.activeElement||document.body).dispatchEvent(e)}
/* удержание клавиши из нескольких источников (кнопка, стик, крестовина): keydown при первом, keyup при последнем */
function gpHold(src,k){const o=gpSrc.get(src)||null;if(o===k)return;
 if(o){gpSrc.delete(src);const c=(gpCnt.get(o)||1)-1;if(c>0)gpCnt.set(o,c);else{gpCnt.delete(o);gpFire('keyup',o)}}
 if(k){gpSrc.set(src,k);const c=gpCnt.get(k)||0;gpCnt.set(k,c+1);if(!c)gpFire('keydown',k)}}
const gpVis=el=>{if(!el||el.hidden||el.inert)return false;const s=getComputedStyle(el);return s.display!=='none'&&s.visibility!=='hidden'&&s.pointerEvents!=='none'&&+s.opacity>.5};
/* видимое окно с кнопками (меню, пауза, настройки, инвентарь, диалог): пока оно открыто, геймпад управляет интерфейсом */
function gpUI(){const c=[...document.querySelectorAll('.ov,.chi,.chk,#st')];
 for(let i=c.length-1;i>=0;i--){if(!gpVis(c[i]))continue;
  const it=[...c[i].querySelectorAll('button:not([disabled]),[role=button],.chr,a[href]')].filter(x=>x.tabIndex>=0&&x.getClientRects().length);
  if(it.length)return {it}}
 return null}
function gpClick(u){const a=document.activeElement;if(u.it.includes(a))a.click();else{u.it[0].focus({preventScroll:true});u.it[0].click()}}
/* перемещение фокуса: сначала даём игре обработать стрелку (у вкладок и паузы свои обработчики), если фокус не сдвинулся — двигаем сами */
function gpNav(d){const b=document.activeElement;gpFire('keydown',GP_NX[d]);gpFire('keyup',GP_NX[d]);
 if(document.activeElement!==b)return;const u=gpUI();if(!u)return;
 const i=u.it.indexOf(b),n=i<0?0:(i+(d==='up'||d==='left'?-1:1)+u.it.length)%u.it.length;u.it[n].focus({preventScroll:true})}
function gpRelease(){for(const s of [...gpSrc.keys()])gpHold(s,null);gpDir=null}
function gpPad(){try{for(const p of navigator.getGamepads()||[])if(p&&p.connected)return p}catch(e){}return null}
function gpPoll(){requestAnimationFrame(gpPoll);
 const now=performance.now(),dt=Math.min((now-gpT)/1e3,.05);gpT=now;
 const pad=gpPad();if(!pad||document.hidden){if(gpOn){gpOn=0;gpRelease();for(const i in gpPrev)gpPrev[i]=false}gpShow=0;gpRing();return}
 gpOn=1;const bt=pad.buttons||[],ax=pad.axes||[],pr=i=>!!bt[i]&&(bt[i].pressed||bt[i].value>.5),
  u=gpUI(),lx=ax[0]||0,ly=ax[1]||0,rx=ax[2]||0,dU=pr(12),dD=pr(13),dL=pr(14),dR=pr(15),ry=ax[3]||0;
 if(bt.some(b=>b&&(b.pressed||b.value>.5))||ax.some(v=>Math.abs(v)>GP_UDZ))gpShow=1;
 for(const i in GP_BTN){const m=GP_BTN[i],p=pr(+i);
  if(p&&!gpPrev[i]){if(u){if(m.u==='click')gpClick(u);else if(m.u)gpHold('b'+i,m.u)}else if(m.g)gpHold('b'+i,m.g)}
  else if(!p&&gpPrev[i])gpHold('b'+i,null);
  gpPrev[i]=p}
 if(!u){ /* игра: левый стик и крестовина — движение, правый стик по X — камера */
  gpHold('mx',dL||lx<-GP_DZ?KEY.left:dR||lx>GP_DZ?KEY.right:null);
  gpHold('my',dU||ly<-GP_DZ?KEY.fwd:dD||ly>GP_DZ?KEY.back:null);
  gpHold('rx',rx<-GP_DZ?KEY.tl:rx>GP_DZ?KEY.tr:null);
  /* вертикальный взгляд: стик вверх = смотреть вверх (как перетаскивание пальцем вверх в игре) */
  if(Math.abs(ry)>GP_DZ){try{if(typeof pitch==='number')pitch=Math.max(-1.4,Math.min(1.4,pitch-ry*GP_PS*dt))}catch(e){}}
  gpDir=null;
 }else{ /* меню: левый стик или крестовина — перемещение по кнопкам */
  gpHold('mx',null);gpHold('my',null);gpHold('rx',null);
  const d=dU||ly<-GP_UDZ?'up':dD||ly>GP_UDZ?'down':dL||lx<-GP_UDZ?'left':dR||lx>GP_UDZ?'right':null,t=performance.now();
  if(d!==gpDir){gpDir=d;if(d){gpNav(d);gpNext=t+GP_REP1}}
  else if(d&&t>=gpNext){gpNav(d);gpNext=t+GP_REP}
  if(gpShow&&!u.it.includes(document.activeElement))u.it[0].focus({preventScroll:true});
 }
 gpRing()}
function gpToast(t){let d=document.getElementById('gpT');
 if(!d){d=document.createElement('div');d.id='gpT';d.style.cssText='position:fixed;left:50%;top:calc(env(safe-area-inset-top,0px) + 12px);transform:translateX(-50%);z-index:9999;padding:8px 14px;border-radius:8px;background:rgba(10,8,6,.88);color:#ffd9a0;font:600 14px system-ui,sans-serif;pointer-events:none;opacity:0;transition:opacity .4s';document.body.appendChild(d)}
 d.textContent=tr(t);d.style.opacity='1';clearTimeout(d._t);d._t=setTimeout(()=>d.style.opacity='0',2200)}
addEventListener('gamepadconnected',()=>gpToast('Геймпад подключён'));
addEventListener('gamepaddisconnected',()=>gpToast('Геймпад отключён'));
addEventListener('blur',gpRelease);
requestAnimationFrame(gpPoll);
})();

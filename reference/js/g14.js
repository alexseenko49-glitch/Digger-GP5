P.set(100,301.7,2.5);env('in');hud();applyG();requestAnimationFrame(loop);

/* ===== МЕНЮ: карта сверху на фоне, кнопки, автоматический полный экран ===== */
{
const S=$('s'),MN=$('mn'),isFS=()=>document.fullscreenElement||document.webkitFullscreenElement,
C=new T.Vector3(0,0,-4),
rain=sc.children.find(o=>o.isLineSegments&&o.material&&o.material.color&&o.material.color.getHex()==0xaabbcc),
fmt=n=>(Number(n)||0).toLocaleString((window.DG_LOC||'ru-RU')),pc=n=>Math.max(0,Math.min(100,Math.round(Number(n)||0)));
let mxC=null,on=1,hold=0,lastFS=-1e5,cur=null,from=null,auto=0;
try{auto=sessionStorage.getItem('dg_new');sessionStorage.removeItem('dg_new')}catch(e){}

/* --- полный экран: любая кнопка (и тап по меню) включает его, если он ещё не включён --- */
function autoFS(){if(isFS()||hold||performance.now()-lastFS<800)return;lastFS=performance.now();fsc(1)}
const tap=e=>{const b=e.target&&e.target.closest&&e.target.closest('button,.b,.it,.gb,#s');if(!b||b.id=='fs')return;if(b.closest('#s'))hold=0;autoFS()};
document.addEventListener('click',tap,true);document.addEventListener('touchend',tap,true);
const fch=()=>{if(isFS())hold=0;else if(started&&!on)hold=1};
document.addEventListener('fullscreenchange',fch);document.addEventListener('webkitfullscreenchange',fch);

/* --- вид на карту сверху: камера медленно кружит над городом --- */
function menuEnter(){on=1;document.body.classList.add('menu');zn='out';env('out')}
function menuExit(){on=0;document.body.classList.remove('menu');zn='ap';P.set(100,301.7,2.5);yaw=pitch=0;h=1.7;env('in')}
const _gm=gfx;
gfx=function(dt,t){
 if(on){const s=t*.001,a=s*.035,H=(104+Math.sin(s*.23)*5)*Math.min(1.9,Math.max(1,1.55/(innerWidth/innerHeight))),D=H*.42;
  P.set(C.x+Math.sin(a)*D,H,C.z+Math.cos(a)*D);yaw=a;mxC&&mxC(a);pitch=-1.18;cam.rotation.set(pitch,yaw,0)}
 _gm(dt,t);
 if(on){const ox=C.x-P.x,oz=C.z-P.z;sun.position.x+=ox;sun.position.z+=oz;sun.target.position.x+=ox;sun.target.position.z+=oz;sun.target.updateMatrixWorld();
  sc.fog.density=Math.min(sc.fog.density,.0022);if(rain)rain.visible=false}
};

/* --- старт игры --- */
function begin(){if(!on)return;window.AUD&&AUD.game();menuExit();if(SV)loadSave();started=1;S.style.opacity=0;S.style.pointerEvents='none';S.inert=true;
 $('m').style.opacity=0;busy=0;hud();autoFS();window.STORYGO&&STORYGO()}
function fresh(){try{localStorage.removeItem(KEY);sessionStorage.setItem('dg_new','1')}catch(e){}location.reload()}

/* --- окна --- */
function openP(id,btn){closeP(1);cur=$(id);from=btn||null;cur.hidden=false;MN.inert=true;if(id=='pSv')renderSaves();const x=cur.querySelector('.mp-x');x&&x.focus({preventScroll:true})}
function closeP(q){if(cur){cur.hidden=true;cur=null}MN.inert=false;if(!q&&from){from.focus({preventScroll:true})}}
S.addEventListener('click',e=>{if(e.target.closest('[data-close]')||e.target.classList.contains('mpw'))closeP()});
document.addEventListener('keydown',e=>{if(on&&cur&&e.key=='Escape')closeP()});
S.addEventListener('keydown',e=>{
 if(e.key==' '&&e.target.matches&&e.target.matches('button')){e.preventDefault();if(!e.repeat)e.target.click();return}
 if((e.key=='ArrowDown'||e.key=='ArrowUp')&&e.target.closest&&e.target.closest('.mn-b')){const L=[...S.querySelectorAll('.mn-b .mb')],i=Math.max(0,L.indexOf(document.activeElement));L[(i+(e.key=='ArrowDown'?1:L.length-1))%L.length].focus();e.preventDefault()}});

/* --- сохранения --- */
function renderSaves(ask){
 const b=$('pSvB');
 if(!SV){b.innerHTML='<div class="em"><div class="em-i">∅</div><h3>Сохранений пока нет</h3><p>Игра сохраняется сама каждые несколько секунд — как только начнёшь, здесь появится прогресс.</p><button class="bt bt-p" data-act="play">Начать игру</button></div>';return}
 let l=0,c=0,cap=10,used=0,furn=0,when='';
 try{l=SV.bag&&BAGS[SV.bag.l]?SV.bag.l:0;c=SV.bag?SV.bag.c|0:0;cap=Math.floor(BAGS[l][1]*[1,1,.75,.5][c]||BAGS[l][1]);used=(SV.inv||[]).filter(x=>!FUR[x[0]]).length;furn=(SV.PL||[]).length;
  if(SV.t)when=new Date(SV.t).toLocaleString((window.DG_LOC||'ru-RU'),{day:'numeric',month:'long',hour:'2-digit',minute:'2-digit'})}catch(e){}
 const bar=(n,v,g)=>'<div>'+n+'<u><i style="width:'+pc(v)+'%;background:'+g+'"></i></u><em>'+pc(v)+'%</em></div>';
 b.innerHTML='<div class="sv"><div class="sv-t"><b>Автосохранение</b><span>'+(when?'Сохранено: '+when:'Прогресс сохраняется сам')+'</span></div>'
 +'<div class="sv-g"><div><small>Деньги</small><strong>'+fmt(SV.money)+' грн</strong></div><div><small>Рюкзак</small><strong>'+BAGS[l][0]+'</strong></div>'
 +'<div><small>Вещей в рюкзаке</small><strong>'+used+' из '+cap+'</strong></div><div><small>Мебель дома</small><strong>'+furn+'</strong></div></div>'
 +'<div class="vt">'+bar('❤️ Здоровье',SV.hp,'linear-gradient(#ff6a5a,#b01818)')+bar('🍞 Сытость',SV.hg,'linear-gradient(#ffc04a,#c06a00)')+bar('💧 Жажда',SV.th,'linear-gradient(#6ac0ff,#1a5ad0)')+'</div>'
 +(ask?'<div class="cf"><p>Сохранение будет стёрто безвозвратно, а мир создан заново. Начать новую игру?</p><div class="ar"><button class="bt bt-d" data-act="new">Да, стереть</button><button class="bt" data-act="no">Отмена</button></div></div>'
      :'<div class="ar"><button class="bt bt-p" data-act="play">Продолжить</button><button class="bt bt-d" data-act="ask">Новая игра</button></div>')+'</div>';
 const f=b.querySelector(ask?'[data-act="no"]':'[data-act="play"]');f&&f.focus({preventScroll:true})}
$('pSvB').addEventListener('click',e=>{const a=e.target.closest('[data-act]');if(!a)return;const k=a.dataset.act;
 if(k=='play'){closeP(1);begin()}else if(k=='ask')renderSaves(1);else if(k=='no')renderSaves();else if(k=='new')fresh()});

/* --- кнопки меню и подписи --- */
$('mPlay').onclick=begin;$('mSaves').onclick=()=>openP('pSv',$('mSaves'));$('mHow').onclick=()=>openP('pHw',$('mHow'));
$('mPlayS').textContent=SV?'Продолжить · '+fmt(SV.money)+' грн':'Новая игра';
$('mSavesS').textContent=SV?'Автосохранение · '+fmt(SV.money)+' грн':'Пока пусто';

/* --- меню 2.0: личное дело, компас, советы, вкладки, язык, музыка, горячие клавиши --- */
try{
const Q=q=>S.querySelector(q);
{const l0=SV&&SV.bag&&BAGS[SV.bag.l]?SV.bag.l:0,D=SV||{money:100,hp:100,hg:100,th:100},
 w=SV&&SV.t?new Date(SV.t).toLocaleString((window.DG_LOC||'ru-RU'),{day:'numeric',month:'short',hour:'2-digit',minute:'2-digit'}):'',
 bar=(n,v,g)=>'<div>'+n+'<u><i style="width:'+pc(v)+'%;background:'+g+'"></i></u><em>'+pc(v)+'%</em></div>';
 $('mxDm').textContent=fmt(D.money)+' грн';$('mxDb').textContent=BAGS[l0][0];
 $('mxDs').textContent=SV?(w?'Сохранено: '+w:'Автосохранение'):'Первый выход';
 $('mxDv').innerHTML=bar('❤️ Здоровье',D.hp,'linear-gradient(#ff6a5a,#b01818)')+bar('🍞 Сытость',D.hg,'linear-gradient(#ffc04a,#c06a00)')+bar('💧 Жажда',D.th,'linear-gradient(#6ac0ff,#1a5ad0)')}
/* компас крутится вместе с камерой над городом */
{const R=$('mxR'),H=$('mxH'),N=window.DG_LANG=='ru'?'СВЮЗ':'NESW';let k='',lh=-1;
 for(let i=0;i<36;i++)k+='<path d="M0-44V'+(i%3?-40:-36)+'" transform="rotate('+i*10+')"/>';
 for(let i=0;i<4;i++)k+='<text transform="rotate('+i*90+') translate(0,-26)">'+N[i]+'</text>';
 R.innerHTML=k;
 mxC=a=>{R.setAttribute('transform','rotate('+(a*57.2958).toFixed(2)+')');const d=Math.round(((-a*57.2958)%360+360)%360);if(d!=lh){lh=d;H.textContent=d+'°'}}}
/* бегущие советы из «Как играть» */
{const L=[...document.querySelectorAll('#pHw .tp li')],T=$('mxTip');
 if(L.length&&T){let i=Math.random()*L.length|0;const put=()=>{T.textContent=L[i++%L.length].textContent;T.classList.add('on')};put();
  setInterval(()=>{if(!on||document.hidden)return;T.classList.remove('on');setTimeout(put,420)},9000)}}
/* «Как играть» — вкладки */
{const hb=Q('#pHw .mp-b'),se=[...hb.querySelectorAll(':scope>section')],tb=document.createElement('div');
 tb.className='mx-tabs';tb.setAttribute('role','tablist');
 const sel=i=>{se.forEach((x,j)=>x.hidden=j!=i);[...tb.children].forEach((b,j)=>{b.setAttribute('aria-selected',j==i);b.tabIndex=j==i?0:-1});hb.scrollTop=0};
 se.forEach((x,i)=>{const b=document.createElement('button');b.type='button';b.setAttribute('role','tab');b.textContent=x.querySelector('h3').textContent;b.onclick=()=>sel(i);tb.append(b)});
 tb.addEventListener('keydown',e=>{const d=e.key=='ArrowRight'?1:e.key=='ArrowLeft'?-1:0;if(!d)return;const n=tb.children,j=([...n].indexOf(document.activeElement)+d+n.length)%n.length;sel(j);n[j].focus();e.preventDefault()});
 hb.parentNode.insertBefore(tb,hb);sel(0);
 $('mHow').addEventListener('click',()=>sel(0))}
/* язык и музыка */
{Q('.mx-lg').querySelectorAll('button').forEach(b=>{const l=b.dataset.l;b.setAttribute('aria-pressed',l==window.DG_LANG);
  b.onclick=()=>{if(l==window.DG_LANG)return;DG_SETLANG(l);setTimeout(()=>location.reload(),120)}});
 const mu=$('mxMu'),on_=()=>window.AUD&&AUD.get('menu'),sy=()=>mu.setAttribute('aria-pressed',!!on_());sy();
 mu.onclick=()=>{if(!window.AUD)return;const v=on_()?0:1;AUD.set('menu',v);AUD.set('run',v);sy()}}
/* горячие клавиши 1 / 2 / 3 и Enter */
document.addEventListener('keydown',e=>{if(!on||cur||e.ctrlKey||e.metaKey||e.altKey)return;
 const k={1:'mPlay',2:'mSaves',3:'mHow'}[e.key];
 if(k){$(k).click();e.preventDefault()}else if(e.key=='Enter'&&document.activeElement==document.body)begin()});
}catch(e){console.warn('menu2',e)}
menuEnter();
if(matchMedia('(hover:hover) and (pointer:fine)').matches)$('mPlay').focus({preventScroll:true});
if(auto)begin();
}
/* ===== КРАСИВЫЙ ГОРОД: газоны, асфальт с разметкой, плитка, балконы, крыши, живая изгородь, силуэт города ===== */
(()=>{try{
let q=987654321;const r=()=>((q=Math.imul(q,1664525)+1013904223>>>0)/4294967296),
CV=(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c},
TX=(c,rep)=>{const t=new T.CanvasTexture(c);t.anisotropy=8;if(rep)t.wrapS=t.wrapT=T.RepeatWrapping;return t},
BXs=[];sc.traverse(o=>{if(o.isMesh&&o.geometry&&o.geometry.type=='BoxGeometry')BXs.push(o)});
const find=(w,h,d)=>BXs.filter(o=>{const p=o.geometry.parameters;return Math.abs(p.width-w)<.01&&Math.abs(p.height-h)<.01&&Math.abs(p.depth-d)<.01}),
topUV=o=>{const p=o.geometry.parameters,u=o.geometry.attributes.uv;for(let i=8;i<12;i++)u.setXY(i,u.getX(i)*3/p.width,u.getY(i)*3/p.depth);u.needsUpdate=true},
B=find(18,16,10);
/* --- газоны, дворы, дорожки, парковки --- */
{const g=find(400,.1,400)[0];if(g){const S=2048,k=S/400,c=CV(S,S),x=c.getContext('2d'),X=v=>(v+200)*k;
x.fillStyle='#5f7f3d';x.fillRect(0,0,S,S);
for(let i=0;i<900;i++){const px=r()*S,py=r()*S,rr=30+r()*110,gr=x.createRadialGradient(px,py,0,px,py,rr),col=['90,125,60','74,108,48','112,138,70','126,118,76'][r()*4|0];gr.addColorStop(0,'rgba('+col+',.38)');gr.addColorStop(1,'rgba('+col+',0)');x.fillStyle=gr;x.fillRect(px-rr,py-rr,2*rr,2*rr)}
for(let i=0;i<26000;i++){x.strokeStyle='hsla('+(80+r()*40|0)+','+(35+r()*25|0)+'%,'+(22+r()*30|0)+'%,.55)';x.lineWidth=1;const a=r()*S,b=r()*S;x.beginPath();x.moveTo(a,b);x.lineTo(a+r()*4-2,b-3-r()*5);x.stroke()}
const pv=(x0,x1,z0,z1,col)=>{const a=X(x0),b=X(z0),w=(x1-x0)*k,h=(z1-z0)*k,s=k*1.2;x.fillStyle=col;x.fillRect(a,b,w,h);x.strokeStyle='rgba(0,0,0,.16)';x.lineWidth=1;for(let u=0;u<=w;u+=s){x.beginPath();x.moveTo(a+u,b);x.lineTo(a+u,b+h);x.stroke()}for(let v=0;v<=h;v+=s){x.beginPath();x.moveTo(a,b+v);x.lineTo(a+w,b+v);x.stroke()}x.strokeStyle='rgba(70,70,64,.6)';x.lineWidth=3;x.strokeRect(a,b,w,h)},
park=(x0,x1,z0,z1)=>{const a=X(x0),b=X(z0),w=(x1-x0)*k,h=(z1-z0)*k;x.fillStyle='#46474b';x.fillRect(a,b,w,h);for(let i=0;i<4000;i++){x.fillStyle='rgba(255,255,255,'+r()*.07+')';x.fillRect(a+r()*w,b+r()*h,2,2)}x.fillStyle='rgba(235,235,225,.85)';for(let u=0;u<=w;u+=6.5*k)x.fillRect(a+u,b,3,h);x.fillRect(a,b,w,3);x.fillRect(a,b+h-3,w,3);x.strokeStyle='rgba(60,60,55,.7)';x.lineWidth=4;x.strokeRect(a-2,b-2,w+4,h+4)};
pv(-38,53,8,12.6,'#b4b0a4');park(-118,112,-19.2,-14.8);park(-66,62,28.8,33.2);
B.forEach(b=>{const bx0=b.position.x,bz=b.position.z;pv(bx0-9,bx0+9,bz+5,bz+10.6,'#aaa699');pv(bx0-1.4,bx0+1.4,bz+10.6,bz==-32?-8:bz+15,'#a39f93')});
const t=TX(c,0);const m=g.material;m.map=t;m.bumpMap=t;m.bumpScale=.5;m.color.set(0xffffff);m.needsUpdate=true;topUV(g)}}
/* --- дорога: асфальт, колеи, разметка, зебры, люки --- */
{const o=find(400,.1,9)[0];if(o){const W=4096,H=128,k=W/400,pz=H/9,c=CV(W,H),x=c.getContext('2d');
x.fillStyle='#3d3e42';x.fillRect(0,0,W,H);
for(let i=0;i<30000;i++){const v=60+r()*80|0;x.fillStyle='rgba('+v+','+v+','+(v+4)+','+(.15+r()*.3)+')';x.fillRect(r()*W,r()*H,1+r()*2,1+r()*2)}
x.fillStyle='rgba(0,0,0,.17)';for(const zc of[-2.25,2.25])x.fillRect(0,(zc+4.5)*pz-9,W,18);
for(let i=0;i<16;i++){x.fillStyle='rgba(20,20,22,'+(.18+r()*.15)+')';x.fillRect(r()*W,r()*(H-24),50+r()*60,10+r()*18)}
x.fillStyle='rgba(235,235,225,.9)';for(const zc of[-4.05,4.05])x.fillRect(0,(zc+4.5)*pz-1.5,W,3);
for(let m=-198;m<198;m+=9)x.fillRect((m+200)*k,4.5*pz-1.5,3*k,3);
for(const cx of[-76,-14,11,76])for(let j=0;j<5;j++)x.fillRect((cx-2.5+j*1+200)*k,.3*pz,.5*k,8.4*pz);
for(const[mx,mz]of[[-40,-1.6],[35,2.2],[90,-2]]){x.fillStyle='#2a2b2e';x.beginPath();x.arc((mx+200)*k,(mz+4.5)*pz,.45*k,0,7);x.fill();x.strokeStyle='#18191b';x.lineWidth=2;x.stroke()}
const t=TX(c,0),m=o.material;m.map=t;m.bumpMap=t;m.bumpScale=1;m.color.set(0xffffff);m.needsUpdate=true;topUV(o);find(2,.02,.2).forEach(d=>d.visible=false)}}
/* --- тротуары: плитка --- */
{const c=CV(256,256),x=c.getContext('2d');x.fillStyle='#7d7b74';x.fillRect(0,0,256,256);for(let i=0;i<6;i++)for(let j=0;j<6;j++){const v=150+r()*34|0;x.fillStyle='rgb('+v+','+(v-2)+','+(v-8)+')';x.fillRect(i*42.6+2,j*42.6+2,38.6,38.6)}
const t=TX(c,1);find(400,.12,3).forEach(o=>{const m=o.material;m.map=t;m.bumpMap=t;m.bumpScale=1.4;m.color.set(0xffffff);m.needsUpdate=true})}
/* --- дома: балконы, живая изгородь, крыши --- */
{const n=B.length,bal=new T.InstancedMesh(new T.BoxGeometry(2.8,.14,1),new T.MeshPhongMaterial({color:0xb9b3a5,shininess:8}),n*24),
rail=new T.InstancedMesh(new T.BoxGeometry(2.8,.95,.05),new T.MeshPhongMaterial({color:0x9ec3d8,transparent:true,opacity:.38,shininess:90}),n*24),
hed=new T.InstancedMesh(new T.IcosahedronGeometry(.6,1),new T.MeshPhongMaterial({color:0xffffff,shininess:4}),n*10),d=new T.Object3D(),col=new T.Color();let nb=0,nh=0;
B.forEach(b=>{const bx0=b.position.x,bz=b.position.z;
 for(const s of[-1,1])for(let j=1;j<4;j++)for(let i=0;i<4;i++){const px=bx0-6.75+i*4.5,py=4*j+1.25;d.rotation.set(0,0,0);d.scale.set(1,1,1);d.position.set(px,py,bz+s*5.5);d.updateMatrix();bal.setMatrixAt(nb,d.matrix);d.position.set(px,py+.55,bz+s*5.97);d.updateMatrix();rail.setMatrixAt(nb++,d.matrix)}
 for(const s of[-1,1]){for(let i=0;i<5;i++){d.position.set(bx0+s*(3.4+i*1.3),.45,bz+5.9);d.scale.set(1.15,.75,.9);d.updateMatrix();hed.setMatrixAt(nh,d.matrix);hed.setColorAt(nh++,col.setHSL(.27+r()*.06,.45,.22+r()*.1))}rects.push([Math.min(bx0+s*3,bx0+s*9),Math.max(bx0+s*3,bx0+s*9),bz+5.2,bz+6.6])}
 const g=new T.Group(),mk=(w,h,dd,c,x,y,z)=>{const o=new T.Mesh(new T.BoxGeometry(w,h,dd),new T.MeshPhongMaterial({color:c,shininess:6}));o.position.set(x,y,z);o.castShadow=o.receiveShadow=true;g.add(o)};
 mk(3.6,2.4,3,0x8d8a82,-5,17.7,0);mk(1.4,.9,1.2,0xb8bcc0,3,17.1,-2);mk(1.4,.9,1.2,0xb8bcc0,5.5,17.1,2);mk(.08,3.2,.08,0x444444,7,18.2,-3);g.position.set(bx0,0,bz);sc.add(g)});
bal.count=rail.count=nb;hed.count=nh;bal.castShadow=true;hed.castShadow=true;[bal,rail,hed].forEach(o=>{o.frustumCulled=false;sc.add(o)})}
/* --- горизонт: силуэт города и лесополоса по краю карты --- */
{const wc=CV(64,128),x=wc.getContext('2d');x.fillStyle='#8896a3';x.fillRect(0,0,64,128);for(let j=0;j<16;j++)for(let i=0;i<6;i++){x.fillStyle=r()<.14?'#f2d9a2':r()<.5?'#c3d3df':'#56687a';x.fillRect(i*10+3,j*8+2,6,5)}
const wt2=TX(wc,1),ms=[0xcfd6dc,0xdcd2c2,0xc2cad4].map(c=>new T.MeshLambertMaterial({map:wt2,color:c}));
for(let i=0;i<64;i++){const e=i%4,t=(Math.floor(i/4)/15)*2-1,ds=214+r()*30,w=14+r()*20,h=26+r()*60,dd=14+r()*16,p=[[t*215,-ds],[t*215,ds],[-ds,t*215],[ds,t*215]][e],g=new T.BoxGeometry(w,h,dd),u=g.attributes.uv;
 for(let n=0;n<u.count;n++)u.setXY(n,u.getX(n)*w/12,u.getY(n)*h/48);const o=new T.Mesh(g,ms[i%3]);o.position.set(p[0],h/2,p[1]);sc.add(o)}
const fo=new T.InstancedMesh(new T.IcosahedronGeometry(1,1),new T.MeshPhongMaterial({color:0xffffff,shininess:2}),240),d=new T.Object3D(),c=new T.Color();
for(let i=0;i<240;i++){const e=i%4,t=r()*2-1,o=192+r()*10,p=[[t*204,-o],[t*204,o],[-o,t*204],[o,t*204]][e],s=2.4+r()*2.6;d.position.set(p[0],s*.9,p[1]);d.scale.set(s,s*1.15,s);d.updateMatrix();fo.setMatrixAt(i,d.matrix);fo.setColorAt(i,c.setHSL(.26+r()*.07,.45,.17+r()*.1))}
fo.frustumCulled=false;sc.add(fo)}
}catch(e){console.warn('city',e)}})();

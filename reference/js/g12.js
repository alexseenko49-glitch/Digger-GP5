/* ===== ДОПОЛНЕНИЕ 10: RTX, день — солнце бликует на металле в руках и слепит глаза ===== */
try{const gc=document.createElement('canvas'),gx=gc.getContext('2d'),RC=new T.Raycaster(),SD=new T.Vector3(),LC=new T.Vector3(),VE=new T.Vector3(),HV=new T.Vector3(),NV=new T.Vector3(),AP=new T.Vector3(),CP=new T.Vector3(),QI=new T.Quaternion(),PI=Math.PI,
OC=sc.children.filter(o=>o.isMesh&&o.visible&&o.geometry.type=='BoxGeometry'&&o.geometry.parameters.height>=6&&o.geometry.parameters.width>=14),
CF=(()=>{const o={'Гаечный ключ':[1,[[0,0,-.17],[0,0,-.02],[0,0,.14],[0,0,.06]]],'Молоток':[.9,[[0,.17,0],[0,.05,0],[0,-.12,0],[.05,.17,0]]],'Лом':[.8,[[0,.27,0],[0,0,0],[0,-.25,0],[0,.13,0]]],'Фонарик':[.7,[[0,0,-.1],[0,0,0],[0,0,.1],[0,0,.05]]],'Фильтр':[.7,[[0,.06,0],[0,.04,.03],[0,.04,-.03],[0,.05,0]]],'Счётчик радиации':[.8,[[0,.04,.022],[-.04,.08,.022],[.04,.08,.022],[0,-.06,.022]]]},mk=[[-.06,.035,.12],[.06,.035,.12],[0,-.07,.13],[0,.02,.14]];Object.keys(PR).forEach(n=>o[n]=[.95,mk]);return o})(),
FN=[[0,1,0],[.5,.86,0],[-.5,.86,0],[0,.6,.8]],
flare=(x,y,g,t)=>{const W=gc.width,H=gc.height,r=Math.min(W,H);gx.clearRect(0,0,W,H);
 let q=gx.createRadialGradient(x,y,0,x,y,r*.9);q.addColorStop(0,'rgba(255,248,225,'+g*.5+')');q.addColorStop(.4,'rgba(255,235,190,'+g*.1+')');q.addColorStop(1,'rgba(255,230,180,0)');gx.fillStyle=q;gx.fillRect(0,0,W,H);
 q=gx.createRadialGradient(x,y,0,x,y,r*.16*(.6+g));q.addColorStop(0,'rgba(255,255,255,'+Math.min(1,g*1.5)+')');q.addColorStop(.3,'rgba(255,240,200,'+g*.6+')');q.addColorStop(1,'rgba(255,210,140,0)');gx.fillStyle=q;gx.fillRect(x-r,y-r,r*2,r*2);
 gx.save();gx.translate(x,y);[[0,1],[PI/2,.7],[PI/4,.4],[-PI/4,.4]].forEach(([a,l])=>{gx.save();gx.rotate(a+t*.0002);const L=r*.8*l*g;q=gx.createLinearGradient(-L,0,L,0);q.addColorStop(0,'rgba(255,225,160,0)');q.addColorStop(.5,'rgba(255,255,255,'+Math.min(1,g*1.2)+')');q.addColorStop(1,'rgba(255,225,160,0)');gx.fillStyle=q;gx.fillRect(-L,-1.6,L*2,3.2);gx.restore()});gx.restore();
 [[.6,.05,'255,190,110'],[1.15,.08,'110,190,255'],[1.8,.035,'255,150,200']].forEach(([k,s,c])=>{const px=x+(W/2-x)*k,py=y+(H/2-y)*k,rr=r*s*(.5+g);q=gx.createRadialGradient(px,py,rr*.2,px,py,rr);q.addColorStop(0,'rgba('+c+',0)');q.addColorStop(.7,'rgba('+c+','+g*.18+')');q.addColorStop(1,'rgba('+c+',0)');gx.fillStyle=q;gx.beginPath();gx.arc(px,py,rr,0,7);gx.fill()})};
gc.style.cssText='position:fixed;inset:0;width:100%;height:100%;pointer-events:none;mix-blend-mode:screen;opacity:0';gc.width=innerWidth>>1;gc.height=innerHeight>>1;R.domElement.after(gc);
let gs=0,ls=1,lt=1,fr=0,drawn=0;const _g10=gfx;
gfx=function(dt,t){_g10(dt,t);try{
const a=TOD*6.2832,s=Math.sin(a),cf=hn&&CF[hn],on=GS.rtx&&zn=='out'&&!worn&&cf&&s>.08;let g=0,bi=0;
if(gc.width!=innerWidth>>1){gc.width=innerWidth>>1;gc.height=innerHeight>>1}
if(on){SD.set(Math.cos(a)*.85,Math.max(.25,s),.5).normalize();
 if(fr++%5==0){cam.getWorldPosition(CP);RC.set(CP,SD);RC.far=250;lt=RC.intersectObjects(OC,false).length?0:1}
 ls+=(lt-ls)*Math.min(1,dt*6);
 LC.copy(SD).applyQuaternion(QI.copy(cam.quaternion).invert());VE.copy(hand.position).negate().normalize();HV.copy(LC).add(VE).normalize();
 let best=0;FN.forEach((f,i)=>{NV.set(f[0],f[1],f[2]).normalize().applyQuaternion(hand.quaternion);if(NV.dot(LC)>0&&NV.dot(VE)>0){const d=Math.max(0,NV.dot(HV)),q=Math.pow(d,11)+.35*Math.pow(d,4);if(q>best){best=q;bi=i}}});
 g=Math.min(1,best)*cf[0]*ls*Math.max(0,1-Math.max(0,(sc.fog.density-.0063)/.011)*5)*Math.min(1,s*3)}
gs+=(g-gs)*Math.min(1,dt*(g>gs?16:6));
hand.traverse(o=>{if(o.isMesh&&o.material&&o.material.color){const m=o.material;if(gs>.002||m.userData.bo){const c0=m.userData.c0||(m.userData.c0=m.color.clone());if(c0.r<c0.b*1.25+.04)m.color.copy(c0).multiplyScalar(1+gs*3.6);m.userData.bo=gs>.002}}});
if(gs>.01&&cf){const an=cf[1][bi];AP.set(an[0],an[1],an[2]);hand.localToWorld(AP);AP.project(cam);flare((AP.x*.5+.5)*gc.width,(-AP.y*.5+.5)*gc.height,Math.min(1,gs*(.9+.1*Math.sin(t*.03))),t);
 cf[1].forEach((q,i)=>{if(i==bi)return;AP.set(q[0],q[1],q[2]);hand.localToWorld(AP);AP.project(cam);const x=(AP.x*.5+.5)*gc.width,y=(-AP.y*.5+.5)*gc.height,k=gs*(.55+.45*Math.sin(t*.011+i*2.1)),L=gc.height*.09*k;if(k<.05)return;gx.save();gx.translate(x,y);const q2=gx.createRadialGradient(0,0,0,0,0,L);q2.addColorStop(0,'rgba(255,255,240,'+k+')');q2.addColorStop(1,'rgba(255,230,170,0)');gx.fillStyle=q2;gx.fillRect(-L,-L,L*2,L*2);gx.fillStyle='rgba(255,255,255,'+k*.9+')';gx.fillRect(-L*1.6,-.8,L*3.2,1.6);gx.fillRect(-.8,-L*1.6,1.6,L*3.2);gx.restore()});drawn=1;gc.style.opacity=1}
else if(drawn){gx.clearRect(0,0,gc.width,gc.height);drawn=0;gc.style.opacity=0}}catch(e){}}}catch(e){console.error('RTX10',e)}
/* ===== ДОПОЛНЕНИЕ 11: RTX — новые модели противогазов (рука, магазин, стена убежища) ===== */
try{const PI=Math.PI,EN=new T.CanvasTexture(dome.material.map.image),RFM=[],NM=['ГП-5','ГП-7','ПДФ-6','ДП-6М','ГП-9','ПМК-3','РПГ-67'],
GR=(()=>{const c=document.createElement('canvas');c.width=c.height=128;const x=c.getContext('2d');x.fillStyle='#888';x.fillRect(0,0,128,128);for(let i=0;i<2600;i++){x.fillStyle='rgba('+(i%2?'255,255,255':'0,0,0')+',.18)';x.fillRect(Math.random()*128,Math.random()*128,1+Math.random()*2,1)}const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.repeat.set(3,3);return t})();
EN.mapping=T.EquirectangularReflectionMapping;
const pm=(o,k)=>{const m=new T.MeshPhongMaterial(o);m.envMap=EN;m.combine=T.AddOperation;m.reflectivity=0;RFM.push([m,k]);return m};
const rm=n=>{const[c,f,g]=MC[n],V=NM.indexOf(n),G=new T.Group(),ex=V==1?1.3:1,
RB=pm({color:c,shininess:70,specular:0x777777,bumpMap:GR,bumpScale:.8},.35),MT=pm({color:g,shininess:160,specular:0xffffff},1.1),FT=pm({color:f,shininess:60,specular:0x555555},.5),BK=pm({color:0x161616,shininess:25,specular:0x333333},.15),ST=pm({color:0xc8a020,shininess:60,specular:0x666666},.4),GL=pm({color:0x1d4048,transparent:true,opacity:.6,shininess:220,specular:0xffffff},1.6),
a=(ge,m,x,y,z,o)=>{o=o||{};o.rx&&ge.rotateX(o.rx);o.ry&&ge.rotateY(o.ry);o.rz&&ge.rotateZ(o.rz);o.k&&ge.scale(o.k[0],o.k[1],o.k[2]);const q=new T.Mesh(ge,m);q.position.set(x,y,z);(o.p||G).add(q);return q},
cy=(r,h,s)=>new T.CylinderGeometry(r,r,h,s||32),sp=r=>new T.SphereGeometry(r,36,28),tr=(r,t,s,ar)=>new T.TorusGeometry(r,t,14,s||40,ar),
can=(x,y,z,rx,rz)=>{const P=new T.Group(),o={p:P};P.position.set(x,y,z);P.rotation.set(rx||0,0,rz||0);G.add(P);a(cy(.085,.17),FT,0,0,0,o);a(cy(.092,.02),MT,0,.09,0,o);a(cy(.092,.02),MT,0,-.09,0,o);for(const q of[-.045,-.015,.015])a(cy(.0875,.008),BK,0,q,0,o);a(cy(.0868,.022),ST,0,.055,0,o);a(cy(.035,.05,20),MT,0,.125,0,o);a(tr(.035,.007,20),BK,0,.125,0,{p:P,rx:PI/2})};
if(V==6){a(sp(.14),RB,0,0,.05,{k:[1.15,.85,.75]});for(const s of[-1,1]){a(cy(.06,.05),MT,s*.12,-.02,.14,{rx:PI/2});a(cy(.045,.03,24),FT,s*.12,-.02,.17,{rx:PI/2});a(tr(.062,.006,28),BK,s*.12,-.02,.166)}a(cy(.03,.03,16),BK,0,-.09,.15,{rx:PI/2});a(tr(.15,.009,40,PI),BK,0,0,0,{rx:-PI/2,k:[1,1,.8]});G.userData.k11=1;return G}
a(sp(.2),RB,0,0,0,{k:[1,1.12,.8]});a(sp(.112),RB,0,-.13,.07,{k:[1,.8,.95]});a(sp(.05),RB,0,.02,.158,{k:[1.4,.8,.7]});
for(const y of[.1,-.02,-.12])a(tr(.207,.011,48,PI),BK,0,y,0,{rx:-PI/2,k:[1,1,.82]});
for(const s of[-1,1])a(new T.BoxGeometry(.028,.02,.012),MT,s*.2,.1,0);
if(V==4){a(sp(.17),GL,0,.05,.13,{k:[1.05,.55,.45]});a(tr(.17,.012,48),MT,0,.05,.14,{k:[1.05,.55,1]})}
else for(const s of[-1,1]){const x=s*.085*(V==1?1.05:1);a(tr(.064,.014,36),RB,x,.05,.148,{k:[ex,1,1]});a(tr(.056,.011,36),MT,x,.05,.164,{k:[ex,1,1]});a(tr(.0705,.005,36),MT,x,.05,.141,{k:[ex,1,1]});a(sp(.056),GL,x,.05,.152,{k:[ex,1,.32]});a(new T.CircleGeometry(.011,12),new T.MeshBasicMaterial({color:0xffffff,transparent:true,opacity:.7}),x-s*.02*ex,.075,.178)}
if(V!=2){a(cy(.05,.04),MT,0,-.105,.168,{rx:PI/2});a(tr(.05,.008,24),BK,0,-.105,.19);for(const r of[.015,.03])a(tr(r,.003,20),BK,0,-.105,.192);a(cy(.03,.05,20),MT,0,-.19,.13)}
if(V==0||V==5){const mi=V==5?-1:1,cv=new T.CatmullRomCurve3([[0,-.2,.13],[.04,-.27,.16],[.02,-.32,.13],[-.025,-.35,.1]].map(p=>new T.Vector3(p[0]*mi,p[1],p[2])));a(new T.TubeGeometry(cv,40,.02,12),BK,0,0,0);cv.getPoints(16).forEach(q=>a(sp(.0265),BK,q.x,q.y,q.z));can(-.13*mi,-.42,.1,0,-mi)}
else if(V==1){a(cy(.04,.07,20),MT,-.19,-.1,.07,{rz:PI/2});can(-.29,-.1,.07,0,-PI/2)}
else if(V==4){a(cy(.04,.07,20),MT,.19,-.1,.07,{rz:PI/2});can(.29,-.1,.07,0,PI/2)}
else{can(0,-.2,.27,-PI/2,0);if(V==3){a(cy(.035,.2,20),FT,.13,-.2,.26,{rx:PI/2});a(cy(.037,.02,20),BK,.13,-.2,.3,{rx:PI/2})}}
if(V==2)G.scale.setScalar(.88);G.userData.k11=1;return G};
const KH={},kit=n=>KH[n]||(KH[n]=rm(n));const CR=window.CRM=window.CRM||[];
const _g11=gfx;
gfx=function(dt,t){_g11(dt,t);try{
const r=GS.rtx?1:0,s=Math.sin(TOD*6.2832),day=Math.min(1,Math.max(0,s*1.6+.35)),rf=r?(zn=='out'?.15+.7*day:.18):0;
RFM.forEach(([m,k])=>m.reflectivity=rf*k);
let nb=0;
CR.forEach(e=>{if(r&&!e[1]&&nb++<4){e[1]=rm(e[2]);e[0].add(e[1])}if(e[1]&&e[3]!==r){e[3]=r;e[1].visible=!!r;e[0].children.forEach(c=>{if(c!==e[1])c.visible=!r})}});
const G0=hand.children.find(x=>x.userData.hm);
if(G0){const tw=G0.userData.tw||(r&&(G0.userData.tw=kit(G0.userData.hm)));if(tw){if(tw.parent!==G0)G0.add(tw);tw.visible=!!r;G0.children.forEach(c=>{if(c!==tw)c.visible=!r})}}}catch(e){}}}catch(e){console.error('RTX11',e)}
/* ===== ДОПОЛНЕНИЕ 12: Четверочка — больше товаров, 2 этаж, эскалаторы; декор: просто (обычный) / максимум (RTX) ===== */
try{const ML=Z.mall,Y=300,U=4.8,UP=Y+U,ZT=88,ZB=104,UX=-70,DX=-50,ES=1.5,PI=Math.PI,G0=ML.R.slice(),RG=[],RU=[],LG=new T.Group(),FG=new T.Group(),PL=[],FOOD=Object.keys(FP),
GEAR=[['Фонарик',40],['Фильтр',30],['Аптечка',60],['Гаечный ключ',10],['Лом',120],['Компас ГО',70],['Химсвет',25],['Налобник',90],['Молоток',35]],
PC=[0xd33a2a,0xf0c030,0x3a8a4a,0x3a6ad0,0xeeeeee,0xd8742a,0x8a4a9a,0x4ac0c0];
sc.add(LG,FG);FG.visible=false;
const MP=(c,o)=>new T.MeshPhongMaterial(Object.assign({color:c},o||{})),
EN2=(()=>{const c=document.createElement('canvas');c.width=256;c.height=128;const x=c.getContext('2d'),g=x.createLinearGradient(0,0,0,128);g.addColorStop(0,'#fff6e0');g.addColorStop(.45,'#cfc6b4');g.addColorStop(1,'#6a655c');x.fillStyle=g;x.fillRect(0,0,256,128);x.fillStyle='#fff';for(let i=0;i<8;i++)x.fillRect(i*32+6,14,20,10);const t=new T.CanvasTexture(c);t.mapping=T.EquirectangularReflectionMapping;return t})(),
RM2=(c,o,k)=>{const m=MP(c,o);m.envMap=EN2;m.combine=T.AddOperation;m.reflectivity=k||.3;return m},
ad=(G,ge,m,x,y,z)=>{const q=new T.Mesh(ge,m);q.position.set(x,y,z);G.add(q);return q},
BG=(w,h,d)=>new T.BoxGeometry(w,h,d),
inst=(G,ge,m,A)=>{const q=new T.InstancedMesh(ge,m,A.length),M4=new T.Matrix4(),C=new T.Color();A.forEach((a,i)=>{M4.makeScale(a[3],a[4],a[5]).setPosition(a[0],a[1],a[2]);q.setMatrixAt(i,M4);q.setColorAt(i,C.setHex(a[6]))});q.instanceMatrix.needsUpdate=true;if(q.instanceColor)q.instanceColor.needsUpdate=true;q.frustumCulled=false;G.add(q);return q},
sgn=(t,bg,w,h,x,y,z,ry)=>{const q=ad(FG,new T.PlaneGeometry(w,h),new T.MeshBasicMaterial({map:tex(t,bg,'#fff',256,64),side:T.DoubleSide}),x,y,z);q.rotation.y=ry||0},
/* стеллаж-гондола: ax=0 вдоль z (fx=x), ax=1 вдоль x (fx=z); товары на верху — можно купить; в RTX — ряды товаров по бокам */
gd=(ax,fx,t0,t1,Yb,items,RR,nm,k0)=>{const L=t1-t0,tc=(t0+t1)/2,b=bx(ax?L:.8,1.2,ax?.8:L,0x6a5a4a,ax?tc:fx,Yb+.6,ax?fx:tc);wl(b,RR);
 for(let t=t0+1.2,i=k0||0;t<t1;t+=3,i++){const a=items[i%items.length],ar=Array.isArray(a);itm(ar?a[0]:a,ax?t:fx,Yb+1.2,ax?fx:t,ar?a[1]:undefined)}
 const A=[];for(let q=0;q<3;q++)for(let t=t0+.3;t<t1-.2;t+=.22)for(const sd of[-1,1]){const c=PC[(_R()*8)|0],o=fx+sd*.46,y=Yb+.25+q*.3;A.push(ax?[t,y,o,.16,.22,.1,c]:[o,y,t,.1,.22,.16,c])}
 inst(FG,BG(1,1,1),MP(0xffffff,{shininess:70}),A);ad(FG,BG(ax?L:.06,.04,ax?.06:L),MB({color:0xfff3d0}),ax?tc:fx,Yb+1.9,ax?fx:tc);
 sgn(nm,'#c8202a',2.6,.6,ax?t0+1.5:fx,Yb+2.5,ax?fx:t0+1.5,ax?0:PI/2)},
pil=(x,z)=>{wl(bx(1.2,9.6,1.2,0xbdb6a6,x,Y+4.8,z),RG);ad(FG,BG(1.5,.3,1.5),RM2(0x888888,{shininess:150},.6),x,Y+.15,z);ad(FG,BG(1.3,.2,1.3),MB({color:0xfff3d0}),x,Y+4.2,z)},
plant=(G,x,y,z,r)=>{if(r){ad(G,new T.CylinderGeometry(.3,.22,.5,16),RM2(0x6a3a2a,{shininess:80},.3),x,y+.25,z);for(let i=0;i<7;i++){const a=i*.9;ad(G,new T.SphereGeometry(.22,10,8),MP(0x2a7a3a,{shininess:40}),x+Math.cos(a)*.2,y+.8+(i%3)*.18,z+Math.sin(a)*.2)}}else ad(G,new T.SphereGeometry(.45,8,6),MP(0x2f7a3a),x,y+.7,z)},
cart=(G,x,z,r)=>{if(r){ad(G,BG(.6,.4,.9),MP(0xaaaaaa,{wireframe:true}),x,.85,z);ad(G,BG(.6,.04,.9),MP(0x888888),x,.45,z);ad(G,BG(.6,.04,.04),MP(0xc82a2a),x,1.1,z+.5);for(const a of[-1,1])for(const b of[-1,1])ad(G,new T.CylinderGeometry(.05,.05,.04,10),MP(0x222222),x+a*.25,.1,z+b*.4).rotation.z=PI/2}else ad(G,BG(.6,.7,.9),MP(0x9a9a9a),x,.45,z)};
/* --- здание: стартовые размеры комнаты уже увеличены (90×80, два этажа) --- */
bx(90,.4,48,0x9a9486,-60,UP-.2,64);
{const rd=(x,z,t)=>{const w=bx(2.4,1,.1,0,x,Y+2.7+(t?U:0),z,MB({map:tex(t||'ВВЕРХ ▲','#2a5aaa','#fff',256,64)}))};rd(UX,ZB+.8);bx(2.4,1,.1,0,DX,Y+2.7,ZB+.8,MB({map:tex('ВНИЗ ▼','#2a5aaa','#fff',256,64)}));}
/* --- эскалаторы: лента идёт сама, ты едешь автоматически --- */
const stM=()=>{const c=document.createElement('canvas');c.width=64;c.height=256;const x=c.getContext('2d');x.fillStyle='#9aa';x.fillRect(0,0,64,256);for(let i=0;i<16;i++){x.fillStyle=i%2?'#667':'#aab';x.fillRect(0,i*16,64,12);x.fillStyle='#222';x.fillRect(0,i*16+12,64,4)}const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.repeat.set(1,3);return t},stU=stM(),stD=stM(),
L2=Math.hypot(ZB-ZT,U),esc=(x,tx)=>{const g=new T.Group();g.position.set(x,Y+U/2,(ZT+ZB)/2);g.rotation.x=Math.atan(U/(ZB-ZT));sc.add(g);
 ad(g,BG(1.4,.16,L2),MP(0xffffff,{map:tx,shininess:60}),0,-.08,0);ad(g,BG(1.9,.5,L2),MP(0x55585c),0,-.42,0);
 for(const sd of[-1,1]){ad(g,BG(.12,1,L2),MP(0x666a70),sd*.85,.5,0);ad(g,BG(.14,.08,L2),MP(0x111111),sd*.85,1.05,0);
}return g};
esc(UX,stU);esc(DX,stD);
/* стеклянные панели эскалатора и перила атриума в RTX */
{for(const x of[UX,DX]){const g=new T.Group();g.position.set(x,Y+U/2,(ZT+ZB)/2);g.rotation.x=Math.atan(U/(ZB-ZT));FG.add(g);for(const sd of[-1,1]){ad(g,BG(.03,.9,L2),RM2(0x99ccdd,{transparent:true,opacity:.35,shininess:200},.9),sd*.85,.55,0);ad(g,BG(.04,.04,L2),MB({color:0x66ffcc}),sd*.7,-.2,0)}}
 for(const [a,b] of[[-105,DX-1.1],[DX+1.1,-15]]){const w=b-a,c=(a+b)/2;ad(LG,BG(w,1.1,.12),MP(0x555555),c,UP+.55,ZT+.9);ad(FG,BG(w,1,.04),RM2(0x99ccdd,{transparent:true,opacity:.3,shininess:200},.9),c,UP+.6,ZT+.9);ad(FG,BG(w,.06,.08),RM2(0xcccccc,{shininess:200},.8),c,UP+1.12,ZT+.9)}}
/* --- ГРАНИЦЫ уровней --- */
RG.push([UX-1.5,UX-1.1,ZT,ZB],[UX+1.1,UX+1.5,ZT,ZB],[UX-1.5,UX+1.5,ZT-2,ZT-.1],[DX-1.5,DX+1.5,ZT+.2,ZB-1.6]);
RU.push([-105,DX-1.1,ZT+.9,125],[DX+1.1,-15,ZT+.9,125]);
/* --- НИЗ: больше товаров и декора --- */
[-102,-98,-94].forEach((x,i)=>gd(0,x,46,84,Y,FOOD,RG,['ОВОЩИ И ХЛЕБ','БАКАЛЕЯ','НАПИТКИ'][i],i*3));
[-26,-22].forEach((x,i)=>gd(0,x,46,84,Y,FOOD,RG,['КУЛИНАРИЯ','СНЕКИ'][i],i*2+1));
[[-102,-80],[-40,-18]].forEach(([a,b],i)=>[108,112].forEach((z,j)=>gd(1,z,a,b,Y,FOOD,RG,['СЛАДОСТИ','КОНСЕРВЫ','МОЛОЧНОЕ','ВОДА'][i*2+j],i+j)));
for(let z=46;z<84;z+=3.2){const f=bx(1.1,2.2,2.8,0xe6eef2,-16.6,Y+1.1,z+1.4);wl(f,RG);ad(FG,BG(.04,1.9,2.5),MB({color:0xdff6ff}),-17.2,Y+1.15,z+1.4);ad(FG,BG(.05,.05,2.6),MB({color:0x66ccff}),-17.2,Y+2.15,z+1.4)}
[[-100,94],[-100,112],[-80,94],[-80,112],[-40,94],[-40,112],[-20,94],[-20,112]].forEach(([x,z])=>pil(x,z));
for(let i=0;i<6;i++){cart(LG,-94+i*.9,116,0);cart(FG,-94+i*.9,116,1)}
for(let i=0;i<6;i++){cart(LG,-26+i*.9,116,0);cart(FG,-26+i*.9,116,1)}
[[-90,100],[-30,100],[-90,86],[-30,86],[-66,92],[-54,92]].forEach(([x,z])=>{plant(LG,x,Y,z,0);plant(FG,x,Y,z,1)});
for(let i=0;i<3;i++)bx(.1,3.4,2.2,0,-104.7,Y+2.6,50+i*12,MB({map:tex(['СКИДКИ −30%','ХИТ НЕДЕЛИ','НОВИНКА'][i],['#d33','#e8a010','#2a8a4a'][i],'#fff',256,128)}));
/* --- ВТОРОЙ ЭТАЖ --- */
gd(0,-100,44,84,UP,GEAR,RU,'ТУРИЗМ И ГО');gd(0,-96,44,84,UP,FOOD,RU,'ПЕРЕКУС',2);
[-26,-22].forEach((x,i)=>gd(0,x,44,84,UP,GEAR,RU,['ИНСТРУМЕНТ','ГО И ВЫЖИВАНИЕ'][i],i*4));
{const cf=bx(1.2,1.2,16,0x7a4a2a,-30,UP+.6,64);wl(cf,RU);['Чипсы','Шоколад','Лимонад','Вода','Хлеб'].forEach((n,i)=>itm(n,-30,UP+1.2,58+i*3));
 man(-28.6,UP,64,0xc86a10,()=>msg('Бариста: «Перекус и вода — на прилавке. Приятных покупок!»',4000),-PI/2,1);
 [[-46,56],[-46,64],[-46,72],[-58,56],[-58,72]].forEach(([x,z])=>{const t=mkF('Стол');t.position.set(x,UP,z);sc.add(t);RU.push([x-.9,x+.9,z-.9,z+.9]);const a=mkF('Стул');a.position.set(x-1.3,UP,z);sc.add(a);const b=mkF('Стул');b.position.set(x+1.3,UP,z);sc.add(b)})}
for(let i=0;i<4;i++){bx(2.4,1.4,.12,0,-90+i*5,UP+2,40.3,MB({map:tex('📺 ЭЛЕКТРОНИКА','#10202a','#8fd0ff',256,128)}));ad(FG,BG(2.6,.06,.06),MB({color:0x8fd0ff}),-90+i*5,UP+1.25,40.4)}
[0x8a3a3a,0x3a5a8a,0x5a7a3a,0x7a6a2a,0x6a3a7a].forEach((c,i)=>person({x:-80+i*6,y:UP,z:72,c,ry:Math.PI*(i%2?.8:1.2),f:i%2}));
sgn('ЭТАЖ 2 · ТУРИЗМ, ГО, КАФЕ','#1b6b2a',9,.9,-60,UP+3.7,44.2);
/* --- свет, пол, лампы (RTX) --- */
{const A=[];for(let x=-96;x<=-24;x+=12){for(let z=46;z<=82;z+=9){A.push([x,UP-.45,z,1.4,1,1.4,0xfff3d0]);A.push([x,Y+9.5,z,1.4,1,1.4,0xfff3d0])}for(let z=92;z<=116;z+=8)A.push([x,Y+9.5,z,1.4,1,1.4,0xfff3d0])}
 const q=inst(FG,new T.PlaneGeometry(1,1).rotateX(PI/2),new T.MeshBasicMaterial({color:0xffffff}),A);
 const fl=(()=>{const c=document.createElement('canvas');c.width=c.height=128;const x=c.getContext('2d');x.fillStyle='#e8e4da';x.fillRect(0,0,128,128);x.fillStyle='#b8b2a4';x.fillRect(0,0,64,64);x.fillRect(64,64,64,64);x.fillStyle='#8a857a';x.fillRect(0,63,128,2);x.fillRect(63,0,2,128);const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.anisotropy=8;return t})();
 for(const [w,d,cz,y,rx,rz] of[[90,80,80,Y+.04],[90,48,64,UP+.04]]){const t=fl.clone();t.needsUpdate=true;t.repeat.set(w/2,d/2);const p=ad(FG,new T.PlaneGeometry(w,d),RM2(0xffffff,{map:t,shininess:140},.28),-60,y,cz);p.rotation.x=-PI/2}
 [[-80,UP-1.2,60],[-40,UP-1.2,60],[-60,Y+7,104],[-60,UP+3,64]].forEach(([x,y,z])=>{const l=new T.PointLight(0xfff0d8,.55,38);l.position.set(x,y,z);l.visible=false;sc.add(l);PL.push(l)})}
/* --- уровни, эскалатор, переключение лайт/RTX --- */
let lv=0;const sR=()=>{ML.R.length=0;ML.R.push(...(lv?RU:G0.concat(RG)))};sR();
ML.hf=(z,x)=>(Math.abs(x-UX)<1.05||Math.abs(x-DX)<1.05)&&z>ZT&&z<ZB?U*(ZB-z)/(ZB-ZT):lv&&z<=ZT?U:0;
const _g12=gfx;gfx=function(dt,t){_g12(dt,t);try{const m=zn=='mall',r=GS.rtx?1:0;LG.visible=m&&!r;FG.visible=m&&!!r;PL.forEach(l=>l.visible=m&&!!r);
 if(!m){if(lv){lv=0;sR()}return}
 const iu=Math.abs(P.x-UX)<.75,id=Math.abs(P.x-DX)<.75,k=ES*3/L2*dt;stU.offset.y-=k;stD.offset.y+=k;
 if(!lv&&iu&&P.z<ZB&&P.z>ZT+.2)P.z-=ES*dt;if(!lv&&iu&&P.z<=ZT+.2){lv=1;sR()}
 if(lv&&id&&P.z>ZT+.3&&P.z<ZB-.8)P.z+=ES*dt;if(lv&&id&&P.z>=ZB-.8){lv=0;sR()}}catch(e){}}}catch(e){console.error('RTX12',e)}

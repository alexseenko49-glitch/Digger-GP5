/* ===== состояние вещей, рюкзак, сохранения ===== */
const TRK=n=>PR[n]||['Гаечный ключ','Фонарик','Лом','Молоток','Налобник'].includes(n),CL=(n,c)=>(PR[n]||n=='Рюкзак'?['Целый','Почти целый','Порвано','Сломано']:['Целый','Почти целый','Ржавый','Сломан'])[c],
 cond=n=>{const i=inv.indexOf(n);return i<0?0:inv.c[i]},RP=(n,c)=>Math.round((PR[n]?PR[n]*.25:15)*c),BAGS=[['Карманы',10,0],['Школьный рюкзак',16,120],['Походный рюкзак',24,350],['Рюкзак диггера',36,900]];
let bag={l:0,c:0},started=0,jy=0,jv=0,RN=0,MV=0,MVs=0,RM=1,FW=0,wfT=40,wfS=0;
const cap=()=>Math.floor(BAGS[bag.l][1]*[1,1,.75,.5][bag.c]),used=()=>inv.filter(x=>!FUR[x]).length,full=()=>used()>=cap()&&(msg('Рюкзак полон: '+used()+'/'+cap()+'. Побольше — у продавца в БТА'),1),FWV=new T.Vector3(),PL=[],KF=[['Хлеб',0],['Консервы',0],['Вода',0]],WK=[];
function wear(n,p){const i=inv.indexOf(n);if(i<0||inv.c[i]>2||Math.random()>p)return;inv.c[i]++;msg(n+': состояние — '+CL(n,inv.c[i]),3500)}
function shopMenu(){panel('БТА: рюкзаки и ремонт',()=>[...BAGS.map((b,l)=>({n:b[0],e:'🎒',l,a:0,s:b[2]+' грн'})).filter(x=>x.l>bag.l),...Array.from(inv,(n,i)=>({n,i,e:FE[n]||'🔧',a:1,s:'ремонт '+RP(n,inv.c[i])+' грн · '+CL(n,inv.c[i])})).filter(x=>TRK(x.n)&&inv.c[x.i]>0),...(bag.c?[{n:'Рюкзак: '+BAGS[bag.l][0],e:'🎒',a:2,s:'ремонт '+bag.c*40+' грн · '+CL('Рюкзак',bag.c)}]:[])],x=>{const p=x.a==0?BAGS[x.l][2]:x.a==1?RP(x.n,inv.c[x.i]):bag.c*40;if(money<p)return msg('Не хватает денег: '+p+' грн');money-=p;if(x.a==0){bag={l:x.l,c:0};msg('Куплен: '+x.n)}else if(x.a==1){inv.c[x.i]=0;msg('Починено: '+x.n)}else{bag.c=0;msg('Рюкзак зашит')}hud()})}
function fridge(st){panel('🧊 Холодильник ('+st.length+'/16)',()=>[...st.map((q,i)=>({n:q[0],e:FE[q[0]]||'🔧',s:'🧊 взять',a:0,i})),...Array.from(inv,(n,i)=>({n,i,e:FE[n]||'🔧',s:'положить',a:1})).filter(x=>!FUR[x.n])],x=>{if(x.a){if(st.length>=16)return msg('Холодильник полон');st.push([x.n,inv.c[x.i]]);inv.splice(x.i,1)}else{if(full())return;const q=st.splice(x.i,1)[0];inv.push(q[0]);inv.c[inv.length-1]=q[1]}})}
function save(){if(dead||!started)return;try{localStorage.setItem(KEY,JSON.stringify({seed:SEED,t:Date.now(),money,inv:Array.from(inv,(n,i)=>[n,inv.c[i]]),bag,hp,hg,th,PL,KF,am:window.AMMO|0,story:window.STORY}))}catch(e){}}
function loadSave(){money=SV.money;inv.length=0;inv.c.length=0;SV.inv.forEach(([n,c])=>{inv.push(n);inv.c[inv.length-1]=c});bag=SV.bag||bag;window.AMMO=SV.am|0;hp=SV.hp;hg=SV.hg;th=SV.th;KF.length=0;SV.KF.forEach(q=>KF.push(q));(SV.PL||[]).forEach(r=>{LOADIMG=r.img||null;placeAt(r.n,r.x,r.z,r.a,r.st,1);LOADIMG=null})}
function penalty(){inv.length=0;inv.c.length=0;money>>=1;hp=hg=th=100;worn=0;window.AMMO=0;save()}
function jmp(){if(busy||paused||jy||crouch||(window.CHT&&CHT.fly))return;jv=5.4;jy=.001}
function trun(){RN=!RN;$('rn').textContent=RN?'Идти':'Бег';$('rn').style.background=RN?'#d27000aa':''}
function wfKill(){if(!wfS)return;sc.remove(wfS.m);if(wfS.g)sc.remove(wfS.g);if(wfS.rc){const R2=Z[wfS.zn].R,i=R2.indexOf(wfS.rc);if(i>=0)R2.splice(i,1)}wfS=0}
function wfall(dt){if(zn[0]!='s'||zn=='sw'||dead)return wfKill();const q=Z[zn];
 if(!wfS){if(busy||(wfT-=dt)>0)return;wfT=20;if(Math.random()>.07)return;
  for(let k=0;k<30;k++){const a=Math.random()*6.28,r=Math.random()*3,x=P.x+Math.cos(a)*r,z=P.z+Math.sin(a)*r;if(blk(x,z))continue;const m=new T.Mesh(new T.PlaneGeometry(1.4,2.2),MB({color:0xff2200,transparent:true,opacity:.45}));m.rotation.x=-Math.PI/2;m.position.set(x,q.y+.05,z);sc.add(m);wfS={x,z,t:1.8,m,zn};msg('Над головой жутко заскрипело… Беги!',2200);break}return}
 const S=wfS;if(S.rc){if((S.d-=dt)<=0)wfKill();return}if((S.t-=dt)>0)return;
 if(!S.g){S.g=mkF('Шкаф');S.g.position.set(S.x,q.y+3.9,S.z+1.05);sc.add(S.g);S.vy=0}
 S.vy+=14*dt;S.g.position.y-=S.vy*dt;S.g.rotation.x=-Math.min(1,(q.y+3.9-S.g.position.y)/3.6)*Math.PI/2;
 if(S.g.position.y<=q.y+.28){S.g.position.y=q.y+.28;S.g.rotation.x=-Math.PI/2;if(Math.abs(P.x-S.x)<.9&&Math.abs(P.z-S.z)<1.35)return over('Со стены сорвался шкаф и придавил тебя.');S.rc=[S.x-.6,S.x+.6,S.z-1.05,S.z+1.05];q.R.push(S.rc);S.d=18;msg('Шкаф рухнул совсем рядом. Повезло!')}}
/* ===== графика: небо, деревья, фонари, машины ===== */
const sk=document.createElement('canvas');sk.width=512;sk.height=256;{const x=sk.getContext('2d'),g=x.createLinearGradient(0,0,0,256);g.addColorStop(0,'#3f6fa8');g.addColorStop(.42,'#8fb2d2');g.addColorStop(.5,'#d8dcd8');g.addColorStop(.58,'#cbbfa8');g.addColorStop(1,'#8a8070');x.fillStyle=g;x.fillRect(0,0,512,256);
for(let i=0;i<26;i++){const cx=Math.random()*512,cy=40+Math.random()*80;for(let k=0;k<7;k++){const px=cx+(Math.random()-.5)*70,py=cy+(Math.random()-.5)*14,r=18+Math.random()*26;for(const o of[-512,0,512]){const rg=x.createRadialGradient(px+o,py,0,px+o,py,r);rg.addColorStop(0,'rgba(255,255,255,.35)');rg.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=rg;x.fillRect(px+o-r,py-r,2*r,2*r)}}}}
const dome=new T.Mesh(new T.SphereGeometry(250,24,12),new T.MeshBasicMaterial({map:new T.CanvasTexture(sk),side:T.BackSide,fog:false,depthWrite:false}));dome.renderOrder=-1;sc.add(dome);
bx(400,.16,.5,0x9a9a9a,0,.08,-4.75);bx(400,.16,.5,0x9a9a9a,0,.08,4.75);
function tree(x,z,s){const g=new T.Group(),tr=new T.Mesh(new T.CylinderGeometry(.16*s,.26*s,3*s,8),M(0x4a3626));tr.position.y=1.5*s;g.add(tr);
 for(let i=0;i<6;i++){const l=new T.Mesh(new T.IcosahedronGeometry((1.3+Math.random()*.7)*s,2),M([0x3f6b2e,0x4d7a34,0x35602a][i%3]));l.position.set((Math.random()-.5)*2.2*s,(3.2+Math.random()*1.8)*s,(Math.random()-.5)*2.2*s);l.scale.y=.85;g.add(l)}
 g.position.set(x,0,z);g.rotation.y=Math.random()*6;sc.add(g);rects.push([x-.35,x+.35,z-.35,z+.35])}
for(let x=-156;x<=156;x+=24){tree(x,-9.6,.9+Math.random()*.4);if([0,22,-30,46].every(d=>Math.abs(x+12-d)>8))tree(x+12,9.6,.9+Math.random()*.4)}
for(let x=-141;x<=150;x+=24)[-1,1].forEach(q=>{const z=q*8.3;bx(.18,6,.18,0x2d3036,x,3,z);bx(.14,.14,1.6,0x2d3036,x,6,z-q*.8);bx(.5,.16,.3,0,x,5.9,z-q*1.6,MB({color:0xfff0c0}));rects.push([x-.2,x+.2,z-.2,z+.2])});
const GL=new T.MeshPhongMaterial({color:0x1a2530,shininess:90,specular:0xaaaaaa});
[[-132,-2.8,0x7a2a2a],[-88,2.8,0x2a4a7a],[-52,-2.8,0xcfcfcf],[-14,2.8,0x25282c],[34,-2.8,0x9a8a2a],[72,2.8,0x3a6a4a],[118,-2.8,0x6a2a6a]].forEach(([x,z,c])=>{
 const pm=new T.MeshPhongMaterial({color:c,shininess:70,specular:0x999999}),g=new T.Group(),a=(w,h,d,px,py,pz,m)=>{const o=new T.Mesh(new T.BoxGeometry(w,h,d),m);o.position.set(px,py,pz);o.castShadow=o.receiveShadow=true;g.add(o)};
 a(4.3,.75,1.8,0,.65,0,pm);a(2.3,.62,1.6,-.2,1.3,0,GL);a(2.1,.06,1.5,-.2,1.64,0,pm);
 [[-1.4,-.85],[1.4,-.85],[-1.4,.85],[1.4,.85]].forEach(([wx,wz])=>{const w=new T.Mesh(new T.CylinderGeometry(.36,.36,.25,14),M(0x111111));w.rotation.x=Math.PI/2;w.position.set(wx,.36,wz);w.castShadow=true;g.add(w)});
 g.position.set(x,0,z);sc.add(g);rects.push([x-2.2,x+2.2,z-1,z+1])});

/* ===== интерьеры ===== */
function door(cx,y,hint,to,x,z){ac(bx(1.2,2.2,.12,0x5a3a1e,cx,y+1.1,4.7),hint,()=>tp('out',x,z,0))}
room('bta',0,0,300,14,10,3.5,0x8a9aa8,0x555555,'in');bx(12,1.6,.8,0x6a5a4a,0,300.8,-4);
[['Гаечный ключ',10],['Фонарик',40],['Фильтр',30],['Аптечка',60],['Лом',120],['Компас ГО',70],['Химсвет',25],['Налобник',90]].forEach(([n,p],i)=>itm(n,-5.6+i*1.6,301.6,-4,p));
door(0,300,'Выйти на улицу',0,0,10);wl(bx(2.4,1,.8,0x6a4a2a,5,300.5,-1.4),Z.bta.R);man(5,300,-2.4,0x2a5a8a,()=>shopMenu());
room('lam',40,0,300,14,10,3.5,0x9a7a8a,0x4a4a4a,'in');
ac(bx(5,1,1.2,0x6a4a2a,40,300.5,-1.5),'Прилавок: продать противогазы',()=>panel('Продать противогаз',()=>Array.from(inv,(n,i)=>({n,i,s:Math.round(PR[n]*[1,.75,.45,.15][inv.c[i]])+' грн · '+CL(n,inv.c[i])})).filter(x=>PR[x.n]),x=>sell(x.n,x.i)));
man(40,300,-2.6,0x7a4a6a,0,0,1);
Object.keys(PR).forEach((n,i)=>{const g=mask3(n);g.scale.setScalar(1.3);g.position.set(36+i*1.25,302,-4.2);sc.add(g);(window.CRM=window.CRM||[]).push([g,null,n])});bx(8.6,.12,.9,0x6a4a2a,40,301.5,-4.2);
door(40,300,'Выйти на улицу',0,22,10);
const ch=room('chet',-60,0,300,20,16,3.8,0x9ab89a,0x666666,'in');bx(18,1.6,.8,0x6a5a4a,-60,300.8,-7);
Object.keys(FP).forEach((n,i)=>itm(n,-67.2+i*2,301.6,-7));
[-64,-56].forEach((rx,k)=>{wl(bx(8,1.4,.8,0x6a5a4a,rx,300.7,-1),ch.R);for(let j=0;j<4;j++){const n=Object.keys(FP)[k*4+j];itm(n,rx-3+j*2,301.4,-1)}});
wl(bx(3,1,1,0x6a4a2a,-54,300.5,3.5),ch.R);man(-54,300,4.7,0x3a7a3a,()=>msg('Продавец: «Добро пожаловать в Четверочку! Еда и вода на полках — тапай, чтобы взять».',5000),Math.PI,1);
ac(bx(1.2,2.2,.12,0x5a3a1e,-60,301.1,7.7),'Выйти на улицу',()=>tp('out',-30,10,0));
/* ===== магазин мебели ===== */
{const mr=room('meb',-110,0,300,18,10,3.8,0xb8a080,0x5a4a3a,'in');door(-110,300,'Выйти на улицу',0,46,10);
 Object.keys(FUR).forEach((n,i)=>{const g=mkF(n);g.position.set(-116.6+(i%5)*3.5,300,[-3.4,-.2,2.8][i/5|0]);sc.add(g);g.updateMatrixWorld(true);if(n!='Ковёр'){const bb=new T.Box3().setFromObject(g);mr.R.push([bb.min.x,bb.max.x,bb.min.z,bb.max.z])}});
 const cn=bx(3,1,1.1,0x6a4a2a,-104,300.5,2.4);wl(cn,mr.R);
 ac(cn,'Каталог мебели (тапни)',()=>panel('Каталог мебели',()=>Object.keys(FUR).map(n=>({n,e:FUR[n][1],s:FUR[n][0]+' грн'})),x=>buyF(x.n)));
 itm('Молоток',-104.8,301,2.4,40);
 man(-104,300,3.7,0x8a5a2a,()=>msg('Продавец: «Мебель — в каталоге на прилавке. Без молотка дома её не поставишь, он тоже тут, 40 грн».',6000),Math.PI,1)}
const ap=Z.ap={B:[70,106,-14,5],R:[],y:300,k:'in',cx:100};
{const RR=ap.R,fl2=(x0,x1,z0,z1,c,m)=>bx(x1-x0,.2,z1-z0,c,(x0+x1)/2,299.9,(z0+z1)/2,m),
ck=(a,b,rx,rz)=>{const k=document.createElement('canvas');k.width=k.height=64;const x=k.getContext('2d');x.fillStyle=a;x.fillRect(0,0,64,64);x.fillStyle=b;x.fillRect(0,0,32,32);x.fillRect(32,32,32,32);const t=new T.CanvasTexture(k);t.wrapS=t.wrapT=T.RepeatWrapping;t.repeat.set(rx,rz);t.anisotropy=8;return new T.MeshPhongMaterial({map:t,shininess:55,specular:0x333333})},
wh=(z,x0,x1,gp,col)=>{const m=M(col);let a=x0;(gp||[]).concat([[x1+9,0]]).forEach(([g,w])=>{const b=Math.min(g-w/2,x1);if(b>a)wl(bx(b-a,3.4,.4,0,(a+b)/2,301.7,z,m),RR);if(w)bx(w,1.1,.4,0,g,302.85,z,m);a=g+w/2})},
wv=(x,z0,z1,gp,col)=>{const m=M(col);let a=z0;(gp||[]).concat([[z1+9,0]]).forEach(([g,w])=>{const b=Math.min(g-w/2,z1);if(b>a)wl(bx(.4,3.4,b-a,0,x,301.7,(a+b)/2,m),RR);if(w)bx(.4,1.1,w,0,x,302.85,g,m);a=g+w/2})},
fu=(w,h,d,c,x,z,y0)=>{const o=bx(w,h,d,c,x,300+(y0||0)+h/2,z);wl(o,RR);return o},
dc=(w,h,d,c,x,y,z,m)=>bx(w,h,d,c,x,300+y,z,m),
cyl=(r,h,c,x,y,z)=>{const o=new T.Mesh(new T.CylinderGeometry(r,r,h,16),M(c));o.position.set(x,y,z);sc.add(o)},
BK=[0xa03030,0x2a5a8a,0x3a7a3a,0xc8a030,0x6a3a7a],
books=(x,z0,n)=>{for(let r=0;r<3;r++){dc(.5,.05,n*.26+.1,0x3a2412,x-.2,.3+r*.7,z0+n*.13);for(let k=0;k<n;k++)dc(.3,.34+(k*7%3)*.04,.18,BK[(k+r)%5],x,.5+r*.7,z0+k*.26)}},
WT=(()=>{const k=document.createElement('canvas');k.width=k.height=128;const x=k.getContext('2d'),g=x.createLinearGradient(0,0,0,128);g.addColorStop(0,'#6fa6e0');g.addColorStop(1,'#e4eef6');x.fillStyle=g;x.fillRect(0,0,128,128);x.fillStyle='#8a94a0';[[8,86,22,42],[34,70,26,58],[66,92,20,36],[90,76,30,52]].forEach(([a,b,w,h])=>x.fillRect(a,b,w,h));x.fillStyle='rgba(255,255,255,.7)';x.fillRect(20,20,40,10);x.fillRect(70,34,36,8);x.strokeStyle='#f4f1ea';x.lineWidth=10;x.strokeRect(0,0,128,128);x.lineWidth=6;x.beginPath();x.moveTo(64,0);x.lineTo(64,128);x.moveTo(0,64);x.lineTo(128,64);x.stroke();return new T.CanvasTexture(k)})(),
win=(x,zf,w,h)=>{const d=zf>0?-1:1;dc(w+.2,h+.2,.03,0xf0eee8,x,1.6,zf+d*.015);dc(w,h,.05,0,x,1.6,zf+d*.04,MB({map:WT}));[-1,1].forEach(q=>dc(.4,h+.3,.06,0xb04a4a,x+q*(w/2+.3),1.55,zf+d*.07))};
fl2(94,106,-5,5,0x7a4a2a);fl2(82,94,-5,5,0,ck('#e8e0cc','#7a9aa8',8,7));fl2(94,106,-14,-5,0x6a5a48);fl2(82,94,-14,-5,0,ck('#dfe8e8','#9fc0c8',16,12));fl2(70,82,-5,5,0x5f4a38);bx(36,.2,19,0xe8e0d0,88,303.5,-4.5);
wh(5,70,106,0,0xcdbb9a);wh(-14,82,106,0,0x9bb0c4);wh(-5,94,106,[[104,1.2]],0xd6cdb8);wh(-5,82,94,0,0xc8d8d4);wh(-5,70,82,0,0xb8a898);
wv(106,-14,5,0,0xcdbb9a);wv(70,-5,5,0,0xb8a898);wv(82,-14,-5,0,0xc8d8d4);wv(94,-5,5,[[-1.5,1.6]],0xd6cdb8);wv(94,-14,-5,[[-9.5,1.2]],0xd6cdb8);wv(82,-5,5,[[-1.5,1.6]],0xd6cdb8);
/* гостиная */
fu(1.1,.5,3.2,0x7a3b3b,102.5,1.6);dc(.3,1,3.2,0x6a2f2f,101.9,.5,1.6);[.15,3.05].forEach(z=>dc(1.1,.75,.3,0x6a2f2f,102.5,.38,z));[.9,2.3].forEach(z=>dc(.9,.15,1.2,0x8a4a4a,102.7,.58,z));
fu(.8,.6,3,0x3a2a1a,105.4,1.6);dc(.12,1.1,1.9,0x0a0a0a,105.55,1.15,1.6);dc(.02,.95,1.7,0,105.47,1.15,1.6,MB({map:tex('НОВОСТИ','#1c3358','#fff',256,128)}));
fu(.7,.45,1.6,0x6a4a2a,100.4,.6);dc(.1,.12,.1,0xeeeeee,100.3,.51,.2);dc(.08,.02,.22,0x222222,100.5,.46,1);
fu(.5,2.2,2.2,0x5a3a1e,94.45,3.6);books(94.65,2.65,8);
cyl(.25,.45,0xa0522d,98.3,300.225,4.4);sp(.38,0x2f6a2a,98.3,300.85,4.4);sp(.28,0x3a7a30,98.5,301.3,4.45);wl(bx(.5,.45,.5,0xa0522d,98.3,300.225,4.4),RR);
dc(.06,1.6,.06,0x222222,105.3,.8,-4.3);dc(.5,.4,.5,0,105.3,1.7,-4.3,MB({color:0xffe2a8}));dc(1.2,.02,.8,0x2a2a2a,100,.01,4.2);win(96.5,4.8,2,1.4);
/* кухня */
fu(9,.9,.8,0xcfc4a8,87,-4.4);dc(9,.06,.85,0x3a3a3a,87,.93,-4.4);dc(9,.9,.05,0xdde8ea,87,1.45,-4.78);dc(9,.8,.4,0xcfc4a8,87,2.1,-4.6);
ac(fu(1.1,2,.9,0xe8e8e8,92.7,-4.3),'Холодильник (открыть)',()=>fridge(KF));dc(.05,.6,.05,0x888888,92.2,1.3,-3.82);
dc(1.2,.05,.6,0xb8bcc0,85,.97,-4.4);dc(.06,.3,.06,0xcccccc,85,1.12,-4.7);dc(.06,.06,.2,0xcccccc,85,1.27,-4.6);
dc(.8,.04,.7,0x1a1a1a,89.5,.96,-4.4);[[-.2,-.17],[.2,-.17],[-.2,.17],[.2,.17]].forEach(([a,b])=>dc(.22,.02,.22,0x333333,89.5+a,.99,-4.4+b));dc(.8,.6,.03,0x2a2a2a,89.5,.45,-3.99);
fu(2.2,.08,1.2,0x7a5a3a,88,1.4,.7);[[-1,-.5],[1,-.5],[-1,.5],[1,.5]].forEach(([a,b])=>dc(.08,.7,.08,0x5a3a1e,88+a*.95,.35,1.4+b*.5));
[[86.8,.35],[89.2,.35],[86.8,2.45],[89.2,2.45]].forEach(([x,z],i)=>{dc(.45,.06,.45,0x6a4a2a,x,.45,z);dc(.45,.55,.05,0x6a4a2a,x,.75,z+(i<2?-.2:.2));dc(.05,.45,.05,0x4a2a14,x,.22,z)});
cyl(.14,.02,0xf0f0f0,87.3,300.79,1.1);cyl(.14,.02,0xf0f0f0,88.7,300.79,1.7);cyl(.06,.22,0x3a6aa0,88,300.89,1.4);sp(.08,0xe84a6a,88,301.05,1.4);dc(.4,.6,.4,0x556677,82.9,.3,-3.8);win(88,4.8,2.4,1.4);
/* спальня */
fu(2.2,.45,2.9,0x5a3a1e,100,-12.1);dc(2,.2,2.7,0xf0eadf,100,.55,-12.1);dc(2.04,.12,1.7,0x3a5a8a,100,.7,-11.55);[99.4,100.6].forEach(x=>dc(.8,.14,.45,0xffffff,x,.74,-13.2));dc(2.4,1,.12,0x4a2a14,100,.9,-13.72);
[98.3,101.7].forEach(x=>{fu(.6,.55,.6,0x6a4a2a,x,-13.4);dc(.28,.26,.28,0,x,.85,-13.4,MB({color:0xffe2a8}))});
fu(.8,2.4,2.4,0x6a5038,105.3,-9);[-9.62,-8.38].forEach(z=>{dc(.03,2.2,1.1,0x5a4028,104.88,1.2,z);dc(.04,.3,.04,0xcccccc,104.84,1.2,z+(z<-9?.45:-.45))});
dc(3,.02,2,0x4a6a8a,100,.01,-8.2);fu(.5,.9,1.4,0x6a4a2a,94.5,-11.5);dc(.04,1.5,.8,0,94.24,1.4,-6.3,MB({color:0xcfe6f2}));win(103,-13.8,1.8,1.3);win(96.5,-13.8,1.8,1.3);
/* ванная */
fu(2.4,.6,.9,0xf4f4f4,86,-13.3);dc(2.2,.04,.7,0x9fd0e8,86,.62,-13.3);dc(.1,.3,.1,0xcccccc,86,.75,-13.65);
fu(.6,.85,.45,0xf4f4f4,90,-13.55);dc(.5,.03,.35,0xcfe4ee,90,.86,-13.55);dc(.9,.9,.03,0,90,1.9,-13.78,MB({color:0xcfe6f2}));
fu(.45,.4,.7,0xf8f8f8,93.45,-12.3);dc(.25,.5,.5,0xf8f8f8,93.65,.65,-12.3);fu(.7,.85,.7,0xeeeeee,82.95,-7.2);dc(.03,.4,.4,0x335577,83.32,.45,-7.2);dc(1.6,.02,1,0x4a8a9a,88,.01,-8.5);
/* кабинет */
fu(2.4,.06,.8,0x6a4a2a,75,-4.3,.74);[[73.9,-4.65],[76.1,-4.65],[73.9,-3.95],[76.1,-3.95]].forEach(([x,z])=>dc(.08,.74,.08,0x4a2a14,x,.37,z));
dc(.9,.55,.06,0x111111,75,1.3,-4.5);dc(.82,.47,.01,0,75,1.3,-4.46,MB({map:tex('DOS','#06200c','#7f7',256,128)}));dc(.12,.3,.1,0x222222,75,1,-4.5);dc(.5,.02,.18,0x333333,75,.79,-4.1);fu(.25,.5,.5,0x222222,76.6,-4.3);
dc(.5,.06,.5,0x2a2a2a,75,.5,-3);dc(.5,.6,.06,0x2a2a2a,75,.85,-2.75);
fu(.5,2.2,3,0x5a3a1e,70.45,2.2);books(70.65,.85,10);dc(.04,1.2,1.8,0,70.22,1.6,-2.5,MB({map:tex('УБЕЖИЩА','#2a3a24','#c8e8b0',256,128)}));
dc(.05,.5,.5,0x5a3a1e,70.25,1.6,-.1);{const gm=mask3('ГП-5');gm.scale.setScalar(1.2);gm.position.set(70.45,301.6,-.1);gm.rotation.y=Math.PI/2;sc.add(gm);(window.CRM=window.CRM||[]).push([gm,null,'ГП-5'])}
fu(1,.5,2,0x4a5a3a,80.9,3.4);dc(.8,.14,.4,0xe0d8c0,80.9,.57,2.6);dc(1,.02,1.6,0x6a3a3a,76,.01,0);win(76,4.8,2,1.4)}

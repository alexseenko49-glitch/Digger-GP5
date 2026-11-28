function genDetail(X,Z){const add=(ge,c,x,y,z,s)=>{const m=new T.Mesh(ge,new T.MeshPhongMaterial({color:c,shininess:s||40,specular:0x888888}));m.position.set(x,y,z);m.castShadow=true;sc.add(m);return m},Y=UY;
bx(1.8,.1,1.2,0x1a1a1a,X,Y+.05,Z);add(new T.CylinderGeometry(.1,.1,.4,16),0x3a3a3a,X+.5,Y+1.2,Z-.2,50);add(new T.CylinderGeometry(.04,.04,.5,10),0x2a2a2a,X+.5,Y+1.65,Z-.2,50);add(new T.TorusGeometry(.105,.012,6,16),0x777777,X+.5,Y+1.2,Z-.2,80).rotation.x=Math.PI/2;
add(new T.CylinderGeometry(.06,.06,.04,14),0xd8b020,X-.3,Y+1.02,Z+.2,90);add(new T.TorusGeometry(.08,.015,8,12),0x888888,X,Y+1.07,Z,100);
for(let k=0;k<3;k++)add(new T.TorusGeometry(.14-k*.01,.02,8,16),0x111111,X-1.2,Y+.05+k*.04,Z+.35,10).rotation.x=Math.PI/2}
const FVF=mkcv(768,576,(x,w,h)=>{x.fillStyle='#4d5f45';x.fillRect(0,0,w,h);x.strokeStyle='rgba(0,0,0,.55)';x.lineWidth=4;x.strokeRect(6,6,w-12,h-12);x.beginPath();x.moveTo(210,6);x.lineTo(210,430);x.moveTo(6,430);x.lineTo(w-6,430);x.moveTo(540,6);x.lineTo(540,430);x.stroke();
for(let i=0;i<19;i++){x.fillStyle='#10160f';x.fillRect(28,34+i*20,160,9);x.fillStyle='rgba(255,255,255,.12)';x.fillRect(28,43+i*20,160,2)}
[[290,86,'ДАВЛ.',.55],[384,86,'РАСХОД',.7],[478,86,'РАЗРЯЖ.',.35]].forEach(([a,b,l,v])=>gauge(x,a,b,36,l,v));
x.fillStyle='#252a24';x.beginPath();x.arc(384,224,74,0,7);x.fill();x.strokeStyle='#777';x.lineWidth=5;x.stroke();for(let i=0;i<8;i++){const a=i*Math.PI/4;x.fillStyle='#999';x.beginPath();x.arc(384+Math.cos(a)*62,224+Math.sin(a)*62,5,0,7);x.fill()}
x.fillStyle='#3a4a34';x.beginPath();x.arc(650,170,72,0,7);x.fill();x.strokeStyle='#222';x.lineWidth=6;x.stroke();for(let i=0;i<8;i++){const a=i*Math.PI/4;x.fillStyle='#aaa';x.beginPath();x.arc(650+Math.cos(a)*58,170+Math.sin(a)*58,5,0,7);x.fill()}x.fillStyle='#111';x.fillRect(612,162,76,16);
x.font='bold 18px system-ui,sans-serif';x.textAlign='center';[['ВОЗДУХ','#2a9a3a'],['ФИЛЬТР','#d8b020'],['РЕЗЕРВ','#8a1a1a']].forEach(([t,c],i)=>{const y=290+i*46;x.fillStyle='#d8d2b0';x.fillText(t,610,y+6);x.fillStyle=c;x.beginPath();x.arc(700,y,10,0,7);x.fill();x.strokeStyle='#111';x.lineWidth=2;x.stroke()});
x.fillStyle='#e8e2c0';x.font='bold 70px Oswald,system-ui,sans-serif';x.fillText('ФВУ-100/50',440,512);x.fillStyle='#b8b8b0';x.fillRect(30,450,150,80);x.fillStyle='#222';x.font='12px monospace';['ФИЛЬТРОВЕНТИЛЯЦИОННАЯ','УСТАНОВКА · 100 М³/Ч','№ 2218 · 1981 г.','ГО СССР'].forEach((t,i)=>x.fillText(t,105,470+i*17));
for(let i=0;i<w;i+=40){x.fillStyle=(i/40)%2?'#d8b020':'#111';x.beginPath();x.moveTo(i,556);x.lineTo(i+30,556);x.lineTo(i+20,576);x.lineTo(i-10,576);x.fill()}wthr(x,w,h)}),
FVS=GPm(mkcv(128,128,(x,w,h)=>{x.fillStyle='#43543c';x.fillRect(0,0,w,h);x.strokeStyle='rgba(0,0,0,.5)';x.lineWidth=3;x.strokeRect(3,3,w-6,h-6);x.fillStyle='#8a8a84';for(const [a,b] of[[12,12],[116,12],[12,116],[116,116]]){x.beginPath();x.arc(a,b,4,0,7);x.fill()}wthr(x,w,h)})),
FVUM=[FVS,FVS,FVS,new T.MeshPhongMaterial({color:0x111111}),GPm(FVF),FVS],
FVUP=mkcv(512,192,(x,w,h)=>{x.fillStyle='#1f3a2a';x.fillRect(0,0,w,h);x.strokeStyle='#e8e2c0';x.lineWidth=6;x.strokeRect(10,10,w-20,h-20);x.lineWidth=2;x.strokeRect(20,20,w-40,h-40);x.fillStyle='#e8e2c0';x.textAlign='center';x.font='bold 70px Oswald,system-ui,sans-serif';x.fillText('ФВУ-100/50',w/2,102);x.font='bold 20px system-ui,sans-serif';x.fillText('ФИЛЬТРОВЕНТИЛЯЦИОННАЯ УСТАНОВКА',w/2,150);wthr(x,w,h)});
function fvuDetail(fx,fz){const X=fx,Z=fz+.6,sz=fz+19,Y=UY+1.1,add=(ge,c,x,y,z,s)=>{const m=new T.Mesh(ge,new T.MeshPhongMaterial({color:c,shininess:s||60,specular:0x888888}));m.position.set(x,y,z);m.castShadow=true;sc.add(m);return m};
add(new T.TorusGeometry(.25,.03,10,24),0xb02a1a,X,Y,Z+.02,120);add(new T.CylinderGeometry(.06,.06,.1,14),0x888888,X,Y,Z,120).rotation.x=Math.PI/2;for(let i=0;i<3;i++)add(new T.BoxGeometry(.5,.035,.035),0xb02a1a,X,Y,Z+.02,120).rotation.z=i*Math.PI/3;
bx(.7,2.3,.5,0x56664d,X-.5,UY+2.95,sz-19.2);bx(.85,.08,.65,0x3a4a33,X-.5,UY+1.85,sz-19.2);bx(.85,.08,.65,0x3a4a33,X-.5,UY+3.9,sz-19.2);
add(new T.CylinderGeometry(.1,.1,3.9,14),0x6a6a60,X+1.5,UY+2,sz-19.3);for(const y of[UY+.8,UY+2.6])add(new T.TorusGeometry(.105,.015,6,14),0x333333,X+1.5,y,sz-19.3,80).rotation.x=Math.PI/2}
const TQ=(()=>{const c=document.createElement('canvas');c.width=c.height=64;const x=c.getContext('2d');x.fillStyle='#6a665e';x.fillRect(0,0,64,64);for(let i=0;i<500;i++){x.fillStyle='rgba('+(Math.random()<.5?'0,0,0':'255,255,255')+','+Math.random()*.08+')';x.fillRect(Math.random()*64,Math.random()*64,2,2)}x.fillStyle='#2a2824';x.fillRect(0,60,64,4);x.fillStyle='rgba(120,70,30,.25)';x.fillRect(10,0,3,60);x.fillRect(40,0,2,60);const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.repeat.set(8,26);return t})();
const BOARD=mkcv(512,192,(x,w,h)=>{x.fillStyle='#1f3a2c';x.fillRect(0,0,w,h);x.fillStyle='rgba(255,255,255,.06)';for(let i=0;i<40;i++)x.fillRect(Math.random()*w,Math.random()*h,60,3);x.fillStyle='#e6e6dc';x.font='italic 26px system-ui,sans-serif';x.fillText('Гражданская оборона. Урок №'+(3+(Math.random()*9|0)),24,44);x.font='italic 19px system-ui,sans-serif';['Сигнал «Внимание всем!»:','1. Надеть противогаз','2. Закрыть окна и двери','3. Спуститься в убежище'].forEach((t,i)=>x.fillText(t,28,84+i*28));x.strokeStyle='#e6e6dc';x.lineWidth=3;x.beginPath();x.moveTo(380,80);x.lineTo(470,80);x.lineTo(455,66);x.moveTo(470,80);x.lineTo(455,94);x.stroke();x.fillStyle='rgba(255,255,255,.1)';x.fillRect(300,120,160,40)}),
CROSS=mkcv(64,64,(x,w,h)=>{x.fillStyle='#f0f0ec';x.fillRect(0,0,w,h);x.fillStyle='#c01818';x.fillRect(24,8,16,48);x.fillRect(8,24,48,16)}),
LBL={tech:'ТЕХНИЧЕСКАЯ',gm:'СКЛАД ГО',class:'КЛАСС',water:'ВОДА',store:'СКЛАД',radio:'РАДИОРУБКА',workshop:'МАСТЕРСКАЯ',sleep:'СПАЛЬНЯ',kitchen:'СТОЛОВАЯ',med:'МЕДПУНКТ',toilet:'САНУЗЕЛ',empty:'КОМНАТА'},
FLC={tech:0x2a2a2a,gm:0x3a3a30,class:0x5a4630,water:0x2a3a42,store:0x3a3a3a,radio:0x30363a,workshop:0x35302a,sleep:0x3a4048,kitchen:0x4a4a44,med:0x6a6e6e,toilet:0x4a5a5a,empty:0x33302c};
/* ===== зайцы в санузле: шанс 5% на каждый санузел при каждом спуске в убежище ===== */
const BNY={snd:0,held:0,t0:0};
function bnySnd(){if(BNY.snd)return BNY.snd;const el=document.getElementById('aud-bunny');if(!el)return null;let u;try{const s=atob((el.textContent||'').trim()),n=s.length;u=new Uint8Array(n);for(let i=0;i<n;i++)u[i]=s.charCodeAt(i)}catch(e){return null}el.remove();try{const a=new Audio(URL.createObjectURL(new Blob([u],{type:'audio/mpeg'})));a.preload='auto';a.volume=1;return BNY.snd=a}catch(e){return null}}
function mkBunny(col,bow){
 const g=new T.Group(),jp=new T.Group(),hd=new T.Group();g.add(jp);jp.add(hd);hd.position.set(0,.42,.27);
 const F=c=>new T.MeshPhongMaterial({color:c,shininess:16,specular:0x2a2a2a,emissive:new T.Color(c).multiplyScalar(.2)}),
 fur=F(col),wh=F(0xfaf6f0),pn=new T.MeshPhongMaterial({color:0xf4a9bb,shininess:30,emissive:0x4a2430}),dk=new T.MeshPhongMaterial({color:0x070707,shininess:140,specular:0xffffff}),
 sp=(p,r,m,x,y,z,a,b,c)=>{const o=new T.Mesh(new T.SphereGeometry(r,14,10),m);o.position.set(x,y,z);o.scale.set(a||1,b||1,c||1);o.castShadow=r>.05;p.add(o);return o},
 ear=s=>{const e=new T.Group();e.position.set(s*.06,.1,-.02);e.rotation.set(-.15,0,-s*.2);hd.add(e);sp(e,.045,fur,0,.17,0,1,4.2,.7);sp(e,.03,pn,0,.17,.02,1,4,.5);return e};
 const body=sp(jp,.2,fur,0,.22,0,1,.9,1.35);sp(jp,.075,wh,0,.27,-.3);sp(hd,.13,fur,0,0,0,1,.95,1.05);
 for(const s of[-1,1]){sp(jp,.1,fur,s*.15,.13,-.12,.7,1,1.5);sp(jp,.05,fur,s*.07,.05,.24,1,1,1.4);sp(hd,.024,dk,s*.062,.03,.112);sp(hd,.008,wh,s*.068,.04,.133);sp(hd,.032,pn,s*.078,-.03,.098,1,.7,.45)}
 const eL=ear(-1),eR=ear(1),nose=sp(hd,.02,pn,0,-.02,.128);
 if(bow){const bm=new T.MeshPhongMaterial({color:bow,emissive:bow,emissiveIntensity:.35,shininess:60});for(const s of[-1,1]){const c=new T.Mesh(new T.ConeGeometry(.045,.1,10),bm);c.position.set(s*.06,.31,.2);c.rotation.z=s*Math.PI/2;jp.add(c)}sp(jp,.028,bm,0,.31,.2,1,1,1)}
 return{g,jp,hd,body,eL,eR,nose,ph:Math.random()*6.28,hp:0,w:Math.random()*2,joy:0,home:0}}
function bnyDen(S,q){const{sd,xa,xb,za,zb,zw,wd,rd,X,Zv}=q,rnd=Math.random,pc=a=>a[rnd()*a.length|0],cx=X(wd/2),cz=Zv(rd-4.3),den=new T.Group();den.position.set(cx,UY,cz);
 const lw=new T.Mesh(new T.CylinderGeometry(2,2.1,.05,28),new T.MeshPhongMaterial({color:0x3f7a3a,emissive:0x0e2c0e,shininess:5}));lw.position.y=.025;lw.receiveShadow=true;den.add(lw);
 for(let k=0;k<12;k++){const a=k/12*6.283+rnd()*.4,r=.5+rnd()*1.4,h=.12+rnd()*.16,c=pc([0xffffff,0xffe05a,0xff8ab8,0xb9a0ff]),st=new T.Mesh(new T.CylinderGeometry(.008,.008,h,5),new T.MeshPhongMaterial({color:0x2f6a2a})),fw=new T.Mesh(new T.SphereGeometry(.03,8,6),new T.MeshPhongMaterial({color:c,emissive:c,emissiveIntensity:.3}));st.position.set(Math.cos(a)*r,.05+h/2,Math.sin(a)*r);fw.position.set(st.position.x,.05+h,st.position.z);den.add(st,fw)}
 const cols=[0xf6f2ec,0xb9b6b4,0xc99a68,0xece0c8,0x8a7260],bows=[0xff5fa0,0x5fa8ff,0,0,0],n=3+(rnd()*3|0),home=sd=='N'?0:Math.PI,bn=[],PET=['Зайка прижал ушки и довольно засопел','Зайка потёрся о твою руку','Зайка смешно подвигал носиком','Пушистый! Зайка подпрыгнул от радости'];
 for(let k=0;k<n;k++){const a=k/n*6.283+rnd()*.6,r=.55+rnd()*.7,b=mkBunny(cols[k%5],bows[k%5]);b.g.position.set(Math.cos(a)*r,.05,Math.sin(a)*r);b.g.scale.setScalar(1.15+rnd()*.25);b.g.rotation.y=b.home=home+(rnd()-.5)*1.2;
  const h=new T.Mesh(new T.BoxGeometry(.5,.62,.8),MB({visible:false}));h.position.set(0,.3,0);b.g.add(h);b.hit=h;h.userData={hint:'Погладить зайку',fn:()=>{b.joy=2.2;msg(pc(PET))}};den.add(b.g);bn.push(b)}
 const spk=[];for(let k=0;k<10;k++){const m=new T.Mesh(new T.OctahedronGeometry(.035),new T.MeshBasicMaterial({color:pc([0xff9ac8,0xfff2a0,0xffffff,0xa8d8ff]),transparent:true,opacity:0})),a=rnd()*6.283,r=rnd()*1.6;m.position.set(Math.cos(a)*r,.2+rnd()*1.3,Math.sin(a)*r);den.add(m);spk.push({m,v:.12+rnd()*.18,ph:rnd()*6.28})}
 (S.bnd=S.bnd||[]).push({den,bn,spk,sd,xa,xb,za,zb,zw,cx,cz,act:0,inside:0})}
function bnyOn(S){bnyOff(S);const pr=window.BNY_FORCE?1:window.BNY_CHANCE==null?.05:window.BNY_CHANCE;for(const d of S.bnd||[])if(Math.random()<pr){d.act=1;d.inside=0;sc.add(d.den);d.bn.forEach(b=>acts.push(b.hit));bnySnd()}}
function bnyOff(S){let any=0;for(const d of S.bnd||[])if(d.act){d.act=0;d.inside=0;any=1;sc.remove(d.den);d.bn.forEach(b=>{const i=acts.indexOf(b.hit);if(i>=0)acts.splice(i,1)})}if(any&&BNY.snd&&!BNY.snd.paused){BNY.snd.pause();try{BNY.snd.currentTime=0}catch(e){}}}
function bnyAnim(b,d,t,dt,dance){const g=b.g,jp=b.jp,dx=P.x-(d.cx+g.position.x),dz=P.z-(d.cz+g.position.z),ty=Math.hypot(dx,dz)<9?Math.atan2(dx,dz):b.home;let dy=ty-g.rotation.y;dy=Math.atan2(Math.sin(dy),Math.cos(dy));g.rotation.y+=dy*Math.min(1,dt*(dance?5:2.5));
 if(b.joy>0)b.joy-=dt;const fast=dance||b.joy>0;let s=0;
 if(b.w>0&&!fast)b.w-=dt;else{b.hp+=dt*(fast?3.2:2.2);if(b.hp>=1){b.hp=0;b.w=fast?0:1.2+Math.random()*3.2}s=Math.sin(Math.PI*b.hp)}
 const k=Math.min(1,dt*20);jp.position.y+=(s*(fast?.26:.15)-jp.position.y)*k;jp.rotation.x+=((s?-.2*Math.cos(Math.PI*b.hp):0)-jp.rotation.x)*k;jp.scale.set(1-.05*s,1+.09*s,1-.05*s);
 b.body.scale.y=.9*(1+.025*Math.sin(t*3+b.ph));const fw=fast?.4*Math.sin(t*7+b.ph)+.15:.07*Math.sin(t*1.7+b.ph)+(Math.sin(t*.9+b.ph*3)>.97?.4:0);
 b.eL.rotation.z=.2+fw;b.eR.rotation.z=-.2-fw;b.nose.scale.setScalar(1+.3*Math.max(0,Math.sin(t*13+b.ph)));b.hd.rotation.x=.05*Math.sin(t*2+b.ph)+(fast?.12*Math.sin(t*7):0)}
(function bnyTk(){requestAnimationFrame(bnyTk);try{const n=performance.now()/1e3,dt=Math.min(.1,n-BNY.t0||.016);BNY.t0=n;const a=BNY.snd,pl=!!a&&!a.paused&&!a.ended;
 if(paused){if(pl){a.pause();BNY.held=1}return}
 if(BNY.held){BNY.held=0;try{const p=a.play();p&&p.catch&&p.catch(()=>{})}catch(e){}}
 for(const S of SH){if(!S.bnd)continue;for(const d of S.bnd){if(!d.act)continue;if(zn!=S.n){bnyOff(S);break}
  const ins=P.x>d.xa+.35&&P.x<d.xb-.35&&(d.sd=='N'?P.z<d.zw-.5&&P.z>d.za:P.z>d.zw+.5&&P.z<d.zb);
  if(ins&&!d.inside&&!dead){msg('В санузле сидят зайки! 🐰');if(a&&!pl){try{a.currentTime=0}catch(e){}try{const p=a.play();p&&p.catch&&p.catch(()=>{})}catch(e){}}}
  d.inside=ins;const dance=!!a&&!a.paused&&!a.ended;d.bn.forEach(b=>bnyAnim(b,d,n,dt,dance));
  d.spk.forEach(s=>{const m=s.m;m.position.y+=s.v*dt;if(m.position.y>1.7)m.position.y=.15;m.material.opacity=Math.sin(Math.PI*m.position.y/1.7)*(dance?1:.4);m.rotation.y=n*2+s.ph})}}
 }catch(e){}})();
function shelter(i,sx,sz,D){const rnd=(a,b)=>a+Math.random()*(b-a),ri=(a,b)=>Math.floor(rnd(a,b+1)),pk=a=>a[Math.random()*a.length|0],{A,Bw,rdN,rdS}=D,
 x0=sx-A,x1=sx+Bw,zN=sz-rdN,zc1=sz+6,zS=zc1+rdS,n='s'+i,S={n,x:sx,z:sz,bars:7},r=room(n,(x0+x1)/2,(zN+zS)/2,UY,x1-x0,zS-zN,4,0x555050,0x3a3a3a,'dark');SH.push(S);{const tb=new T.Mesh(new T.CylinderGeometry(1.15,1.15,52.4,20,1,true),new T.MeshPhongMaterial({map:TQ,side:T.BackSide,emissive:0x2a2824,shininess:6}));tb.position.set(sx,-23.8,sz+4.2);tb.receiveShadow=true;tb.visible=false;sc.add(tb);S.tube=tb}
 {const bw=rnd(4,6.8),bh=rnd(2.3,3.3),bc=pk([0x7b6a5a,0x6a7a6a,0x8a7a62,0x6a6a7e,0x7e5a52,0x5f6f7a,0x8a8a78]);wl(bx(bw,bh,3.2,0,sx,bh/2,sz+2.4,[bc,bc,0x8c8c8c,bc,bc,bc].map(M)),rects)}
 ac(bx(2.8,1.6,.2,0,sx,.8,sz+4.05,MB({color:0x050505})),'Люк бомбоубежища',()=>{if(S.bars)return msg('Люк закрыт решёткой — сними все прутья ключом');if(!crouch)return msg('Нужно присесть — нажми «Присесть»');go(1,S)});
 bx(2.8,.12,.14,0x6b3a1e,sx,.12,sz+4.2);bx(2.8,.12,.14,0x6b3a1e,sx,1.55,sz+4.2);
 for(let k=0;k<7;k++)ac(bx(.2,1.6,.2,0x6b3a1e,sx-1.2+k*.4,.8,sz+4.2),'Прут решётки',function(){if(hn=='Лом'){if(cond('Лом')>2)return msg('Лом сломан — почини в БТА');wear('Лом',.2);for(const o of acts.filter(q=>q.userData.hint=='Прут решётки'&&Math.abs(q.position.x-sx)<1.4&&Math.abs(q.position.z-sz-4.2)<.1)){acts.splice(acts.indexOf(o),1);fall.push({o,t:0})}S.bars=0;return msg('Ломом решётку сорвало целиком! Присядь и залезай в люк')}if(!has('Гаечный ключ'))return msg('Нужен гаечный ключ — купи в БТА');if(hn!='Гаечный ключ')return msg('Возьми ключ в руку: «Рюкзак»');if(cond('Гаечный ключ')>2)return msg('Ключ сломан — почини в БТА');acts.splice(acts.indexOf(this),1);fall.push({o:this,t:0});S.bars--;wear('Гаечный ключ',.12);msg(S.bars?'Прут отвалился. Осталось: '+S.bars:'Решётка снята! Присядь и залезай в люк')});
 bx(.05,50,.05,0x77775f,sx-.4,UY+25,sz+4.2);bx(.05,50,.05,0x77775f,sx+.4,UY+25,sz+4.2);for(let y=UY+1;y<0;y++)bx(.8,.05,.05,0x77775f,sx,y,sz+4.2);
 ac(bx(1.6,.7,.05,0,sx,UY+2.3,sz+3.9,MB({map:tex('↑ ВЫХОД','#143','#7f7',384,128)})),'Подняться по лестнице',()=>{if(!weld)return go(-1,S);weld.h++;msg('Бум! Дверь поддаётся: '+weld.h+'/12');if(weld.h>=12){weld=null;$('w').textContent='';msg('Дверь выбита!')}}).userData.exit=1;
 S.i0=sc.children.length;const T0=0x555050,Wl=(xa,xb,za,zb)=>{const o=bx(Math.max(xb-xa,.4),4,Math.max(zb-za,.4),T0,(xa+xb)/2,UY+2,(za+zb)/2);wl(o,r.R)},
 Bq=(w,h,d,c,x,y,z,col,m)=>{const o=bx(w,h,d,c,x,UY+y+h/2,z,m);if(col)wl(o,r.R);return o},
 Cm=(rr,h,c,x,y,z,col)=>{const o=new T.Mesh(new T.CylinderGeometry(rr,rr,h,16),M(c));o.position.set(x,UY+y+h/2,z);sc.add(o);if(col)r.R.push([x-rr,x+rr,z-rr,z+rr]);return o},
 lt=(o,hint)=>{let u=0;ac(o,hint,()=>{if(u)return msg('Уже обыскано');if(full())return;u=1;const q=Math.random();
  if(q<.015&&bag.l<3){bag={l:bag.l+1,c:Math.random()<.5?0:1+(Math.random()*2|0)};hud();msg('Нашёл рюкзак: '+BAGS[bag.l][0]+' ('+CL('Рюкзак',bag.c)+')')}else if(q<.03){give('Счётчик радиации',1);msg('Нашёл счётчик радиации!')}else if(q<.05&&window.PH&&!PH.w&&!has('Телефон')){give('Телефон');msg('Нашёл телефон! В руке: брось его или запусти видео из галереи')}else if(q<.07){give('Фонарик',1);msg('Нашёл фонарик!')}else if(q<.12){give('Гаечный ключ');msg('Нашёл гаечный ключ')}else if(q<.2){inv.push('Аптечка');hud();msg('Нашёл аптечку')}
  else if(q<(/Верстак|Ящик/.test(hint)?.5:.4)){const m=pk(MATS);inv.push(m);hud();msg('Нашёл материал: '+m)}else if(q<.6){const f=pk(Object.keys(FD));inv.push(f);hud();msg('Нашёл: '+f)}else if(q<.78){const m=5+(Math.random()*30|0);money+=m;hud();msg('Нашёл '+m+' грн')}else msg('Пусто: пыль и мусор')})},
 tk=o=>{let u=0;ac(o,'Бак с водой: открыть кран',()=>{if(u)return msg('Кран уже пуст');if(full())return;u=1;const q=Math.random();if(q<.6){const k=1+(Math.random()*2|0);for(let j=0;j<k;j++)inv.push('Вода');hud();msg('Набрал воды: '+k+' шт.')}else if(q<.85)msg('Бак пуст. Только ржавая жижа на дне');else msg('Кран сорвало, вода хлещет, но набрать нечего')})};
 const rooms=[];
 for(const sd of['N','S']){let x=x0;const za=sd=='N'?zN:zc1,zb=sd=='N'?sz:zS,zw=sd=='N'?sz:zc1;
  while(x<x1-.5){let wd=ri(8,13);if(x1-(x+wd)<8)wd=x1-x;const xe=x+wd;rooms.push({sd,xa:x,xb:xe,za,zb,zw,dx:x+wd/2,wd,rd:zb-za});if(xe<x1-.1)Wl(xe-.2,xe+.2,za,zb);Wl(x,x+wd/2-1.2,zw-.2,zw+.2);Wl(x+wd/2+1.2,xe,zw-.2,zw+.2);x=xe}}
 const Ns=rooms.filter(q=>q.sd=='N'),Ss=rooms.filter(q=>q.sd=='S'),tech=pk(Ns);tech.t='tech';const gms=Ns.filter(q=>q!=tech);if(gms.length)pk(gms).t='gm';
 Ns.forEach(q=>{if(!q.t)q.t=pk(['gm','class','water','store','radio','workshop','sleep','kitchen'])});Ss.forEach(q=>q.t=pk(['class','water','sleep','med','kitchen','store','toilet','class','sleep','radio','workshop','empty']));
 rooms.forEach(q=>{const{sd,xa,xb,za,zb,zw,dx,wd,rd,t}=q,X=u=>xa+u,Zv=v=>sd=='N'?za+v:zb-v,pz=zw+(sd=='N'?.23:-.23);
  Bq(wd-.6,.02,rd-.6,FLC[t],(xa+xb)/2,0,(za+zb)/2,0);Bq(1.2,.07,.25,0x555a55,(xa+xb)/2,3.9,(za+zb)/2,0);Bq(2.4,1.3,.4,T0,dx,2.7,zw,0);[-1,1].forEach(k=>Bq(.12,2.7,.5,0x3a3028,dx+k*1.26,0,zw,0));
  bx(1.7,.4,.05,0,dx,UY+3.0,pz,MB({map:tex(LBL[t],'#2a2a22','#d8c890',192,64)}));
  if(t=='tech'){const fx=X(3),fz=Zv(1);wl(bx(2.4,1.8,1,0,fx,UY+.9,fz,FVUM),r.R);fvuDetail(fx,fz);bx(2,.5,.05,0,fx,UY+2.1,fz+.55,MB({map:FVUP}));
   ac(bx(.6,.6,.2,0,fx,UY+1.1,fz+.6,new T.MeshBasicMaterial({visible:false})),'ФВУ: крутить вентиль',()=>{if(S.f)return msg('Вентиль уже трогали');S.f=1;
    if(Math.random()<.3){inv.push('Фильтр','Фильтр','Фильтр');hud();msg('Вентиль выдержал! ФВУ запустилась, в ней лежали 3 фильтра')}
    else if(worn&&cond(worn)<3){wear(worn,.7);msg('Вентиль сгнил, пошёл пар! Противогаз тебя спас')}else over('Вентиль оказался гнилым. Пошёл пар, и ты не успел выбраться.')});
   const gx=X(wd-1.7),gz=Zv(3.2);wl(bx(1.6,1,1,0,gx,UY+.5,gz,GENM),r.R);genDetail(gx,gz);
   ac(bx(.1,.4,.4,0xaa2200,gx-.85,UY+.9,gz),'Генератор: запустить',()=>{if(S.g)return msg(S.g==1?'Генератор уже работает':'Генератор сломан');
    if(Math.random()<.3){S.g=1;msg('Генератор заработал! Включи свет выключателем в технической комнате')}else{S.g=2;msg('Генератор заискрил и сломался. Света не будет')}});
   ac(bx(.1,.4,.3,0xdddddd,X(.3),UY+1.4,Zv(rd-2.2)),'Выключатель света',()=>{if(S.g!=1)return msg(S.g==2?'Генератор сломан, света нет':'Нет электричества. Сначала запусти генератор');r.lit=!r.lit;env('dark');msg(r.lit?'Свет включён':'Свет выключен')});
   Cm(.3,.9,0x2a4a2a,X(wd-1),0,Zv(rd-2),1);Cm(.3,.9,0x7a2a1a,X(wd-1.8),0,Zv(rd-1.8),1)}
  else if(t=='gm'){const un=Math.max(1,Math.floor((wd-1)/4));for(let k=0;k<un;k++){const x=X((wd-un*3.6)/2+1.8+k*3.6),z=Zv(.9),KS=Object.keys(PR),L=[];for(let j=2+(Math.random()*4|0);j>0;j--)L.push(pk(KS));if(Math.random()<.5)L.push('Фильтр');if(Math.random()<.3)L.push('Аптечка');
    wl(bx(3.6,.12,1.2,0x6a4a2a,x,UY+1,z),r.R);bx(3.6,.12,1.2,0x6a4a2a,x,UY+2.1,z);bx(.1,2.4,.1,0x5a3a1e,x-1.8,UY+1.2,z+.5);crate(x,UY+(Math.random()<.4?.02:1.06),z,'ПРОТИВОГАЗЫ',L)}}
  else if(t=='class'){const bw=Math.min(wd-2,6);Bq(bw,1.3,.06,0,X(wd/2),1.1,Zv(.35),0,MB({map:BOARD}));Bq(bw+.2,.08,.1,0x4a3a22,X(wd/2),.98,Zv(.4),0);
   const td=Bq(1.6,.8,.7,0x6a4a2a,X(wd/2),0,Zv(1.5),1);lt(td,'Учительский стол: обыскать');sp(.14,0x3a6a9a,X(wd/2+.5),UY+.94,Zv(1.5));
   const cl=Math.max(1,Math.min(3,Math.floor((wd-2)/2.2))),rw=Math.max(1,Math.min(3,Math.floor((rd-3.2)/1.8)));
   for(let c=0;c<cl;c++)for(let v=0;v<rw;v++)if(Math.random()<.85){const u=(wd-(cl-1)*2.2)/2+c*2.2,vv=3+v*1.8;Bq(1.1,.06,.5,0x7a5a34,X(u),.7,Zv(vv),0);Bq(.9,.7,.4,0x3a2c1c,X(u),0,Zv(vv),1);Bq(.4,.05,.4,0x4a3a28,X(u),.42,Zv(vv+.6),0);Bq(.4,.4,.05,0x4a3a28,X(u),.47,Zv(vv+.8),0)}
   for(let k=0;k<6;k++)Bq(.3,.01,.2,0xd8d4c0,X(rnd(1,wd-1)),.02,Zv(rnd(2,rd-1)),0)}
  else if(t=='water'){const nt=Math.max(2,Math.min(4,Math.floor(wd/3)));for(let k=0;k<nt;k++){const tx=X((wd/nt)*(k+.5)),tz=Zv(1.6);Cm(.9,2.6,0x4a6a7a,tx,0,tz,1);for(const y of[.5,1.5,2.3])Cm(.93,.08,0x2a3a42,tx,y,tz);Cm(.08,1.4,0x6a6a60,tx,2.6,tz);tk(Bq(.14,.14,.4,0x8a8a80,tx,.55,Zv(2.6),0));Bq(1.6,.02,1.2,0x1a2a36,tx,.02,Zv(3.2),0)}
   const pm=Cm(.09,wd-1,0x6a6a60,X(wd/2),2.9,Zv(.5));pm.rotation.z=Math.PI/2;for(let k=0;k<3;k++)Cm(.35,.9,pk([0x7a2a1a,0x2a4a6a,0x4a4a2a]),X(rnd(1,wd-1)),0,Zv(rnd(4.5,rd-2)),1)}
  else if(t=='sleep'){const nb=Math.max(2,Math.min(5,Math.floor((wd-1)/2)));for(let k=0;k<nb;k++){const bxx=X(1.3+k*((wd-2.6)/(nb-1))),bz=Zv(2.2),cc=pk([0x5a6a4a,0x6a4a4a,0x4a5a6a,0x7a7a6a]);[[-.42,-.9],[.42,-.9],[-.42,.9],[.42,.9]].forEach(([a,b])=>Bq(.07,1.9,.07,0x2a2a2a,bxx+a,0,bz+b,0));Bq(.8,.12,1.8,cc,bxx,.45,bz,1);Bq(.8,.12,1.8,pk([0x5a6a4a,0x6a4a4a,0x4a5a6a]),bxx,1.25,bz,0)}
   [.45,wd-.45].forEach(u=>lt(Bq(.5,1.9,.5,0x5a6a5a,X(u),0,Zv(rd-1),1),'Шкафчик: обыскать'))}
  else if(t=='med'){for(let k=0;k<3;k++)if(k*2.6+2<wd-1){Bq(.9,.5,1.9,0xdedede,X(1.5+k*2.6),0,Zv(2.2),1);Bq(.5,.12,.3,0xf4f4f4,X(1.5+k*2.6),.5,Zv(1.3),0)}
   const cb=Bq(1.2,1.8,.5,0xe0e0dc,X(wd-1),0,Zv(.5),1);bx(.4,.4,.02,0,X(wd-1),UY+1.4,Zv(.77),MB({map:CROSS}));let u=0;ac(cb,'Аптечный шкаф: открыть',()=>{if(u)return msg('Шкаф пуст');u=1;if(Math.random()<.6){inv.push('Аптечка');hud();msg('В шкафу аптечка!')}else msg('Только пустые склянки и вата')})}
  else if(t=='kitchen'){const nt=wd>10?3:2;for(let k=0;k<nt;k++){const u=2.4+k*((wd-4.8)/(nt-1));Bq(.8,.08,2.4,0x8a7a5a,X(u),.78,Zv(rd/2+.5),0);Bq(.6,.78,2.2,0x3a2c1c,X(u),0,Zv(rd/2+.5),1);[-.7,.7].forEach(a=>Bq(.3,.05,2.4,0x6a5a3a,X(u+a),.4,Zv(rd/2+.5),0))}
   Bq(1.8,.9,.7,0x888888,X(1.4),0,Zv(.5),1);[-.4,.4].forEach(a=>Cm(.15,.03,0x111111,X(1.4+a),.9,Zv(.5)));Cm(.18,.25,0x6a6a6a,X(1),.93,Zv(.5));
   const sh=Bq(2.2,1.6,.4,0x6a4a2a,X(wd-1.5),0,Zv(.35),1);for(let k=0;k<8;k++)Cm(.045,.12,pk([0xaa3322,0x3a6a3a,0xaaa030,0x5a6a8a]),X(wd-2.4+k*.25),k%2?.8:1.2,Zv(.5));
   let u=0;ac(sh,'Полка с банками: обыскать',()=>{if(u)return msg('Уже обыскано');if(full())return;u=1;if(Math.random()<.75){const f=pk(Object.keys(FD)),k=1+(Math.random()*2|0);for(let j=0;j<k;j++)inv.push(f);hud();msg('Нашёл: '+f+' ×'+k)}else msg('Банки вздулись, всё испорчено')})}
  else if(t=='store'){for(let k=0;k<7;k++){const w=rnd(.7,1.2),h=rnd(.6,1.1),o=Bq(w,h,w,pk([0x8a6a3a,0x7a5a2a,0x6a5a4a]),X(rnd(1.2,wd-1.2)),0,Zv(rnd(1,rd-3)),1);if(Math.random()<.5)lt(o,'Ящик: обыскать');if(Math.random()<.4)Bq(w*.8,.5,w*.8,0x8a6a3a,o.position.x,h,o.position.z,0)}
   for(let k=0;k<3;k++)Cm(.35,.9,pk([0x7a2a1a,0x2a4a6a,0x4a4a2a]),X(rnd(1,wd-1)),0,Zv(rnd(1,rd-3)),1);
   if(sd=='N'&&Math.random()<.6){const KS=Object.keys(PR),L=[];for(let k=1+(Math.random()*3|0);k>0;k--)L.push(pk(KS));crate(X(wd/2),UY+.02,Zv(rd-2.5),'ПРОТИВОГАЗЫ',L)}}
  else if(t=='radio'){const ra=Bq(1,.35,.45,0x2a2a2a,X(wd/2),.8,Zv(.7),0);Bq(2.2,.8,.8,0x4a4a44,X(wd/2),0,Zv(.7),1);bx(.7,.22,.02,0,X(wd/2),UY+1.0,Zv(.95),MB({map:tex('Р-250','#1a2a1a','#6f6',128,64)}));
   ac(ra,'Радиостанция: послушать',()=>msg(pk(['В эфире только треск и шипение…','Сквозь шум: «…внимание всем… внимание…»','Морзянка: три точки, три тире, три точки','Тишина. Эфир давно мёртв'])));
   Bq(2.6,.9,1.4,0x3a4a3a,X(wd/2),0,Zv(rd-3),1);bx(2.4,.02,1.2,0,X(wd/2),UY+.91,Zv(rd-3),MB({map:tex('ПЛАН ГО','#2a3a2a','#cc9',256,128)}))}
  else if(t=='workshop'){lt(Bq(2.6,.9,.8,0x5a4a32,X(wd/2),0,Zv(.7),1),'Верстак: обыскать');Bq(.3,.2,.3,0x333333,X(wd/2+.8),.9,Zv(.7),0);Bq(2.2,1,.05,0x6a5a42,X(wd/2),1.3,Zv(.3),0);for(let k=0;k<6;k++)Bq(.05,.4,.03,pk([0x999999,0xaa3322,0x3a5a8a]),X(wd/2-.9+k*.35),1.6,Zv(.35),0);
   Cm(.4,1.1,0x3a4a3a,X(wd-1.2),0,Zv(rd-2.5),1);Bq(.9,.5,.9,0x333333,X(1.2),0,Zv(rd-2.5),1)}
  else if(t=='toilet'){const ns=Math.max(2,Math.min(4,Math.floor((wd-2)/2))),st=(wd-2)/ns;for(let k=0;k<ns;k++){const u=1+k*st+st/2;Bq(.06,1.8,1.5,0x5a6a6a,X(u-st/2),0,Zv(1.1),1);Bq(.4,.4,.55,0xe0e0e0,X(u),0,Zv(.5),0);Cm(.17,.1,0xe0e0e0,X(u),.4,Zv(.55))}Bq(.06,1.8,1.5,0x5a6a6a,X(1+ns*st),0,Zv(1.1),1);
   for(let k=0;k<2;k++){Bq(.6,.15,.45,0xe8e8e8,X(wd-1.5-k),.85,Zv(rd-.5),0);bx(.6,.5,.02,0,X(wd-1.5-k),UY+1.5,Zv(rd-.25),MB({color:0x8ab0b8}))};bnyDen(S,{sd,xa,xb,za,zb,zw,wd,rd,X,Zv})}
  else{for(let k=0;k<8;k++){const o=Bq(rnd(.3,1.1),rnd(.2,.8),rnd(.3,1),pk([0x555050,0x4a4640,0x6a655c]),X(rnd(1,wd-1)),0,Zv(rnd(.5,rd-3)),1);if(k==0)lt(o,'Груда мусора: порыться')}}
 });
 {const cx=(x0+x1)/2,len=x1-x0;Bq(len,.02,.18,0xc8a030,cx,.02,sz+3,0);for(const zz of[sz+.45,sz+5.55]){const p=Cm(.09,len-1,pk([0x6a4a3a,0x4a5a6a,0x6a6a60]),cx,3.5,zz);p.rotation.z=Math.PI/2}
  for(let x=x0+3;x<x1-1;x+=6)Bq(.6,.07,.25,0x444444,x,3.9,sz+3,0);
  [[x0+.45,1],[x1-.45,-1]].forEach(([x,d])=>{Bq(.25,2.8,2.6,0x3a4a3a,x,0,sz+3,0);bx(.04,.5,1.4,0,x+d*.15,UY+2.2,sz+3,MB({map:tex('ГЕРМОДВЕРЬ','#223','#cc9',192,64)}));const wh=new T.Mesh(new T.TorusGeometry(.25,.04,8,16),M(0x777770));wh.rotation.y=Math.PI/2;wh.position.set(x+d*.18,UY+1.3,sz+3);sc.add(wh)})}
}

/* ===== ДОПОЛНЕНИЕ 3: графика (текстуры, небо, отражения, звёзды, дождь, свет фонарика) ===== */
{const rn=Math.random,AN=R.capabilities.getMaxAnisotropy(),rt=(w,f)=>{const c=document.createElement('canvas');c.width=c.height=w;f(c.getContext('2d'),w);const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.anisotropy=AN;return t},
nz=(x,w,n,a,b)=>{for(let i=0;i<n;i++){const v=a+rn()*(b-a)|0;x.fillStyle='rgba('+v+','+v+','+v+',.55)';x.fillRect(rn()*w,rn()*w,1+rn()*2,1+rn()*2)}};
{const c=GR.image,x=c.getContext('2d');c.width=c.height=512;x.fillStyle='#d2d2d2';x.fillRect(0,0,512,512);nz(x,512,16000,130,255);
for(let i=0;i<34;i++){const px=rn()*512,py=rn()*300,g=x.createLinearGradient(0,py,0,py+120+rn()*190);g.addColorStop(0,'rgba(60,40,20,'+(.05+rn()*.1)+')');g.addColorStop(1,'rgba(60,40,20,0)');x.fillStyle=g;x.fillRect(px,py,6+rn()*16,320)}
for(let i=0;i<30;i++){x.fillStyle='rgba(0,0,0,'+(.03+rn()*.06)+')';x.beginPath();x.ellipse(rn()*512,rn()*512,15+rn()*45,10+rn()*30,0,0,7);x.fill()}
x.strokeStyle='rgba(0,0,0,.4)';x.lineWidth=3;x.strokeRect(0,0,512,512);x.lineWidth=1.5;x.beginPath();x.moveTo(256,0);x.lineTo(256,512);x.moveTo(0,256);x.lineTo(512,256);x.stroke();
x.fillStyle='rgba(30,30,30,.55)';[[14,14],[498,14],[14,498],[498,498],[242,14],[270,14]].forEach(([a,b])=>{x.beginPath();x.arc(a,b,4,0,7);x.fill()});
for(let i=0;i<10;i++){x.strokeStyle='rgba(0,0,0,.35)';x.lineWidth=1.2;x.beginPath();let a=rn()*512,b=rn()*512;x.moveTo(a,b);for(let k=0;k<9;k++){a+=rn()*26-13;b+=rn()*26-3;x.lineTo(a,b)}x.stroke()}
GR.anisotropy=AN;GR.needsUpdate=true}
const TA=rt(256,(x,w)=>{x.fillStyle='#d4d4d4';x.fillRect(0,0,w,w);nz(x,w,9000,140,235);for(let i=0;i<14;i++){x.fillStyle='rgba(0,0,0,'+(.04+rn()*.06)+')';x.fillRect(rn()*w,rn()*w,20+rn()*60,10+rn()*40)}for(let i=0;i<6;i++){x.fillStyle='rgba(20,20,10,.12)';x.beginPath();x.ellipse(rn()*w,rn()*w,8+rn()*22,5+rn()*12,0,0,7);x.fill()}x.strokeStyle='rgba(0,0,0,.4)';for(let i=0;i<5;i++){x.beginPath();let a=rn()*w,b=rn()*w;x.moveTo(a,b);for(let k=0;k<8;k++){a+=rn()*20-6;b+=rn()*14-7;x.lineTo(a,b)}x.stroke()}}),
TG=rt(256,(x,w)=>{x.fillStyle='#dfe6d6';x.fillRect(0,0,w,w);for(let i=0;i<14000;i++){x.strokeStyle='rgba('+(150+rn()*105|0)+','+(190+rn()*65|0)+','+(120+rn()*90|0)+',.65)';x.lineWidth=1;const a=rn()*w,b=rn()*w;x.beginPath();x.moveTo(a,b);x.lineTo(a+rn()*3-1.5,b-3-rn()*5);x.stroke()}for(let i=0;i<24;i++){x.fillStyle='rgba(60,50,20,.07)';x.beginPath();x.ellipse(rn()*w,rn()*w,10+rn()*30,8+rn()*20,0,0,7);x.fill()}}),
TP=rt(256,(x,w)=>{x.fillStyle='#e2e2e2';x.fillRect(0,0,w,w);for(let i=0;i<16;i++){const v=205+rn()*40|0;x.fillStyle='rgb('+v+','+v+','+v+')';x.fillRect(i%4*64,(i>>2)*64,64,64)}nz(x,w,6000,150,255);x.strokeStyle='rgba(40,40,40,.65)';x.lineWidth=2;for(let i=0;i<=4;i++){x.beginPath();x.moveTo(i*64,0);x.lineTo(i*64,w);x.moveTo(0,i*64);x.lineTo(w,i*64);x.stroke()}});
sc.traverse(o=>{const m=o.isMesh&&o.material;if(!m)return;if(m.map)m.map.anisotropy=AN;if(m.map!==GR)return;const h=m.color.getHex(),t=h==0x55664a?TG:h==0x383838?TA:h==0x9a9a9a?TP:0;if(t){m.map=m.bumpMap=t;m.bumpScale=h==0x55664a?3:2;m.needsUpdate=true}});
/* небо с облаками */
const sk=dome.material.map.image,sx=sk.getContext('2d'),W=sk.width,H=sk.height,gg=sx.createLinearGradient(0,0,0,H);gg.addColorStop(0,'#5f8fcf');gg.addColorStop(.3,'#8fb4de');gg.addColorStop(.5,'#d3dadd');gg.addColorStop(.52,'#aeb8b6');gg.addColorStop(1,'#6a7468');sx.fillStyle=gg;sx.fillRect(0,0,W,H);
for(let i=0;i<90;i++){const cx=rn()*W,cy=H*(.12+rn()*.32),r=W*(.03+rn()*.07);for(let k=0;k<5;k++){const ox=cx+(rn()-.5)*r*1.6,oy=cy+(rn()-.5)*r*.35,rr=r*(.5+rn()*.6);for(const o of[-W,0,W]){const g=sx.createRadialGradient(ox+o,oy,0,ox+o,oy,rr);g.addColorStop(0,'rgba(255,255,255,.55)');g.addColorStop(1,'rgba(255,255,255,0)');sx.fillStyle=g;sx.fillRect(ox+o-rr,oy-rr,rr*2,rr*2)}}}
dome.material.map.needsUpdate=true;
/* отражения на глянцевых материалах */
const EM=[];
/* солнце, луна, звёзды */
const gl=(s,a)=>{const c=document.createElement('canvas');c.width=c.height=128;const x=c.getContext('2d'),g=x.createRadialGradient(64,64,0,64,64,64);s.forEach(([p,q])=>g.addColorStop(p,q));x.fillStyle=g;x.fillRect(0,0,128,128);return new T.Sprite(new T.SpriteMaterial({map:new T.CanvasTexture(c),blending:a?T.AdditiveBlending:T.NormalBlending,depthWrite:false,transparent:true,fog:false}))},
SS=gl([[0,'#fff'],[.12,'#fff6d0'],[.35,'rgba(255,210,140,.35)'],[1,'rgba(255,200,120,0)']],1),MS=gl([[0,'#fff'],[.4,'#eef'],[.5,'rgba(220,230,255,.5)'],[1,'rgba(200,220,255,0)']],1);SS.scale.setScalar(120);MS.scale.setScalar(26);
const sp2=new Float32Array(2100);for(let i=0;i<700;i++){const a=rn()*6.2832,e=Math.acos(rn()*.98),r=240;sp2[i*3]=Math.sin(e)*Math.cos(a)*r;sp2[i*3+1]=Math.cos(e)*r;sp2[i*3+2]=Math.sin(e)*Math.sin(a)*r}
const sg2=new T.BufferGeometry();sg2.setAttribute('position',new T.BufferAttribute(sp2,3));const ST=new T.Points(sg2,new T.PointsMaterial({color:0xffffff,size:1.8,sizeAttenuation:false,fog:false,transparent:true,depthWrite:false}));sc.add(SS,MS,ST);
/* дождь */
const RN3=1400,rp=new Float32Array(RN3*6),rg=new T.BufferGeometry();for(let i=0;i<RN3;i++){rp[i*6]=rp[i*6+3]=(rn()-.5)*36;rp[i*6+1]=rn()*22;rp[i*6+4]=rp[i*6+1]-.7;rp[i*6+2]=rp[i*6+5]=(rn()-.5)*36}
rg.setAttribute('position',new T.BufferAttribute(rp,3));const RL=new T.LineSegments(rg,new T.LineBasicMaterial({color:0xaabbcc,transparent:true,opacity:.35,fog:false,depthWrite:false}));RL.frustumCulled=false;sc.add(RL);
/* конус света фонарика */
const cg=new T.ConeGeometry(4.4,16,24,1,true);cg.translate(0,-8,0);cg.rotateX(Math.PI/2);const CO=new T.Mesh(cg,new T.MeshBasicMaterial({color:0xfff2cc,transparent:true,opacity:.06,blending:T.AdditiveBlending,depthWrite:false,side:T.DoubleSide,fog:false}));CO.position.set(.15,-.12,-.25);cam.add(CO);
const st=document.createElement('style');st.textContent='canvas{filter:contrast(1.06) saturate(1.12)}';document.head.append(st);
/* свет по времени суток */
const SD=new T.Vector3(),WM=new T.Color(0xd8855a),_g=gfx;gfx=function(dt,t){_g(dt,t);if(zn=='out'){const a=TOD*6.2832,d=SD.set(Math.cos(a)*.85,Math.max(.25,Math.sin(a)),.5).normalize().multiplyScalar(65);sun.position.set(P.x+d.x,d.y,P.z+d.z);sun.color.setHex(0xfff0d8).lerp(WM,(1-Math.min(1,Math.abs(Math.sin(a))*4))*.7)}};
let L3=performance.now()/1e3,RA=0,RT=90+rn()*120,RO=0,pe=null;const D=new T.Vector3();
(function t3(){requestAnimationFrame(t3);const n=performance.now()/1e3,dt=paused?0:Math.min(n-L3,.1);L3=n;const out=zn=='out',a=TOD*6.2832,s=Math.sin(a);
if(out!==pe){pe=out;EM.forEach(m=>m.reflectivity=out?.3:0)}
if(out){RT-=dt;if(RT<=0){RO=RO?0:(rn()<.4?1:0);RT=RO?50+rn()*70:100+rn()*160;if(RO)msg('Начался дождь',2500)}}
RA+=((out?RO:0)-RA)*Math.min(1,dt*.5);
D.set(Math.cos(a)*.85,s,.5).normalize();SS.position.copy(P).addScaledVector(D,225);MS.position.copy(P).addScaledVector(D,-225);ST.position.copy(P);
SS.visible=MS.visible=ST.visible=out;SS.material.opacity=Math.min(1,Math.max(0,s*3+.3))*(1-RA*.85);MS.material.opacity=Math.min(1,Math.max(0,-s*3))*(1-RA*.8);ST.material.opacity=Math.min(1,Math.max(0,-s*3))*(1-RA);
if(out&&RA>.02){sc.fog.density=.006+RA*.011;hemi.intensity*=1-RA*.3;sun.intensity*=1-RA*.6}
RL.visible=out&&RA>.03;if(RL.visible){RL.position.set(P.x,P.y-9,P.z);RL.material.opacity=.35*RA;const q=rg.attributes.position.array,k=dt*30;for(let i=0;i<RN3;i++){q[i*6+1]-=k;q[i*6+4]-=k;if(q[i*6+4]<-1){q[i*6+1]+=22;q[i*6+4]+=22}}rg.attributes.position.needsUpdate=true}
CO.visible=fl.visible;if(fl.visible)CO.material.opacity=.03+.012*fl.intensity}
)()}
/* ===== ДОПОЛНЕНИЕ 4: в режиме RTX машины на дороге едут ===== */
{const CV=[];sc.children.forEach(o=>{if(o.isGroup&&o.children.length==7&&o.position.y==0&&Math.abs(Math.abs(o.position.z)-2.8)<.01){const r=rects.find(q=>Math.abs(q[0]-(o.position.x-2.2))<.01&&Math.abs(q[2]-(o.position.z-1))<.01);CV.push({g:o,r,d:o.position.z<0?1:-1,s:6+Math.random()*2,cd:0})}});
let L4=performance.now()/1e3,on4=0;(function t4(){requestAnimationFrame(t4);const n=performance.now()/1e3,dt=paused?0:Math.min((n-L4),.1);L4=n;
if(GS.rtx){if(!on4){on4=1;CV.forEach(c=>c.g.rotation.y=c.d>0?0:Math.PI);if(zn=='out')msg('RTX: по дороге поехали машины. Не стой на проезжей части!',4000)}
for(const c of CV){const g=c.g;let x=g.position.x+c.d*c.s*dt;if(x>168)x=-168;if(x<-168)x=168;g.position.x=x;if(c.r){c.r[0]=x-2.2;c.r[1]=x+2.2}
c.cd-=dt;if(zn=='out'&&!dead&&c.cd<=0&&Math.abs(P.x-x)<2.5&&Math.abs(P.z-g.position.z)<1.5&&P.y<2.6){c.cd=1.6;hp-=30;msg('Тебя сбила машина!',2500);if(hp<=0)over('Тебя сбила машина.')}}}else on4=0})()}
/* ===== ДОПОЛНЕНИЕ 5: максимум в режиме RTX (свечение, блики солнца, фонари, фары) ===== */
{const gt=(()=>{const c=document.createElement('canvas');c.width=c.height=128;const x=c.getContext('2d'),g=x.createRadialGradient(64,64,0,64,64,64);g.addColorStop(0,'rgba(255,255,255,1)');g.addColorStop(.25,'rgba(255,255,255,.35)');g.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=g;x.fillRect(0,0,128,128);return new T.CanvasTexture(c)})(),
sm=c=>new T.SpriteMaterial({map:gt,color:c,blending:T.AdditiveBlending,depthWrite:false,transparent:true,opacity:0,fog:false}),LM=sm(0xffe0a0),HM=sm(0xfff4e0),TM=sm(0xff2a1a),
PM=new T.MeshBasicMaterial({map:gt,color:0xffd890,blending:T.AdditiveBlending,depthWrite:false,transparent:true,opacity:0,fog:false}),
sp=(m,z,p,x,y,zz)=>{const s=new T.Sprite(m);s.scale.setScalar(z);s.position.set(x,y,zz);p.add(s)},lamps=[],cars=[];
sc.traverse(o=>{if(o.isMesh&&o.material.isMeshBasicMaterial&&o.material.color.getHex()==0xfff0c0&&Math.abs(o.position.y-5.9)<.01)lamps.push(o.position.clone())});
sc.children.forEach(o=>{if(o.isGroup&&o.children.length==7&&o.position.y==0&&Math.abs(Math.abs(o.position.z)-2.8)<.01)cars.push(o)});
lamps.forEach(p=>{sp(LM,9,sc,p.x,p.y-.2,p.z);const q=new T.Mesh(new T.PlaneGeometry(13,13),PM);q.rotation.x=-Math.PI/2;q.position.set(p.x,.14,p.z);sc.add(q)});
cars.forEach(g=>{for(const z of[-.6,.6]){sp(HM,3.2,g,2.25,.72,z);sp(TM,1.7,g,-2.25,.78,z)}});
/* имитация bloom: уменьшенная копия кадра, размытая и наложенная через screen */
const bc=document.createElement('canvas'),bk=bc.getContext('2d');bc.width=bc.height=2;bc.style.cssText='position:fixed;inset:0;width:100%;height:100%;pointer-events:none;mix-blend-mode:screen;opacity:0;transition:opacity .5s;filter:blur(12px) brightness(.72) contrast(2.5) saturate(1.3)';R.domElement.after(bc);
let fr=0;const _r=R.render.bind(R);R.render=function(a,b){_r(a,b);if(GS.rtx&&fr++%3==0){const w=innerWidth>>3,h=innerHeight>>3;if(bc.width!=w){bc.width=w;bc.height=h}try{bk.drawImage(R.domElement,0,0,w,h)}catch(e){}}};
/* блик солнца */
const fl2=document.createElement('div');fl2.style.cssText='position:fixed;left:0;top:0;width:70vmin;height:70vmin;margin:-35vmin 0 0 -35vmin;pointer-events:none;mix-blend-mode:screen;opacity:0;background:radial-gradient(circle,rgba(255,244,210,.95),rgba(255,200,120,.3) 28%,transparent 65%)';const st2=document.createElement('div');st2.style.cssText='position:fixed;left:0;top:0;width:110vw;height:5px;margin:-2px 0 0 -55vw;pointer-events:none;mix-blend-mode:screen;opacity:0;background:linear-gradient(90deg,transparent,rgba(255,220,160,.8),transparent);filter:blur(2px)';document.body.append(fl2,st2);
const V=new T.Vector3(),D=new T.Vector3();
(function t5(){requestAnimationFrame(t5);const on=GS.rtx&&zn=='out',a=TOD*6.2832,s=Math.sin(a),nl=Math.min(1,Math.max(0,.5-s*2));
LM.visible=HM.visible=TM.visible=PM.visible=on;LM.opacity=nl*.9;PM.opacity=nl*.35;HM.opacity=.2+.7*nl;TM.opacity=.3+.6*nl;
bc.style.opacity=GS.rtx?.6:0;
let f=0;if(on){D.set(Math.cos(a)*.85,s,.5).normalize();V.copy(P).addScaledVector(D,225).project(cam);if(V.z<1&&D.y>0){f=Math.min(1,Math.max(0,1.25-Math.hypot(V.x,V.y)*.75))*Math.min(1,D.y*3+.2)*(1-Math.min(1,Math.max(0,(sc.fog.density-.006)/.011)))}}
fl2.style.opacity=st2.style.opacity=f?f*.85:0;if(f){const x=(V.x*.5+.5)*innerWidth,y=(-V.y*.5+.5)*innerHeight;fl2.style.transform=st2.style.transform='translate('+x+'px,'+y+'px)'}})()}

/* ===== ДОПОЛНЕНИЕ 8: RTX-модели машин (кузов с кривыми, лак, диски, фары, салон) ===== */
{const rn=_R,cv=(w,h,f)=>{const c=document.createElement('canvas');c.width=w;c.height=h;f(c.getContext('2d'),w,h);const t=new T.CanvasTexture(c);t.anisotropy=R.capabilities.getMaxAnisotropy();return t},
ENV=new T.CanvasTexture(dome.material.map.image),RF=[],PI=Math.PI;ENV.mapping=T.EquirectangularReflectionMapping;
const ev=(m,k)=>{m.envMap=ENV;m.combine=T.AddOperation;m.reflectivity=0;RF.push([m,k]);return m},
FL=cv(256,256,(x,w)=>{x.fillStyle='#f4f4f4';x.fillRect(0,0,w,w);for(let i=0;i<2600;i++){x.fillStyle=rn()<.6?'rgba(255,255,255,.95)':'rgba(0,0,0,.16)';x.fillRect(rn()*w,rn()*w,1,1)}}),
PL=cv(128,128,(x,w)=>{x.fillStyle='#888';x.fillRect(0,0,w,w);for(let i=0;i<2500;i++){const v=rn()*255|0;x.fillStyle='rgba('+v+','+v+','+v+',.5)';x.fillRect(rn()*w,rn()*w,2,2)}});
FL.wrapS=FL.wrapT=PL.wrapS=PL.wrapT=T.RepeatWrapping;
const paint=c=>ev(new T.MeshPhongMaterial({color:c,map:FL,bumpMap:PL,bumpScale:.5,shininess:220,specular:0xffffff}),1),
glass=ev(new T.MeshPhongMaterial({color:0x0a1218,transparent:true,opacity:.78,shininess:250,specular:0xffffff}),1.1),
chrome=ev(new T.MeshPhongMaterial({color:0xe4e4e4,shininess:300,specular:0xffffff}),1.5),
tire=new T.MeshPhongMaterial({color:0x121212,shininess:25,specular:0x222222}),dark=new T.MeshPhongMaterial({color:0x1a1a1c,shininess:40}),blk=new T.MeshBasicMaterial({color:0x050505}),
hl=new T.MeshBasicMaterial({color:0xfff6e0}),tl=new T.MeshBasicMaterial({color:0xff2418}),
sideM=new T.MeshPhongMaterial({map:cv(1024,134,(x,w,h)=>{x.fillStyle='rgba(0,0,0,.6)';[154,448,781].forEach(p=>x.fillRect(p-1,0,2,h*.88));x.fillStyle='rgba(255,255,255,.4)';x.fillRect(0,84,w,2);x.fillStyle='rgba(0,0,0,.28)';x.fillRect(0,87,w,3);x.fillStyle='rgba(0,0,0,.6)';x.fillRect(0,h*.88,w,h*.12);x.fillStyle='#ddd';[691,326].forEach(p=>x.fillRect(p,22,30,6));x.strokeStyle='rgba(0,0,0,.55)';x.beginPath();x.arc(80,38,8,0,7);x.stroke()}),transparent:true,shininess:60,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-2,side:T.DoubleSide}),
grM=new T.MeshPhongMaterial({map:cv(128,40,(x,w,h)=>{x.fillStyle='#0b0b0b';x.fillRect(0,0,w,h);x.fillStyle='#c8c8c8';for(let i=1;i<6;i++)x.fillRect(4,i*6,w-8,2)}),shininess:120});
const plate=()=>new T.MeshPhongMaterial({map:cv(128,32,(x,w,h)=>{x.fillStyle='#f2f2ea';x.fillRect(0,0,w,h);x.fillStyle='#1a4fb0';x.fillRect(0,0,14,h);x.fillStyle='#111';x.font='bold 21px monospace';x.fillText('AE '+(1000+rn()*8999|0)+' KO',20,23);x.strokeStyle='#222';x.strokeRect(1,1,w-2,h-2)}),shininess:80});
const ex=(sh,d,b)=>{const g=new T.ExtrudeGeometry(sh,{depth:d,bevelEnabled:true,bevelThickness:b,bevelSize:b,bevelSegments:3,curveSegments:8});g.translate(0,0,-d/2);return g},
S1=new T.Shape(),S2=new T.Shape();
S1.moveTo(-2.05,.34);S1.lineTo(2.05,.34);S1.lineTo(2.1,.58);S1.quadraticCurveTo(2.1,.78,1.8,.84);S1.lineTo(1.05,.93);S1.lineTo(-1.55,.95);S1.quadraticCurveTo(-2.1,.93,-2.1,.7);
S2.moveTo(-1.25,.92);S2.lineTo(-.85,1.5);S2.quadraticCurveTo(-.8,1.58,-.6,1.58);S2.lineTo(.35,1.58);S2.quadraticCurveTo(.5,1.58,.58,1.5);S2.lineTo(1.05,.92);
const GB=ex(S1,1.68,.06),GC=ex(S2,1.42,.03),cyl=(r,w,n)=>new T.CylinderGeometry(r,r,w,n).rotateX(PI/2),TG=cyl(.38,.24,28),RG=cyl(.27,.25,24),HG=cyl(.07,.28,12),AG=cyl(.47,.02,24),SP=new T.BoxGeometry(.5,.05,.04),
bx=(a,b,c)=>new T.BoxGeometry(a,b,c),pl=(a,b)=>new T.PlaneGeometry(a,b);
const wheel=sg=>{const g=new T.Group(),m=(ge,mt,z)=>{const o=new T.Mesh(ge,mt);o.position.z=z;g.add(o);return o};m(TG,tire,0).castShadow=true;m(RG,chrome,sg*.01);for(let i=0;i<5;i++)m(SP,dark,sg*.135).rotation.z=i*PI/5;m(HG,chrome,sg*.01);return g};
const cars=[];sc.children.forEach(o=>{if(o.isGroup&&o.children.length>=7&&o.position.y==0&&Math.abs(Math.abs(o.position.z)-2.8)<.01)cars.push(o)});
const kits=cars.map(g=>{const P1=paint(g.children[0].material.color.getHex()),k=new T.Group(),orig=g.children.slice(0,7),wh=[],
m=(ge,mt,x,y,z,cs)=>{const o=new T.Mesh(ge,mt);o.position.set(x,y,z);if(cs)o.castShadow=o.receiveShadow=true;k.add(o);return o};
m(GB,P1,0,0,0,1);m(GC,glass,0,0,0,0);m(bx(1.15,.06,1.5),P1,-.12,1.6,0,1);m(bx(3.9,.1,1.6),blk,0,.32,0);
[2.1,-2.1].forEach(x=>m(bx(.14,.06,1.7),dark,x,.36,0));
[1,-1].forEach(s=>{const g2=pl(4,.52);if(s<0)g2.scale(-1,1,1);const o=m(g2,sideM,0,.62,s*.906);if(s<0)o.rotation.y=PI;
 m(bx(.14,.1,.2),P1,.62,1.02,s*.98,1);m(bx(.09,.6,.03),blk,-.2,1.22,s*.745);m(bx(.3,.5,.55),dark,-.45,1.0,s*.38);m(bx(.08,.14,.4),hl,2.12,.68,s*.62);m(bx(.08,.12,.45),tl,-2.14,.62,s*.6)});
m(bx(.3,.28,1.3),dark,.65,1.0,0);const sw=m(new T.TorusGeometry(.13,.018,8,18),dark,.5,1.12,.33);sw.rotation.y=PI/2;
m(pl(1.1,.16),grM,2.18,.56,0).rotation.y=PI/2;m(pl(.52,.13),plate(),2.18,.4,0).rotation.y=PI/2;m(pl(.52,.13),plate(),-2.17,.45,0).rotation.y=-PI/2;
[[1.4,1],[1.4,-1],[-1.4,1],[-1.4,-1]].forEach(([x,s])=>{m(AG,blk,x,.38,s*.91);const w=wheel(s);w.position.set(x,.38,s*.88);k.add(w);wh.push(w)});
k.visible=false;g.add(k);return{g,k,orig,wh,lx:g.position.x}});
let prev=0;const _g8=gfx;gfx=function(dt,t){_g8(dt,t);const rtx=GS.rtx;
if(rtx!=prev){prev=rtx;kits.forEach(c=>{c.k.visible=!!rtx;c.orig.forEach(o=>o.visible=!rtx)})}
if(rtx){const s=Math.sin(TOD*6.2832),day=Math.min(1,Math.max(0,s*1.6+.35)),rf=zn=='out' ? (.12+.7*day) : .1;RF.forEach(([m,k])=>m.reflectivity=rf*k);
 kits.forEach(c=>{const x=c.g.position.x,dx=x-c.lx;c.lx=x;if(Math.abs(dx)<4)c.wh.forEach(w=>w.rotation.z-=Math.abs(dx)/.38)})}}}
/* ===== ДОПОЛНЕНИЕ 9: RTX-модели — скамейки, остановки, магазины, люди ===== */
try{const rn=_R,PI=Math.PI,AN=R.capabilities.getMaxAnisotropy(),KS=[],HI=[],RF=[],EM=[],
cv=(w,h,f)=>{const c=document.createElement('canvas');c.width=w;c.height=h;f(c.getContext('2d'),w,h);const t=new T.CanvasTexture(c);t.anisotropy=AN;t.wrapS=t.wrapT=T.RepeatWrapping;return t},
EN=new T.CanvasTexture(dome.material.map.image);EN.mapping=T.EquirectangularReflectionMapping;
const ev=(m,k)=>{m.envMap=EN;m.combine=T.AddOperation;m.reflectivity=0;RF.push([m,k||1]);return m},PM=o=>new T.MeshPhongMaterial(o),
em=(t,k,c)=>{const m=PM({map:t,emissiveMap:t,emissive:0xffffff,emissiveIntensity:k[0],color:c||0xffffff,shininess:30});EM.push([m,k]);return m},
lm=(c,k)=>{const m=PM({color:c,emissive:c,emissiveIntensity:k[0]});EM.push([m,k]);return m},
U={b:new T.BoxGeometry(1,1,1),c:new T.CylinderGeometry(1,1,1,10),t:new T.CylinderGeometry(1,.78,1,10),s:new T.SphereGeometry(1,12,8),h:new T.SphereGeometry(1,12,6,0,PI*2,0,PI*.55),o:new T.TorusGeometry(1,.14,6,14),p:new T.PlaneGeometry(1,1)},
Q4=new T.Quaternion(),E4=new T.Euler(),V4=new T.Vector3(),S4=new T.Vector3(),
pt=(g,x,y,z,c,rx,ry,rz,sx,sy,sz)=>[g,new T.Matrix4().compose(V4.set(x,y,z),Q4.setFromEuler(E4.set(rx||0,ry||0,rz||0)),S4.set(sx,sy,sz)),c],
bq=(x,y,z,w,h,d,c,rx,ry,rz)=>pt(U.b,x,y,z,c,rx,ry,rz,w,h,d),cq=(x,y,z,r,h,c,rx,ry,rz,kz)=>pt(U.c,x,y,z,c,rx,ry,rz,r,h,r*(kz||1)),
tq=(x,y,z,r,h,c,rx,ry,rz,kz)=>pt(U.t,x,y,z,c,rx,ry,rz,r,h,r*(kz||1)),sq=(r,x,y,z,c,kx,ky,kz)=>pt(U.s,x,y,z,c,0,0,0,r*(kx||1),r*(ky||1),r*(kz||1)),
hq=(x,y,z,r,c,rx,kx,ky,kz)=>pt(U.h,x,y,z,c,rx,0,0,r*kx,r*ky,r*kz),
MG=(L,vc)=>{const A=L.map(([g,m,c])=>{const q=g.index?g.toNonIndexed():g.clone();q.applyMatrix4(m);if(vc){const n=q.attributes.position.count,a=new Float32Array(n*3),k=new T.Color(c);for(let i=0;i<n;i++){a[i*3]=k.r;a[i*3+1]=k.g;a[i*3+2]=k.b}q.setAttribute('color',new T.BufferAttribute(a,3))}return q}),r=new T.BufferGeometry();
for(const k of vc?['position','normal','uv','color']:['position','normal','uv']){const s=A[0].attributes[k].itemSize,f=new Float32Array(A.reduce((a,q)=>a+q.attributes[k].array.length,0));let o=0;A.forEach(q=>{f.set(q.attributes[k].array,o);o+=q.attributes[k].array.length});r.setAttribute(k,new T.BufferAttribute(f,s))}return r},
mesh=(L,m,vc,cs)=>{const o=new T.Mesh(MG(L,vc),m);o.castShadow=cs!==0;o.receiveShadow=true;return o},
pl=(m,w,h,x,y,z,ry,rx)=>{const o=new T.Mesh(U.p,m);o.scale.set(w,h,1);o.position.set(x,y,z);o.rotation.set(rx||0,ry||0,0);return o},
GT=cv(64,64,(x,w)=>{const g=x.createRadialGradient(32,32,0,32,32,32);g.addColorStop(0,'rgba(255,255,255,1)');g.addColorStop(.3,'rgba(255,255,255,.3)');g.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=g;x.fillRect(0,0,w,w)}),
SPM=new T.SpriteMaterial({map:GT,color:0xffd890,blending:T.AdditiveBlending,depthWrite:false,transparent:true,opacity:0,fog:false}),
glow=(p,s,x,y,z)=>{const o=new T.Sprite(SPM);o.scale.setScalar(s);o.position.set(x,y,z);p.add(o)},
noise=(c,a)=>(x,w,h)=>{x.fillStyle=c;x.fillRect(0,0,w,h);for(let i=0;i<w*h/12;i++){const v=rn()*255|0;x.fillStyle='rgba('+v+','+v+','+v+','+a*rn()+')';x.fillRect(rn()*w,rn()*h,2,2)}},
CT=cv(128,128,noise('#aaa',.3)),WD=cv(128,128,(x,w,h)=>{x.fillStyle='#8a5a30';x.fillRect(0,0,w,h);for(let i=0;i<60;i++){x.strokeStyle='rgba('+(rn()<.5?'60,30,10':'200,140,80')+','+(.1+rn()*.25)+')';x.lineWidth=1+rn()*2;const y=rn()*h;x.beginPath();x.moveTo(0,y);x.bezierCurveTo(w*.3,y+rn()*8-4,w*.6,y+rn()*8-4,w,y+rn()*4-2);x.stroke()}}),
aluM=ev(PM({color:0xc9ced2,shininess:120,specular:0xffffff}),.8),dkM=PM({color:0x23262a,shininess:50,specular:0x444444}),
glM=ev(PM({color:0x9fc4d6,transparent:true,opacity:.24,shininess:220,specular:0xffffff,depthWrite:false}),1.6),
cnM=PM({map:CT,bumpMap:CT,bumpScale:1.5,color:0xd0d0cc,shininess:8}),vcM=PM({vertexColors:true,shininess:22,specular:0x222222}),
stM=PM({map:CT,bumpMap:CT,bumpScale:2,color:0x8a8780,shininess:14}),lampM=lm(0xfff0c0,[.6,2.2]);
/* --- скамейки: чугунные боковины, деревянные рейки, подлокотники, стяжка --- */
if(BN.length){const W=[],M=[];for(const z of[-.21,-.07,.07,.21])W.push(bq(0,.5,z,2.1,.045,.12,0xffffff));
for(const y of[.66,.79,.92])W.push(bq(0,y,-.27-(y-.5)*.12,2.1,.1,.03,0xffffff,-.12));
for(const s of[-1,1]){const x=s*.92;M.push(bq(x,.215,.2,.05,.43,.05),bq(x,.49,-.24,.05,1,.05,0,-.12),bq(x,.43,0,.05,.04,.5),bq(x,.72,.02,.06,.035,.52),bq(x,.58,.2,.04,.27,.04),bq(x,.01,.2,.08,.02,.1),bq(x,.01,-.18,.08,.02,.1),pt(U.o,x,.27,0,0,0,PI/2,0,.11,.11,.11),sq(.03,x,.745,.27,0));
 for(const z of[-.21,.21])M.push(sq(.014,s*1.03,.525,z,0))}
M.push(cq(0,.2,0,.014,1.84,0,0,0,PI/2));
const n=BN.length,wm=PM({map:WD,bumpMap:WD,bumpScale:1.4,shininess:45,specular:0x332211}),mm=ev(PM({color:0x1d2a24,shininess:100,specular:0x99aaaa}),.5),
iw=new T.InstancedMesh(MG(W),wm,n),im=new T.InstancedMesh(MG(M),mm,n),X=new T.Matrix4();
BN.forEach((b,i)=>{X.compose(V4.set(b.x,0,b.z),Q4.setFromEuler(E4.set(0,b.s>0?0:PI,0)),S4.set(b.w/2.1,1,1));iw.setMatrixAt(i,X);im.setMatrixAt(i,X);iw.setColorAt(i,new T.Color().setHSL(.07,.3,.7+rn()*.3));HI.push(...b.o)});
[iw,im].forEach(o=>{o.frustumCulled=false;o.castShadow=o.receiveShadow=true;o.visible=false;sc.add(o);KS.push(o)})}
/* --- остановки: каркас, стёкла, рекламный лайтбокс, расписание, знак маршрута, урна, тактильная плитка --- */
STP.forEach(S=>{const g=new T.Group(),A=[],GL=[],CN=[],DK=[];g.position.set(S.x,0,S.z);g.rotation.y=S.s>0?0:PI;
CN.push(bq(0,.05,.1,3.9,.1,2.3,0));
for(const x of[-1.5,1.5])for(const z of[-.68,.68])A.push(bq(x,1.25,z,.07,2.5,.07,0));
A.push(bq(0,2.54,0,3.5,.07,1.7,0,.04),bq(0,2.46,.86,3.5,.16,.04,0),cq(0,2.5,-.86,.035,3.5,0,0,0,PI/2),cq(1.6,1.25,-.8,.03,2.5,0),bq(0,.25,-.68,3,.05,.05,0),bq(0,2.35,-.68,3,.05,.05,0),bq(-.5,1.3,-.68,.04,2.1,.04,0),bq(.5,1.3,-.68,.04,2.1,.04,0),cq(-1.95,1.7,.8,.03,3.4,0));
GL.push(bq(0,1.3,-.68,3,2.1,.025,0));
for(const s of[-1,1]){GL.push(bq(s*1.5,1.3,0,.025,2.1,1.3,0));A.push(bq(s*1.5,.25,0,.05,.05,1.35,0),bq(s*1.5,2.35,0,.05,.05,1.35,0))}
DK.push(bq(1,1.3,-.6,.9,1.55,.1,0),bq(-.9,1.35,-.62,.66,.9,.05,0),bq(-1.95,3.1,.8,.56,.56,.03,0),cq(1.95,.35,.75,.17,.7,0),cq(1.95,.73,.75,.19,.05,0),cq(1.95,.5,.75,.19,.04,0));
const ad=cv(128,256,(x,w,h)=>{const q=x.createLinearGradient(0,0,0,h);q.addColorStop(0,'#2a6ad0');q.addColorStop(1,'#d03a8a');x.fillStyle=q;x.fillRect(0,0,w,h);x.fillStyle='#fff';x.font='bold 30px Oswald,system-ui,sans-serif';x.textAlign='center';x.fillText('ЛЕТО',w/2,70);x.fillText('УЖЕ',w/2,106);x.fillText('БЛИЗКО',w/2,142);x.fillStyle='#ffd23a';x.beginPath();x.arc(w/2,200,28,0,7);x.fill()}),
tt=cv(128,160,(x,w,h)=>{x.fillStyle='#f4f4ec';x.fillRect(0,0,w,h);x.fillStyle='#1a4fb0';x.fillRect(0,0,w,26);x.fillStyle='#fff';x.font='bold 16px system-ui';x.fillText('РАСПИСАНИЕ',8,19);x.fillStyle='#222';x.font='12px monospace';for(let i=0;i<9;i++)x.fillText('№'+(12+i%3*11)+'  '+(6+i)+':'+(i*7%6)+'0 '+(i*13%6)+'5',8,44+i*12);x.fillStyle='#c33';x.fillRect(8,150,112,3)}),
sg=cv(64,64,(x,w)=>{x.fillStyle='#1a4fb0';x.fillRect(0,0,w,w);x.fillStyle='#fff';x.fillRect(8,12,48,26);x.fillStyle='#1a4fb0';x.fillRect(11,15,12,10);x.fillRect(26,15,12,10);x.fillRect(41,15,12,10);x.fillStyle='#fff';x.font='bold 11px system-ui';x.fillText('12 · 23 · 34',6,54);x.beginPath();x.arc(18,42,3,0,7);x.arc(46,42,3,0,7);x.fill()}),
tc=cv(128,32,(x,w,h)=>{x.fillStyle='#d8b020';x.fillRect(0,0,w,h);x.fillStyle='#222';for(let i=0;i<16;i++)for(let j=0;j<3;j++){x.beginPath();x.arc(4+i*8,6+j*10,2.2,0,7);x.fill()}});
g.add(mesh(CN,cnM,0),mesh(A,aluM,0),mesh(GL,glM,0,0),mesh(DK,dkM,0));
g.add(pl(em(ad,[.4,1.2]),.74,1.36,1,1.3,-.545),pl(PM({map:tt,shininess:30}),.58,.8,-.9,1.35,-.59),pl(PM({map:sg,shininess:60}),.5,.5,-1.95,3.1,.8135),pl(PM({map:tc}),3.9,.4,0,.103,1.02,0,-PI/2),pl(lm(0xfff2cc,[.15,1.4]),2.8,.1,0,2.43,.5,0,PI/2));
glow(g,3.4,0,2.3,.3);g.visible=false;sc.add(g);KS.push(g);HI.push(...S.o)});
/* --- магазины: новый фасад — пилястры, карниз, лайтбокс-вывеска, витрины с интерьером, дверь, навес, клумбы --- */
const BR={'БТА':['#14213d','#ffd23a','#ffffff','🎒'],'LambARDd':['#27381f','#e8f0d0','#c8a030','🪖'],'Четверочка':['#c8202a','#ffffff','#ffd23a','🛒'],'Мебель':['#3a2412','#f0d9a8','#c8883a','🛋️']},
PA={'БТА':['#888','#e8c030','#335533','#ddd','#c33'],'LambARDd':['#556b2f','#3a4a2a','#888','#a07a20'],'Четверочка':['#d33','#fc3','#3a9','#963','#39f','#eee'],'Мебель':['#8a5a2a','#c89a5a','#5a3a1a','#d8c8a8','#3a5a8a']},
PV=cv(256,256,(x,w)=>{x.fillStyle='#74726c';x.fillRect(0,0,w,w);for(let i=0;i<8;i++)for(let j=0;j<8;j++){const v=130+rn()*34|0;x.fillStyle='rgb('+v+','+(v-2)+','+(v-7)+')';x.fillRect(i*32+1,j*32+1,30,30)}});PV.repeat.set(3.65,.8);
const inT=(n,pal)=>cv(512,256,(x,w,h)=>{const q=x.createLinearGradient(0,0,0,h);q.addColorStop(0,'#fff6dc');q.addColorStop(.7,'#e8d4a8');q.addColorStop(1,'#8a7a60');x.fillStyle=q;x.fillRect(0,0,w,h);
 if(n=='Мебель'){for(let i=0;i<4;i++){const c=pal[rn()*pal.length|0];x.fillStyle=c;if(i%2){x.fillRect(30+i*120,150,100,60);x.fillRect(24+i*120,120,112,40)}else{x.fillRect(40+i*120,50,80,160);x.fillStyle='rgba(0,0,0,.35)';x.fillRect(80+i*120,50,2,160)}}}
 else for(let r=0;r<4;r++){const y=40+r*52;x.fillStyle='#5a4630';x.fillRect(0,y+34,w,6);for(let i=0;i<22;i++){x.fillStyle=pal[rn()*pal.length|0];const bh=18+rn()*14;x.fillRect(6+i*23+rn()*3,y+34-bh,14+rn()*12,bh);x.fillStyle='rgba(255,255,255,.35)';x.fillRect(6+i*23,y+34-bh,3,bh)}}
 x.fillStyle='rgba(255,255,230,.95)';for(let i=0;i<4;i++){x.beginPath();x.ellipse(64+i*128,6,50,9,0,0,7);x.fill()}}),
dlT=cv(128,256,(x,w,h)=>{const q=x.createLinearGradient(0,0,0,h);q.addColorStop(0,'#fff0c8');q.addColorStop(1,'#6a5a40');x.fillStyle=q;x.fillRect(0,0,w,h);x.fillStyle='rgba(0,0,0,.25)';x.fillRect(40,60,48,196)}),
opT=cv(128,48,(x,w,h)=>{x.fillStyle='#061;';x.fillStyle='#0b2a14';x.fillRect(0,0,w,h);x.strokeStyle='#4f8';x.lineWidth=3;x.strokeRect(3,3,w-6,h-6);x.fillStyle='#7fa';x.font='bold 24px system-ui';x.textAlign='center';x.fillText('ОТКРЫТО',w/2,32)}),
blT=cv(128,128,(x,w,h)=>{x.fillStyle='#22302a';x.fillRect(0,0,w,h);x.fillStyle='#fff';x.font='bold 22px system-ui';x.textAlign='center';x.fillText('СКИДКИ',w/2,50);x.fillStyle='#ffd23a';x.font='bold 40px system-ui';x.fillText('−20%',w/2,98)});
SHP.forEach(S=>{const n=S.n,[b0,f0,a0,ic]=BR[n],pal=PA[n],cc=new T.Color(S.col),cs='#'+cc.getHexString(),g=new T.Group(),PLS=[],STN=[],AL=[],DKL=[],GLL=[],VC=[],LP=[];
g.position.set(S.x,0,12);g.rotation.y=PI;
const tint=cc.clone().lerp(new T.Color(0xffffff),.4),mPl=PM({map:CT,bumpMap:CT,bumpScale:1.2,color:tint,shininess:8}),
sT=cv(1024,192,(x,w,h)=>{x.fillStyle=b0;x.fillRect(0,0,w,h);const q=x.createLinearGradient(0,0,0,h);q.addColorStop(0,'rgba(255,255,255,.2)');q.addColorStop(.5,'rgba(255,255,255,0)');q.addColorStop(1,'rgba(0,0,0,.35)');x.fillStyle=q;x.fillRect(0,0,w,h);x.strokeStyle=a0;x.lineWidth=8;x.strokeRect(14,14,w-28,h-28);x.lineWidth=2;x.strokeRect(28,28,w-56,h-56);x.fillStyle=f0;x.font='bold 112px Oswald,system-ui,sans-serif';x.textAlign='center';x.textBaseline='middle';x.shadowColor='rgba(0,0,0,.6)';x.shadowBlur=8;x.fillText(n,w/2,h/2+6);x.font='84px system-ui';x.fillText(ic,100,h/2+6);x.fillText(ic,w-100,h/2+6)}),
aw=cv(64,16,(x,w,h)=>{x.fillStyle=cs;x.fillRect(0,0,w,h);x.fillStyle='#f3ecdc';x.fillRect(w/2,0,w/2,h)}),
vl=cv(128,40,(x,w,h)=>{for(let i=0;i<4;i++){x.fillStyle=i%2?'#f3ecdc':cs;x.beginPath();x.moveTo(i*32,0);x.lineTo(i*32+32,0);x.lineTo(i*32+32,h-14);x.arc(i*32+16,h-14,16,0,PI);x.closePath();x.fill()}});
aw.repeat.set(7,1);vl.repeat.set(3.5,1);
STN.push(bq(0,.45,.14,14.3,.9,.28,0),bq(0,.08,.95,3.5,.16,1.4,0),bq(0,.17,.55,3.1,.12,.6,0));
PLS.push(bq(0,6.05,.25,14.9,.22,.5,0),bq(0,6.27,.35,15.1,.14,.7,0),bq(0,5.88,.17,14.5,.1,.34,0));
for(const x of[-6.8,6.8]){PLS.push(bq(x,3.5,.16,.5,5.2,.32,0),bq(x,.98,.2,.66,.16,.4,0),bq(x,5.75,.2,.66,.22,.4,0));AL.push(cq(x*1.05,3,-.05,.055,6,0),bq(x,4,.35,.1,.1,.3,0));LP.push([x,4,.5])}
for(const x of[-4.2,4.2]){STN.push(bq(x,.93,.2,4.1,.12,.42,0),bq(x,3.2,.16,4,.22,.3,0));
 AL.push(bq(x,3.05,.12,3.8,.08,.1,0),bq(x,1.0,.12,3.8,.08,.1,0),bq(x-1.9,2.02,.12,.08,2.1,.1,0),bq(x+1.9,2.02,.12,.08,2.1,.1,0),bq(x-.63,2.02,.12,.05,2,.08,0),bq(x+.63,2.02,.12,.05,2,.08,0));
 GLL.push(bq(x,2.02,.1,3.6,2,.03,0));VC.push(bq(x,1.3,.3,3.4,.04,.35,0x8a5a30));
 g.add(pl(em(inT(n,pal),[.35,.8],0x8a8a8a),3.6,2,x,2.02,.035))}
for(const x of[-1.2,1.2])AL.push(bq(x,1.5,.14,.1,3,.12,0));
AL.push(bq(0,3,.14,2.5,.1,.12,0),bq(0,1.5,.14,.06,3,.1,0),cq(-.2,1.45,.26,.018,.8,0),cq(.2,1.45,.26,.018,.8,0),bq(-.6,.2,.16,1,.3,.03,0),bq(.6,.2,.16,1,.3,.03,0));
GLL.push(bq(-.6,1.55,.1,1.05,2.8,.03,0),bq(.6,1.55,.1,1.05,2.8,.03,0));
DKL.push(bq(0,5.05,.3,9.6,2,.4,0),bq(-.4,3.5,.22,.08,.08,.5,0));
for(const x of[-6,-3,3,6])VC.push(cq(x,.4,2.9,.06,.8,0x2a2a2e),cq(x,.62,2.9,.064,.08,0xeeeeee));
VC.push(cq(5.6,.4,1.1,.2,.8,0x2a3a32),cq(5.6,.82,1.1,.22,.05,0x1a1a1a));
for(const x of[-2.3,2.3]){VC.push(tq(x,.3,.65,.36,.6,0x9a9a94),cq(x,.58,.65,.33,.04,0x2a1a10));for(let k=0;k<6;k++)VC.push(sq(.16+rn()*.1,x+rn()*.4-.2,.8+rn()*.35,.65+rn()*.3-.15,[0x2f6a2a,0x3f7a34,0x4a8a3a][k%3]));for(let k=0;k<4;k++)VC.push(sq(.04,x+rn()*.5-.25,1.05+rn()*.2,.65+rn()*.4-.2,[0xff5a8a,0xffd23a,0xffffff,0xff7a2a][k]))}
if(n=='Четверочка')for(const x of[4.2,5.3])VC.push(bq(x,.2,1.3,.9,.4,.6,0x8a5a2a),...[0,1,2,3,4].map(k=>sq(.11,x-.3+k*.15,.46,1.3+(k%2-.5)*.2,[0xcc2a1a,0xf08a1a,0x7ab04a][k%3])));
else if(n=='LambARDd'){for(let i=0;i<5;i++)VC.push(sq(.3,-5.5+i*.55,.14,1.4,0xb09a6a,1,.5,.75));for(let i=0;i<4;i++)VC.push(sq(.3,-5.2+i*.55,.38,1.4,0xa8926a,1,.5,.75));VC.push(bq(5.2,.3,1.4,.9,.6,.6,0x4a5a2a))}
else if(n=='БТА')for(let i=0;i<4;i++)VC.push(bq(-5.5+i*.5,.3,1.4,.4,.55,.22,0xc02a1a),cq(-5.5+i*.5,.62,1.4,.05,.07,0xe8c030));
else{const f=(k,ox)=>FUR[k][2]((w,h,d,c,x,y,z)=>VC.push(bq(ox+x,y+h/2,1.5+z,w,h,d,c)));f('Диван',-5.2);f('Кресло',5.4);f('Лампа',3.4)}
g.add(mesh(PLS,mPl,0),mesh(STN,stM,0),mesh(AL,aluM,0),mesh(DKL,dkM,0),mesh(GLL,glM,0,0),mesh(VC,vcM,1));
g.add(mesh([bq(0,.05,1.65,14.6,.1,3.2,0)],PM({map:PV,bumpMap:PV,bumpScale:1.5,color:0xdddddd,shininess:20}),0));
g.add(pl(em(sT,[.3,1.1],0xb0b0b0),9.1,1.65,0,5.05,.505),pl(em(dlT,[.4,.6],0x999999),2.3,2.9,0,1.5,.035),pl(em(opT,[.6,1.5]),.8,.3,-1.85,2.1,.14),pl(PM({map:blT}),.46,.46,2.1,.5,2.225,-.3));g.add(mesh([bq(2.1,.4,2.2,.55,.8,.04,0x7a5a30,0,-.3)],vcM,1));
g.add(mesh([bq(0,3.65,1.1,13.6,.06,2.3,0,.27)],PM({map:aw,shininess:30}),0));
{const v=new T.Mesh(U.p,PM({map:vl,transparent:true,alphaTest:.5,side:T.DoubleSide,shininess:20}));v.scale.set(13.6,.42,1);v.position.set(0,3.16,2.2);v.castShadow=true;g.add(v)}
g.add(mesh([-6,-3,0,3,6].map(x=>bq(x,3.42,1.1,.04,.04,2.3,0,.27)),aluM,0));
if(n!='Мебель')[-2.7,2.7].forEach((x,k)=>{['Консервы','Вода','Лимонад','Молоко','Чипсы'].forEach((nm,i)=>{const it=MD[nm]();it.scale.setScalar(1.15);it.position.set(x*1.55-1.5+i*.7,1.32,.3);g.add(it)})});
for(const[x,y,z]of LP){g.add(mesh([sq(.09,x,y+.15,z,0)],lampM,0,0));glow(g,2.6,x,y+.15,z)}
g.visible=false;sc.add(g);KS.push(g);HI.push(...S.o)});
/* --- люди: одежда со складками, обувь, руки с кистями, причёски, лица, аксессуары --- */
PPL.forEach(G=>{const u=G.userData,o=u.o,s=o.sit,gr=o.gran,f=o.f,y0=s?.62:.95,H=gr?.46:.6,hy=y0+H+.18,sk=[0xe3b896,0xd9a888,0xf0c8a4,0xb98a68][rn()*4|0],sk2=new T.Color(sk).multiplyScalar(.9).getHex(),
cop=o.c==0x1f3a6a,wk=o.hint=='Продавец',cl=gr?[0x7a3b6a,0x5a6a3a,0x6a4a3a,0x3a5a7a][rn()*4|0]:o.c,pn=gr?0x4a3a4a:cop?0x14243f:[0x2a2e38,0x3a3a44,0x4a4030,0x22303a][rn()*4|0],
dk=new T.Color(cl).multiplyScalar(.62).getHex(),hc=gr?0xcfcfcf:f?[0x4a2a14,0x2a1a10,0x8a5a2a,0xb08a3a][rn()*4|0]:[0x2a1a10,0x4a3a2a,0x1a1a1a,0x6a4a2a][rn()*4|0],
sh=[0x222222,0x3a2a1a,0x1a1a1a,0xeeeeee][rn()*4|0],sf=[0xb03a3a,0x3a5a9a,0xc8a030,0x7a7a7a][rn()*4|0],ir=[0x3a2a1a,0x2a5a8a,0x3a6a3a][rn()*3|0],B=[];
B.push(tq(0,y0+H/2,0,.2,H,cl,0,0,0,.7),sq(.085,-.205,y0+H-.045,0,cl),sq(.085,.205,y0+H-.045,0,cl),sq(.2,0,y0+H-.1,.01,cl,1,.35,.62),cq(0,y0+.025,0,.16,.05,dk,0,0,0,.72),cq(0,y0+.07,0,.158,.045,0x151515,0,0,0,.72),bq(0,y0+.07,.118,.05,.04,.012,0xc8a030),
 bq(-.05,y0+H,.105,.075,.03,.07,dk,.5,.35,0),bq(.05,y0+H,.105,.075,.03,.07,dk,.5,-.35,0),cq(0,y0+H+.04,0,.05,.1,sk));
if(!f&&!gr)B.push(bq(0,y0+H/2,.122,.014,H*.9,.016,0x2a2a2a));
B.push(sq(.13,0,hy,0,sk,.92,1.08,.95),sq(.1,0,hy-.065,.035,sk,.9,.8,.9),sq(.026,0,hy-.02,.125,sk2),bq(0,hy-.07,.123,.045,.009,.012,0x9a4a42));
for(const q of[-1,1])B.push(sq(.04,q*.125,hy,0,sk,.5,1,.8),sq(.02,q*.045,hy+.02,.117,0xf4f4f0,1,.8,.5),sq(.011,q*.045,hy+.02,.13,ir,1,1,.5),sq(.005,q*.045,hy+.02,.137,0x050505),bq(q*.045,hy+.055,.122,.055,.011,.012,gr?0xbbbbbb:hc,0,0,q*.1));
if(gr){B.push(hq(0,hy+.01,-.005,.145,sf,-.15,1,1.05,1.05),sq(.125,0,hy-.04,-.05,sf,.95,1.05,.85),sq(.045,0,hy-.115,.09,sf),bq(0,hy+.06,.118,.14,.03,.02,0xd0d0d0),bq(0,hy+.025,.135,.03,.006,.006,0x333333),cq(.2,.45,.33,.013,.9,0x5a3a1e),pt(U.o,.22,.92,.33,0x5a3a1e,0,0,0,.04,.04,.04));
 for(const q of[-1,1])B.push(sq(.06,q*.1,hy-.09,.02,sf,.6,1,.8),pt(U.o,q*.045,hy+.02,.134,0x333333,0,0,0,.032,.032,.032),sq(.022,q*.075,hy-.035,.105,0xe59a94,1,.7,.4))}
else{B.push(hq(0,hy+.012,-.008,.14,hc,-.28,1,1.02,1.03),sq(.115,0,hy-.03,-.06,hc,1,1.05,.9));
 if(f)B.push(tq(0,hy-.12,-.075,.115,.34,hc,0,0,0,.6),sq(.05,-.12,hy-.07,0,hc,.6,1.6,.9),sq(.05,.12,hy-.07,0,hc,.6,1.6,.9),bq(0,hy+.075,.11,.2,.04,.04,hc,.4));
 else B.push(bq(-.125,hy-.03,.02,.02,.08,.05,hc),bq(.125,hy-.03,.02,.02,.08,.05,hc))}
if(cop)B.push(bq(0,y0+H-.2,.135,.035,.22,.01,0x050505),bq(.1,y0+H-.12,.14,.04,.05,.01,0xd8c050),bq(-.17,y0+H-.1,.12,.04,.08,.03,0x111111),bq(.18,y0+.04,.04,.06,.14,.1,0x151515));
if(wk)B.push(bq(0,y0+H*.42,.15,.3,H*.8,.02,0xf2f2f2),bq(.08,y0+H-.14,.16,.07,.035,.01,0xffffff),bq(.08,y0+H-.14,.166,.07,.008,.01,0xcc2222));
if(!gr&&!cop&&!wk&&!s&&rn()<.4)B.push(bq(0,y0+H-.14,-.19,.28,.34,.13,[0x3a5a3a,0x7a2a2a,0x2a3a5a][rn()*3|0]),bq(-.1,y0+H-.01,0,.035,.03,.3,dk),bq(.1,y0+H-.01,0,.035,.03,.3,dk));
if(gr&&!s)B.push(cq(0,y0-.2,0,.22,.4,pn,0,0,0,.85));
if(s){B.push(bq(0,.66,.2,.36,.14,.44,pn));for(const q of[-1,1])B.push(cq(q*.1,.62,.28,.085,.5,pn,PI/2),tq(q*.1,.28,.52,.065,.5,pn),bq(q*.1,.045,.6,.11,.07,.24,sh),bq(q*.1,.012,.6,.115,.025,.26,0x222222),tq(q*.22,y0+H-.16,.15,.05,.4,cl,-.9),sq(.045,q*.2,y0+H-.29,.31,sk))}
const bd=mesh(B,vcM,1);G.add(bd);KS.push(bd);HI.push(...u.OB);
if(!s)u.LG.forEach(L=>{const l=[tq(0,-.43,0,.082,.86,pn),cq(0,-.82,0,.068,.05,new T.Color(pn).multiplyScalar(.7).getHex()),bq(0,-.86,.03,.105,.06,.22,sh),bq(0,-.885,.05,.115,.03,.27,0x222222),sq(.055,0,-.86,.15,sh,1,.7,1.2),bq(0,-.83,.02,.05,.01,.08,0xeeeeee)];if(gr)l.shift(),l.unshift(tq(0,-.45,0,.07,.9,0xe8e0d0));const m=mesh(l,vcM,1);L.add(m);KS.push(m)});
if(!s)for(const q of[-1,1]){const A=u.AR[q];if(!A)continue;const m=mesh([tq(0,-.24,0,.055,.5,cl),cq(0,-.47,0,.058,.04,gr?0xf4f4f4:dk),sq(.045,0,-.54,0,sk),sq(.018,.03,-.52,.03,sk),bq(0,-.57,.005,.05,.06,.03,sk)],vcM,1);A.add(m);KS.push(m)}});
/* --- переключение: RTX показывает киты, обычный режим — оригиналы --- */
let pr=-1;const _g9=gfx;gfx=function(dt,t){_g9(dt,t);try{const r=GS.rtx?1:0;
if(r!=pr){pr=r;KS.forEach(k=>k.visible=!!r);HI.forEach(m=>m.visible=!r)}
if(r){const s=Math.sin(TOD*6.2832),day=Math.min(1,Math.max(0,s*1.6+.35)),nl=Math.min(1,Math.max(0,.5-s*2)),rf=zn=='out'?.12+.7*day:.1;RF.forEach(([m,k])=>m.reflectivity=rf*k);EM.forEach(([m,k])=>m.emissiveIntensity=k[0]+k[1]*nl);SPM.opacity=nl*.85}}catch(e){}}}catch(e){console.error('RTX9',e)}

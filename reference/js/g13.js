/* ===== ДОПОЛНЕНИЕ 13: дневной RTX как на референсе — тёплое низкое солнце, пятна тени от крон, холодная тень, сочная зелень ===== */
{const DP={value:0},SDv={value:new T.Vector2(1.2,.6)},GOLD=new T.Color(0xffd9a0),HB=new T.Color(0xb2d2ff),GG=new T.Color(0x6e9444),
GL=`uniform float uDp;uniform vec2 uSd;
float h1(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}
float n1(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(h1(i),h1(i+vec2(1.,0.)),f.x),mix(h1(i+vec2(0.,1.)),h1(i+vec2(1.,1.)),f.x),f.y);}
void main() {`,
FR=`if(uDp>.001){vec3 wp=(-vViewPosition-viewMatrix[3].xyz)*mat3(viewMatrix);vec2 q=wp.xz-wp.y*uSd;
float l=n1(q*1.4)*.55+n1(q*3.3)*.3+n1(q*7.7)*.15,c=smoothstep(.42,.6,n1(q*.085+7.)),d=c*(1.-smoothstep(.44,.6,l))*uDp;
gl_FragColor.rgb*=mix(vec3(1.),vec3(.55,.68,.95),d)*mix(vec3(1.),vec3(1.1,1.04,.9),(1.-d)*uDp*.55);}
#include <tonemapping_fragment>`,
ob=sh=>{sh.uniforms.uDp=DP;sh.uniforms.uSd=SDv;sh.fragmentShader=sh.fragmentShader.replace('void main() {',GL).replace('#include <tonemapping_fragment>',FR)},
patch=m=>{if(m.userData.dp||!m.isMeshPhongMaterial)return;m.userData.dp=1;m.onBeforeCompile=ob;m.needsUpdate=true};
sc.traverse(o=>{if(o.isMesh)[].concat(o.material).forEach(patch)});
/* --- реалистичная трава: пучки из 5 изогнутых травинок вокруг игрока, ветер, плавное исчезновение вдаль, ромашки --- */
let gr=null,fw=null,gx=1e9,gz=1e9,rebuild=()=>{};const WT={value:0},PC={value:new T.Vector2()},cones=[];
sc.traverse(o=>{if(o.isInstancedMesh&&o.geometry.type=='ConeGeometry'&&o.geometry.parameters.height==.45)cones.push(o)});
try{const rnd=Math.random,pos=[],col=[],idx=[];let v=0;
for(let b=0;b<7;b++){const a=b*.9+rnd()*.5,r=.03+rnd()*.14,ox=Math.cos(a)*r,oz=Math.sin(a)*r,h=.32+rnd()*.28,w=.03+rnd()*.014,ya=rnd()*6.28,cx=Math.cos(ya),cz=Math.sin(ya),ln=.12+rnd()*.25,sh=.8+rnd()*.4;
[[w,0,0,[.12,.22,.07]],[w*.75,.5,.3,[.3,.5,.13]],[0,1,1,[.55,.72,.25]]].forEach(([hw,f,l,c],k)=>{const px=ox-cz*l*ln*h,pz=oz+cx*l*ln*h,y=f*h;
if(k<2){pos.push(px-cx*hw,y,pz-cz*hw,px+cx*hw,y,pz+cz*hw);col.push(c[0]*sh,c[1]*sh,c[2]*sh,c[0]*sh,c[1]*sh,c[2]*sh)}else{pos.push(px,y,pz);col.push(c[0]*sh,c[1]*sh,c[2]*sh)}});
idx.push(v,v+1,v+2,v+1,v+3,v+2,v+2,v+3,v+4);v+=5}
const g=new T.BufferGeometry();g.setAttribute('position',new T.Float32BufferAttribute(pos,3));g.setAttribute('normal',new T.Float32BufferAttribute(pos.map((q,i)=>i%3==1?1:0),3));g.setIndex(idx);
const gm=new T.MeshPhongMaterial({side:T.DoubleSide,specular:0,shininess:8,emissive:0x16280a});gm.userData.dp=1;
gm.onBeforeCompile=sh=>{ob(sh);sh.uniforms.uWT=WT;sh.uniforms.uPc=PC;
sh.vertexShader=sh.vertexShader.replace('void main() {','uniform float uWT;uniform vec2 uPc;varying vec3 vGc;\nvoid main() {').replace('#include <begin_vertex>','#include <begin_vertex>\nvec3 ip=instanceMatrix[3].xyz;float wv=sin(uWT*1.7+ip.x*.45+ip.z*.3)*.6+sin(uWT*3.1+ip.x*.9-ip.z*.7)*.3;transformed.x+=wv*.1*position.y;transformed.z+=wv*.06*position.y;transformed*=1.-smoothstep(15.,23.,distance(ip.xz,uPc));float hy=clamp(position.y/.5,0.,1.),hv=fract(sin(dot(ip.xz,vec2(12.9898,78.233)))*43758.5453);vGc=mix(mix(vec3(.2,.36,.09),vec3(.36,.6,.16),clamp(hy*2.,0.,1.)),vec3(.62,.8,.28),clamp(hy*2.-1.,0.,1.))*mix(vec3(.82,.9,.7),vec3(1.2,1.1,1.),hv);');
sh.fragmentShader=sh.fragmentShader.replace('void main() {','varying vec3 vGc;\nvoid main() {').replace('#include <color_fragment>','diffuseColor.rgb*=vGc;').replace('#include <normal_fragment_begin>','#include <normal_fragment_begin>\nnormal=normalize((viewMatrix*vec4(0.,1.,0.,0.)).xyz);')};
const N=8000,M=700,CELL=.5,RD=24,O=new T.Object3D(),C=new T.Color(),hs=(a,b)=>{const s=Math.sin(a*127.1+b*311.7)*43758.5453;return s-Math.floor(s)};
O.rotation.order='YXZ';
gr=[0,1,2,3,4,5,6,7].map(()=>{const q=new T.InstancedMesh(g,gm,2000);q.count=0;q.frustumCulled=false;q.receiveShadow=true;q.userData.ck=1;sc.add(q);return q});
fw=new T.InstancedMesh(new T.CircleGeometry(.035,6),new T.MeshLambertMaterial({color:0xffffff,emissive:0x444444,side:T.DoubleSide}),M);fw.count=0;fw.frustumCulled=false;fw.userData.ck=1;sc.add(fw);
rebuild=()=>{gx=P.x;gz=P.z;const k=[0,0,0,0,0,0,0,0];let m=0;const i0=Math.floor((P.x-RD)/CELL),i1=Math.ceil((P.x+RD)/CELL),j0=Math.floor((P.z-RD)/CELL),j1=Math.ceil((P.z+RD)/CELL);
for(let i=i0;i<=i1;i++)for(let j=j0;j<=j1;j++){const x=(i+hs(i,j))*CELL,z=(j+hs(j+9.1,i-3.7))*CELL;
if(Math.abs(x)>188||Math.abs(z)>188||Math.abs(z)<9.5||(x-P.x)*(x-P.x)+(z-P.z)*(z-P.z)>RD*RD)continue;const s8=Math.floor((Math.atan2(z-P.z,x-P.x)+Math.PI)/.7853982)&7;if(k[s8]>=2000||!okp(x,z))continue;
const r=hs(i*1.7,j*2.3);O.position.set(x,0,z);O.rotation.set(0,r*40,0);O.scale.set(.8+r*.6,.7+hs(j,i)*.9,.8+r*.6);O.updateMatrix();gr[s8].setMatrixAt(k[s8]++,O.matrix);
if(r>.93&&m<M){O.position.set(x+.1,.2+hs(i,j+2)*.2,z);O.rotation.set(-1.3+hs(j,i)*.4,r*50,0);O.scale.setScalar(.8+r*.5);O.updateMatrix();fw.setMatrixAt(m,O.matrix);fw.setColorAt(m,C.setHex(hs(j,i+7)>.8?0xffe27a:0xffffff));m++}}
gr.forEach((q,s)=>{q.count=k[s];q.instanceMatrix.needsUpdate=true});fw.count=m;fw.instanceMatrix.needsUpdate=true;if(fw.instanceColor)fw.instanceColor.needsUpdate=true};
gr.forEach(q=>q.visible=true);fw.visible=true}catch(e){console.warn('RTX13 трава',e);if(gr)sc.remove(...gr);if(fw)sc.remove(fw);gr=fw=null}
const FV=new T.Vector3(),GRS=()=>{if(!gr)return;const on=GS.rtx&&zn=='out'&&!Q.lite;if(on){if((P.x-gx)*(P.x-gx)+(P.z-gz)*(P.z-gz)>36)rebuild();WT.value=performance.now()/1000%628.3;PC.value.set(P.x,P.z)}
if(gr[0].userData.on!==on){gr[0].userData.on=on;fw.visible=on;cones.forEach(c=>c.visible=!on);if(!on)gr.forEach(q=>q.visible=false)}
if(on){cam.getWorldDirection(FV);const fa=Math.atan2(FV.z,FV.x),hf=Math.atan(Math.tan(cam.fov*.0087266)*cam.aspect)+.7;gr.forEach((q,s)=>{let d=Math.abs(-Math.PI+(s+.5)*.7853982-fa)%6.2831853;if(d>Math.PI)d=6.2831853-d;q.visible=FV.y<-.7||d<hf+.3927})}};
/* если шейдер не собрался — откатываем пятна тени, остальное работает */
try{R.compile(sc,cam);if(R.info.programs.some(p=>p.diagnostics&&p.diagnostics.runnable===false))sc.traverse(o=>{if(o.isMesh)[].concat(o.material).forEach(m=>{if(m.userData.dp){m.onBeforeCompile=()=>{};m.needsUpdate=true}})})}catch(e){console.warn('RTX13',e)}
if(gr)gr.forEach(q=>q.visible=false),fw.visible=false;
/* --- невидимая оптимизация (все режимы графики): тени обновляются ~35 раз/с, а статичный декор режется по кускам карты и рисуется только в поле зрения --- */
R.shadowMap.autoUpdate=false;let st=-1e9,sx=1e9,sz=1e9,fr13=0;const CK=new Map();
const chunk=o=>{const g0=o.geometry;if(!g0.boundingSphere)g0.computeBoundingSphere();const bs=g0.boundingSphere,a=o.instanceMatrix.array,n=o.count,B=new Map(),out=[];
for(let i=0;i<n;i++){const k=Math.floor(a[i*16+12]/40)+','+Math.floor(a[i*16+14]/40);let b=B.get(k);if(!b)B.set(k,b=[]);b.push(i)}
B.forEach(ids=>{const m=ids.length,q=new T.InstancedMesh(g0.clone(),o.material,m);let x0=1e9,x1=-1e9,y0=1e9,y1=-1e9,z0=1e9,z1=-1e9,sm=0;
if(o.instanceColor)q.instanceColor=new T.InstancedBufferAttribute(new Float32Array(m*3),3);
ids.forEach((id,j)=>{const e=a.subarray(id*16,id*16+16);q.instanceMatrix.array.set(e,j*16);if(o.instanceColor)q.instanceColor.array.set(o.instanceColor.array.subarray(id*3,id*3+3),j*3);
x0=Math.min(x0,e[12]);x1=Math.max(x1,e[12]);y0=Math.min(y0,e[13]);y1=Math.max(y1,e[13]);z0=Math.min(z0,e[14]);z1=Math.max(z1,e[14]);sm=Math.max(sm,Math.hypot(e[0],e[1],e[2]),Math.hypot(e[4],e[5],e[6]),Math.hypot(e[8],e[9],e[10]))});
q.geometry.boundingSphere=new T.Sphere(new T.Vector3((x0+x1)/2,(y0+y1)/2,(z0+z1)/2),Math.hypot(x1-x0,y1-y0,z1-z0)/2+sm*(bs.radius+bs.center.length())+.5);
q.position.copy(o.position);q.quaternion.copy(o.quaternion);q.scale.copy(o.scale);q.castShadow=o.castShadow;q.receiveShadow=o.receiveShadow;q.renderOrder=o.renderOrder;q.userData.ck=1;o.parent.add(q);out.push(q)});
o.userData.ck=1;o.userData.ckv=o.instanceMatrix.version;o.userData.ckn=o.count;CK.set(o,out)};
const unchunk=o=>{(CK.get(o)||[]).forEach(q=>{if(q.parent)q.parent.remove(q);q.geometry.dispose()});CK.delete(o)};
const OPT=t=>{fr13++;const rtx=true;/* отсечение невидимого теперь работает на всех уровнях графики: низкая, средняя, высокая и RTX */
if(rtx){const fon=fl.visible&&fl.intensity>.05,dx=P.x-sx,dz=P.z-sz;R.shadowMap.autoUpdate=false;if(fon||t-st>=28||t<st||dx*dx+dz*dz>400){R.shadowMap.needsUpdate=true;st=t;sx=P.x;sz=P.z}}else R.shadowMap.autoUpdate=true;
if(rtx&&fr13%90==1)sc.children.slice().forEach(o=>{if(o.isInstancedMesh&&!o.userData.ck&&!o.userData.noch&&o.frustumCulled===false&&o.count>=300&&o.parent===sc&&o.layers.mask===1)try{chunk(o)}catch(e){console.warn('RTX13 chunk',e)}});
if(fr13%30==0)Array.from(CK.keys()).forEach(o=>{if(o.instanceMatrix.version!==o.userData.ckv||o.count!==o.userData.ckn){unchunk(o);o.userData.cks=(o.userData.cks||0)+1;if(o.userData.cks<3&&rtx)chunk(o);else{o.layers.set(0);o.userData.noch=1}}});
CK.forEach((v,o)=>{o.layers.set(rtx?31:0);v.forEach(q=>{q.visible=rtx&&o.visible;q.castShadow=o.castShadow;q.receiveShadow=o.receiveShadow})})};
/* --- адаптивное качество RTX: игра ставила разрешение ×4 и тень 8192², из-за этого ~5 fps; теперь разрешение и тени подстраиваются под реальную скорость --- */
const Q={r:0,max:0,s:4096,smax:4096,t0:0,n:0,skip:3,up:0,raised:0,prev:0,prevS:0,lite:0};
const setQ=()=>{if(!GS.rtx||!Q.r)return;R.setPixelRatio(Q.r);R.setSize(innerWidth,innerHeight);const mt=R.capabilities.maxTextureSize;for(const l of[sun,fl]){const m=Math.min(Q.s>>(l==fl?1:0),mt);if(l.shadow.mapSize.x!=m){l.shadow.mapSize.set(m,m);if(l.shadow.map){l.shadow.map.dispose();l.shadow.map=null}}}R.shadowMap.needsUpdate=true};
const _ag=applyG;applyG=function(){_ag();if(GS.rtx){if(!Q.max){Q.r=Math.min(devicePixelRatio,2);Q.max=Math.min(devicePixelRatio*2,3.5)}setQ()}};
const AQ=t=>{if(!GS.rtx||!Q.max||document.hidden){Q.t0=0;return}
if(Math.abs(R.getPixelRatio()-Q.r)>.01||sun.shadow.mapSize.x!=Math.min(Q.s,R.capabilities.maxTextureSize))setQ();
if(!Q.t0){Q.t0=t;Q.n=0;return}Q.n++;const el=t-Q.t0;if(el<1000)return;const fps=Q.n*1000/el;Q.t0=t;Q.n=0;
if(Q.skip>0){Q.skip--;return}
if(fps<30){Q.up=0;if(Q.raised){Q.max=Math.min(Q.max,Q.prev);Q.smax=Math.min(Q.smax,Q.prevS);Q.raised=0}
Q.r=Math.max(.7,Q.r*Math.sqrt(Math.max(.4,fps/40)));if(Q.r<=1.05&&Q.s>1024)Q.s>>=1;if(fps<18&&Q.r<=.8&&Q.s<=1024)Q.lite=1;setQ();Q.skip=1}
else if(fps>=57){if(++Q.up>=4){Q.up=0;if(Q.r<Q.max||Q.s<Q.smax){Q.prev=Q.r;Q.prevS=Q.s;if(Q.s<Q.smax&&(Q.r>=1.5||Q.r>=Q.max))Q.s<<=1;else Q.r=Math.min(Q.max,Q.r*1.15);if(Q.r>=1.2)Q.lite=0;Q.raised=1;setQ();Q.skip=1}}}
else Q.up=0};
const _g13=gfx;let els=null,gf=0;
gfx=function(dt,t){_g13(dt,t);try{
const s=Math.sin(TOD*6.2832),day=Math.min(1,Math.max(0,s*1.6+.35)),ra=Math.max(0,(sc.fog.density-.0063)/.011),k=GS.rtx&&zn=='out'?day*(1-Math.min(1,ra*3)):0;DP.value=k;GRS();OPT(t);AQ(t);if(els){const ds=Q.lite?'none':'';[els.ov,els.gn,els.vg,els.bl].forEach(e=>{if(e&&e.style.display!=ds)e.style.display=ds})}
if(!els){const b=[...document.body.children];els={ov:b.find(e=>e.style.mixBlendMode=='soft-light'),gn:b.find(e=>e.style.mixBlendMode=='overlay'),vg:b.find(e=>!e.style.mixBlendMode&&e.style.pointerEvents=='none'&&/radial/.test(e.style.background)),bl:b.find(e=>e.tagName=='CANVAS'&&e!==R.domElement&&e.style.mixBlendMode=='screen')}}
if(k>0){const dx=sun.position.x-P.x,dz=sun.position.z-P.z,my=Math.hypot(dx,dz)*.8;if(sun.position.y>my)sun.position.y=my;SDv.value.set(dx/Math.max(.5,sun.position.y),dz/Math.max(.5,sun.position.y));
sun.color.lerp(GOLD,.5*k);sun.intensity*=1+.25*k;hemi.color.lerp(HB,.6*k);hemi.groundColor.lerp(GG,.75*k);R.toneMappingExposure=1.5-.14*k;
const f=(e,v)=>{if(e)e.style.opacity=(parseFloat(e.style.opacity)||0)*(1-v*k)};f(els.ov,.55);f(els.vg,.65);f(els.gn,.7);f(els.bl,.3)}
const w=k>.35?1:0;if(w!=gf){gf=w;R.domElement.style.filter=Q.lite?'':w?'contrast(1.12) saturate(1.42) brightness(1.03)':(GS.rtx?'contrast(1.16) saturate(1.3) brightness(1.04)':'')}
}catch(e){console.error('RTX13',e)}}}
/* ===== ДОПОЛНЕНИЕ 15: Часы (БТА), автобус 17:25, город «Акрополис» ===== */
(()=>{
const H='Хелиополис',A='Акрополис',STAY=60,X0=1000,MIN=()=>((TOD*24+6)%24)*60,
fm=m=>{m=Math.floor(m);return String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0')};
let CITY=H;
/* предмет «Часы» */
FE['Часы']='⌚';UNI.push('Часы');NH.push('Часы');
MD['Часы']=()=>{const g=new T.Group(),p=(ge,c,x,y,z)=>{const o=new T.Mesh(ge,M(c));o.position.set(x,y,z);g.add(o)};
p(new T.CylinderGeometry(.17,.17,.06,24),0xc9c9c9,0,.06,0);p(new T.CylinderGeometry(.14,.14,.065,24),0xf4f4ee,0,.065,0);
p(new T.BoxGeometry(.02,.01,.11),0x111111,0,.1,-.04);p(new T.BoxGeometry(.08,.01,.02),0x111111,.03,.1,0);
p(new T.BoxGeometry(.13,.03,.3),0x222222,0,.03,.3);p(new T.BoxGeometry(.13,.03,.3),0x222222,0,.03,-.3);return g};
itm('Часы',4.3,301.0,-1.4,30);
const _hud=hud;hud=function(){_hud();const h=$('h');
if(has('Часы'))h.insertAdjacentHTML('beforeend','<span class="ch" id="clk">⌚ <b>'+fm(MIN())+'</b></span>');
if(CITY!=H)h.insertAdjacentHTML('beforeend','<span class="ch">📍 <b>'+CITY+'</b></span>')};
/* автобус: кузов (обычный + RTX), салон с окнами, места, кабина водителя */
const PI=Math.PI,dm=dome.material&&dome.material.map,ENV=dm?(()=>{const t=new T.CanvasTexture(dm.image);t.mapping=T.EquirectangularReflectionMapping;return t})():null,RFL=[],KSB=[];let RIDE=0;
const ph=(c,o)=>new T.MeshPhongMaterial({color:c,shininess:35,...o}),
rf=(m,k)=>{if(ENV){m.envMap=ENV;m.combine=T.AddOperation;m.reflectivity=0}RFL.push([m,k]);return m},
pt=(c,k)=>rf(ph(c,{shininess:90,specular:0x999999}),k),
gl=(c,k,op)=>rf(ph(c,{shininess:120,specular:0xffffff,transparent:true,opacity:op}),k),
mb=(c,o)=>new T.MeshBasicMaterial({color:c,...o}),
tx=(w,h,f,rx,ry)=>{const c=document.createElement('canvas');c.width=w;c.height=h;f(c.getContext('2d'),w,h);const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.repeat.set(rx||1,ry||1);t.anisotropy=4;return t},
bm=(w,h,d,m,x,y,z,g,k)=>{const o=new T.Mesh(new T.BoxGeometry(w,h,d),m);o.position.set(x,y,z);o.castShadow=k!==0;(g||sc).add(o);return o},
cy=(r,h,m,x,y,z,g,rx)=>{const o=new T.Mesh(new T.CylinderGeometry(r,r,h,20),m);o.position.set(x,y,z);if(rx)o.rotation.x=PI/2;(g||sc).add(o);return o},
rtx=o=>(KSB.push(o),o.visible=false,o),BUS={};
const mkBus=(x,z)=>{const g=new T.Group();g.position.set(x,0,z);sc.add(g);
const yel=pt(0xe2a912,.45),blu=pt(0x1c4f95,.55),gls=gl(0x142230,1.1,.8),dk=ph(0x121212,{shininess:8}),chr=pt(0xc9cdd3,1.3),wht=pt(0xe9e9e3,.4),sh=new T.Shape();
sh.moveTo(-5.5,.55);sh.lineTo(5.5,.55);sh.lineTo(5.5,2.45);sh.quadraticCurveTo(5.5,3.15,4.8,3.2);sh.lineTo(-5.1,3.2);sh.quadraticCurveTo(-5.5,3.2,-5.5,2.7);sh.closePath();
const ge=new T.ExtrudeGeometry(sh,{depth:2.5,bevelEnabled:true,bevelThickness:.12,bevelSize:.12,bevelSegments:4,curveSegments:10});ge.translate(0,0,-1.25);
const bd=new T.Mesh(ge,yel);bd.castShadow=true;g.add(bd);
bm(10.95,.75,2.86,blu,0,.95,0,g);bm(10.2,.1,2.3,wht,0,3.34,0,g);bm(2.2,.32,1.4,chr,-2.2,3.56,0,g);
for(const s of[-1,1]){for(let i=0;i<7;i++){if(s<0&&i>5)continue;bm(1.2,.95,.06,gls,-4.5+i*1.35,2.25,s*1.4,g,0)}
for(const wx of[-3.4,3.3]){cy(.58,.4,dk,wx,.58,s*1.28,g,1);cy(.32,.43,chr,wx,.58,s*1.28,g,1);for(let a=0;a<5;a++)rtx(cy(.035,.45,chr,wx+Math.cos(a*1.2566)*.22,.58+Math.sin(a*1.2566)*.22,s*1.28,g,1))}
rtx(bm(10.5,.05,.04,chr,0,1.5,s*1.44,g,0));rtx(bm(.12,.5,.1,dk,5.0,2.2,s*1.75,g));rtx(bm(.04,.45,.3,gls,5.0,2.2,s*1.84,g,0));rtx(bm(.5,.04,.12,dk,5.0,1.95,s*1.62,g))}
bm(.06,1.25,2.35,gls,5.65,2.3,0,g,0);bm(.06,.9,1.9,gls,-5.65,2.4,0,g,0);bm(.28,.4,2.9,dk,5.65,.8,0,g);bm(.28,.4,2.9,dk,-5.65,.8,0,g);rtx(bm(.06,.3,1.3,chr,5.8,.95,0,g,0));
for(const s of[-.9,.9]){bm(.08,.3,.55,mb(0xfff4c8),5.76,1.2,s,g,0);bm(.08,.25,.4,mb(0xd01818),-5.72,1.2,s,g,0)}
bm(.06,.5,1.8,mb(0xffffff,{map:tx(256,64,(c,w,h)=>{c.fillStyle='#120c04';c.fillRect(0,0,w,h);c.fillStyle='#ffb43a';c.font='bold 17px sans-serif';c.textAlign='center';c.fillText('ХЕЛИОПОЛИС — АКРОПОЛИС',w/2,38)})}),5.68,2.95,0,g,0);
rtx(bm(.04,.2,.7,mb(0xffffff,{map:tx(128,40,(c,w,h)=>{c.fillStyle='#fff';c.fillRect(0,0,w,h);c.fillStyle='#111';c.font='bold 28px sans-serif';c.textAlign='center';c.fillText('17·25',w/2,30)})}),5.8,.55,0,g,0));
const d=bm(1.5,2.15,.08,pt(0x2d5f8a,.5),x+3.6,1.65,z-1.43,0,0),dg=bm(1.2,1.2,.06,gls,x+3.6,2.1,z-1.49,0,0);
ac(d,'Войти в автобус',()=>tp('bus',-397.4,-.2,-PI/2));acts.splice(acts.indexOf(d),1);
return{g,d,X:[d,dg],r:[x-5.6,x+5.6,z-1.5,z+1.5],sp:[x+3.6,z-4.9],on:0}},
setBus=(c,on)=>{const b=BUS[c];if(!b||b.on==on)return;b.on=on;b.g.visible=!!on;b.X.forEach(o=>o.visible=!!on);const i=acts.indexOf(b.d);if(on&&i<0)acts.push(b.d);if(!on&&i>=0)acts.splice(i,1);const j=rects.indexOf(b.r);if(on&&j<0)rects.push(b.r);if(!on&&j>=0)rects.splice(j,1)};
BUS[H]=mkBus(-76,-3.4);BUS[A]=mkBus(X0-20,-3.4);setBus(H,1);setBus(H,0);setBus(A,1);setBus(A,0);
/* салон */
const n0=sc.children.length;room('bus',-400,0,300,11,3,2.6,0x333333,0x333333,'in');for(let i=n0;i<sc.children.length;i++)sc.children[i].visible=false;const Q=Z.bus;
const WPt=tx(128,128,(c,w,h)=>{c.fillStyle='#d3c6a6';c.fillRect(0,0,w,h);for(let i=0;i<4;i++){c.fillStyle='#bfae86';c.fillRect(i*32+12,0,8,h);c.fillStyle='#8c3b3b';c.beginPath();c.moveTo(i*32+16,52);c.lineTo(i*32+22,64);c.lineTo(i*32+16,76);c.lineTo(i*32+10,64);c.fill()}},11,1),
FLt=tx(64,64,(c,w,h)=>{c.fillStyle='#3a3b40';c.fillRect(0,0,w,h);c.fillStyle='#2c2d31';for(let i=0;i<8;i++)c.fillRect(0,i*8+5,w,3)},11,3),
FBt=tx(32,32,(c,w,h)=>{c.fillStyle='#2b57a3';c.fillRect(0,0,w,h);c.fillStyle='#3c6dbd';for(let i=0;i<4;i++)for(let j=0;j<4;j++)c.fillRect(i*8+2,j*8+2,3,3)}),
wp=ph(0xffffff,{map:WPt,shininess:5}),fl=ph(0xffffff,{map:FLt,shininess:20}),fb=ph(0xffffff,{map:FBt,shininess:4}),pl=ph(0xcfc9b8,{shininess:5}),gy=ph(0x4b5058,{shininess:30}),pol=ph(0xe8c030,{shininess:80}),gi=ph(0x9ec4e0,{transparent:true,opacity:.16,shininess:100,specular:0xffffff,depthWrite:false});
bm(11,.2,3,fl,-400,299.9,0,0,0);bm(11,.1,3,pl,-400,302.55,0,0,0);for(const z of[-.75,.75])bm(9,.03,.22,mb(0xfffbe8),-400,302.48,z,0,0);
bm(.1,2.6,3,pl,-405.45,301.3,0,0,0);bm(.1,1.0,3,pl,-394.55,300.5,0,0,0);bm(.1,.35,3,pl,-394.55,302.35,0,0,0);bm(.03,1.2,3,gi,-394.5,301.5,0,0,0);
for(const s of[-1,1]){const z=s*1.5;bm(11,.95,.08,wp,-400,300.475,z,0,0);bm(11,.2,.1,gy,-400,300.1,z,0,0);bm(11,.45,.08,pl,-400,302.3,z,0,0);
for(let i=0;i<9;i++){const x=-405+i*1.25;bm(.1,1.15,.1,gy,x,301.55,z,0,0);if(i<8&&!(s<0&&x>-397.7&&x<-395.8))bm(1.15,1.15,.02,gi,x+.625,301.55,z,0,0)}}
for(const x of[-404.3,-403.1,-401.9,-400.7,-399.5,-398.3]){for(const z of[-1.15,-.67,.67,1.15]){bm(.5,.12,.48,fb,x,300.46,z,0,0);bm(.1,.62,.46,fb,x-.22,300.85,z,0,0);bm(.08,.16,.34,fb,x-.22,301.25,z,0,0);bm(.06,.34,.3,gy,x-.05,300.2,z,0,0);
const h=new T.Mesh(new T.BoxGeometry(.52,.9,.5),pl);h.visible=false;h.position.set(x,300.7,z);sc.add(h);ac(h,'Сесть на место',()=>sitOn(h,'Сиденье'))}
for(const z of[-.4,.4])bm(.04,2.4,.04,pol,x,301.2,z,0,0);Q.R.push([x-.3,x+.3,-1.42,-.4],[x-.3,x+.3,.4,1.42])}
for(const z of[-.4,.4])bm(10.4,.04,.04,pol,-400,302.4,z,0,0);
const dsk=ph(0x2b2d31,{shininess:20});bm(.6,.55,1.4,dsk,-394.85,300.78,.8,0,0);bm(.02,.16,.45,mb(0x3dff8a),-395.16,301.1,.8,0,0);
const sw=new T.Mesh(new T.TorusGeometry(.19,.022,8,20),dsk);sw.position.set(-395.1,301.05,.8);sw.rotation.y=PI/2;sc.add(sw);
bm(.5,.12,.5,fb,-395.7,300.46,.8,0,0);bm(.1,.7,.5,fb,-395.95,300.9,.8,0,0);
const dr=person({x:-395.7,y:300,z:.8,c:0x3a5a3a,fn:()=>busMenu(),ry:-PI/2,sit:1});if(dr&&dr.userData)dr.userData.hint='Водитель (выбрать город)';
const ex=bm(.95,2.1,.06,pt(0x2d5f8a,.2),-396.5,301.05,-1.43,0,0);bm(.75,1.0,.04,gi,-396.5,301.6,-1.46,0,0);ac(ex,'Выйти из автобуса',()=>{const s=BUS[CITY].sp;tp('out',s[0],s[1],PI)});
/* вид из окон: движущаяся улица */
const SCN=[],SCM=[],BLD=[],sm=(c,o)=>{const m=mb(c,o);m.userData.b=new T.Color(c);SCM.push(m);return m};
const sky=tx(512,256,(c,w,h)=>{const g=c.createLinearGradient(0,0,0,h);g.addColorStop(0,'#5d9be0');g.addColorStop(1,'#d8ecfa');c.fillStyle=g;c.fillRect(0,0,w,h);c.fillStyle='#9fb0c4';let s=7;for(let i=0;i<40;i++){s=(s*9301+49297)%233280;c.fillRect(i*13,h-20-(s>>3)%70,14+s%22,100)}});
for(const[px,pz,ry]of[[-400,-45,0],[-400,45,0],[-335,0,-PI/2],[-465,0,PI/2]]){const o=new T.Mesh(new T.PlaneGeometry(140,45),sm(0xffffff,{map:sky,side:T.DoubleSide}));o.position.set(px,322,pz);o.rotation.y=ry;sc.add(o)}
bm(140,.1,100,sm(0x4d5a3a),-400,298.9,0,0,0);bm(140,.1,9,sm(0x303034),-400,299,0,0,0);for(const z of[-6,6])bm(140,.12,3,sm(0x8c8c86),-400,299.06,z,0,0);
for(let i=0;i<15;i++)for(const z of[-2.3,2.3])SCN.push(bm(2,.03,.2,sm(0xe8e8e0),-460+i*8,299.07,z,0,0));
const WT=tx(64,64,(c,w,h)=>{c.fillStyle='#fff';c.fillRect(0,0,w,h);c.fillStyle='#5a7088';for(let i=0;i<4;i++)for(let j=0;j<4;j++)c.fillRect(i*16+4,j*16+5,8,9)});
for(let i=0;i<24;i++){const s=i%2?1:-1,w=7+(i*5)%6,h=8+(i*7)%15,t=WT.clone();t.needsUpdate=true;t.repeat.set(w/4,h/4);const o=bm(w,h,8,sm(0xffffff,{map:t}),-460+(i>>1)*10+i%3,299+h/2,s*(11+(i%3)*2.2),0,0);SCN.push(o);BLD.push(o)}
for(let k=0;k<6;k++)for(const s of[-1,1]){SCN.push(cy(.06,5,sm(0x333333),-455+k*20,301.5,s*5.2));SCN.push(bm(.6,.15,.3,mb(0xfff2b0),-455+k*20,304,s*5.2,0,0))}
function scenic(c){const P2=c==A?[0xe8dcc0,0xd9c9a8,0xf0e6d0,0xcdb99a]:[0x8a8a92,0xa08a70,0x7d8893,0x9a8a7a];BLD.forEach((o,i)=>o.material.userData.b.set(P2[i%4]))}
scenic(H);
let vel=0,LB2=performance.now();const tn=new T.Color();
(function tk2(){requestAnimationFrame(tk2);const n=performance.now(),dt=paused?0:Math.min((n-LB2)/1e3,.1);LB2=n;
const r=GS.rtx?1:0,dy=Math.max(0,Math.min(1,Math.sin(TOD*6.2832)*1.6+.35)),k=.3+.7*dy;
RFL.forEach(a=>a[0].reflectivity=r&&ENV?a[1]*(.15+.7*dy):0);KSB.forEach(o=>o.visible=!!r);
if(zn=='bus'){vel+=((RIDE?15:0)-vel)*Math.min(1,dt*1.5);tn.setRGB(k*.85,k*.92,k);SCM.forEach(m=>m.color.copy(m.userData.b).multiply(tn));
if(vel>.05)SCN.forEach(o=>{o.position.x-=vel*dt;if(o.position.x<-460)o.position.x+=120})}})();
function busMenu(){panel('Водитель: куда едем?',()=>[H,A].filter(c=>c!=CITY).map(c=>({n:c,e:c==A?'🏛️':'🏙️',s:'бесплатно'})),x=>ride(x.n))}
function setCity(c){CITY=c;Z.out.B=c==A?[X0-190,X0+190,-190,190]:[-190,190,-190,190];scenic(c);hud()}
let left=0;
function ride(to){$('p').style.display='none';busy=1;RIDE=1;msg('🚌 Едем в «'+to+'»…',6500);
setTimeout(()=>{setBus(CITY,0);setCity(to);setBus(to,1);left=STAY;RIDE=0;busy=0;msg('Приехали: «'+to+'». Выход — передняя дверь',5000)},7000)}
const _rv=revive;revive=function(){if(CITY!=H){setBus(CITY,0);setCity(H)}return _rv.apply(this,arguments)};
/* Акрополис */
const S=(w,h,d,c,x,z,y,col)=>{const o=bx(w,h,d,c,X0+x,(y||0)+h/2,z);if(col!==0)rects.push([X0+x-w/2,X0+x+w/2,z-d/2,z+d/2]);return o};
bx(400,.2,400,0x8a9a62,X0,-.1,0);bx(400,.04,9,0x3a3a3e,X0,.03,0);bx(9,.04,400,0x3a3a3e,X0,.031,0);
bx(400,.06,3,0xb0aa98,X0,.04,-6.5);bx(400,.06,3,0xb0aa98,X0,.04,6.5);
const pal=[0xe8dcc0,0xd9c9a8,0xf0e6d0,0xcdb99a];
for(let i=0;i<10;i++){const x=-125+i*27,h=9+(i*7%11),w=17,s=i%2?1:-1,z=s*(30+(i%3)*3);
S(w,h,13,pal[i%4],x,z);[.35,.65].forEach(k=>bx(w*.85,.9,.06,0x3a4a5a,X0+x,h*k,z-s*6.55));
bx(w+.6,.5,13.6,0xb08a5a,X0+x,h+.25,z)}
S(46,1.2,30,0xd9d2bd,60,-62);S(40,.6,24,0xe3dcc8,60,-62,1.2);
for(let i=0;i<8;i++)[-71,-53].forEach(z=>{const c=new T.Mesh(new T.CylinderGeometry(.7,.8,8,14),M(0xf0ece0));c.position.set(X0+43+i*5,5.8,z);c.castShadow=true;sc.add(c);rects.push([X0+42.2+i*5,X0+43.8+i*5,z-.8,z+.8])});
S(42,1.4,26,0xe6dfca,60,-62,9.8,0);S(34,1.2,20,0xefe9d8,60,-62,11.2,0);
S(1,2.6,1,0xe8e0cc,60,-62,1.8);
for(let i=0;i<16;i++)tree(X0-160+i*21,i%2?-14:14,1+(i%3)*.25);
S(.15,2.6,.15,0x3a5a8a,-23,-8.2,0);S(.15,2.6,.15,0x3a5a8a,-17,-8.2,0);S(6.4,.12,2.2,0x3a5a8a,-20,-8.2,2.7,0);
const mk=mkcv(512,128,(g,w,h)=>{g.fillStyle='#1b3a6a';g.fillRect(0,0,w,h);g.fillStyle='#fff';g.font='bold 64px Oswald,sans-serif';g.textAlign='center';g.fillText('АКРОПОЛИС',w/2,86)});
bx(9,2.2,.15,0,X0-5,3.4,-9.4,MB({map:mk.isTexture?mk:new T.CanvasTexture(mk)}));
bx(.15,3.4,.15,0x3a3a3a,X0-9,1.7,-9.4);bx(.15,3.4,.15,0x3a3a3a,X0-1,1.7,-9.4);
/* расписание: автобус в 17:25 */
let lm=MIN(),armed=1,LB=performance.now();
(function tk(){requestAnimationFrame(tk);const n=performance.now(),dt=paused?0:Math.min((n-LB)/1e3,.1);LB=n;const m=MIN(),c=$('clk');
if(c){const b=c.querySelector('b'),t=fm(m);if(b.textContent!=t)b.textContent=t}
if(m<1000)armed=1;
if(armed&&m>=1045){armed=0;left=STAY;setBus(CITY,1);if(zn=='out')msg('🚌 17:25 — на остановку подъехал автобус',5000)}
if(left>0&&zn!='bus'){left-=dt;if(left<=0){setBus(CITY,0);if(zn=='out')msg('🚌 Автобус уехал. Следующий — завтра в 17:25',4500)}}})();
})();
/* ===== Новый интерфейс рюкзака ===== */
(()=>{
const st=document.createElement('style');st.textContent=`.bp{box-sizing:border-box;width:min(100%,480px);max-height:88vh;display:flex;flex-direction:column;border:1px solid var(--ln);border-radius:16px;background:linear-gradient(#241c14,#14100c);box-shadow:0 14px 44px #000c;overflow:hidden;font-family:Oswald,system-ui,sans-serif}
.bph{display:flex;justify-content:space-between;align-items:center;padding:12px 14px;border-bottom:1px solid #ffffff1a}.bph b{display:block;font-size:20px;letter-spacing:.14em;text-transform:uppercase}.bph small{color:var(--am,#ffb04a);font-size:12px;letter-spacing:.06em}.bph button{width:36px;height:36px;border-radius:50%;border:1px solid #ffffff30;background:#ffffff10;color:inherit;font-size:16px}
.bpc{position:relative;height:20px;margin:10px 14px 0;border-radius:10px;background:#0006;overflow:hidden}.bpc i{position:absolute;inset:0 auto 0 0;background:linear-gradient(90deg,#e8c030,#ff9a3a)}.bpc em{position:relative;display:block;text-align:center;font:600 11px/20px Oswald,system-ui;letter-spacing:.1em;font-style:normal}
.bpt{display:flex;gap:6px;padding:10px 14px 0;overflow-x:auto}.bpt button{flex:none;padding:6px 12px;border-radius:999px;border:1px solid #ffffff26;background:#ffffff0d;color:inherit;font:600 12px Oswald,system-ui;letter-spacing:.08em;text-transform:uppercase}.bpt .on{background:var(--ac,#e8c030);color:#111;border-color:transparent}
.bpg{display:grid;grid-template-columns:repeat(auto-fill,minmax(82px,1fr));gap:8px;padding:12px 14px;overflow:auto;flex:1;min-height:120px;align-content:start}.bpg p{grid-column:1/-1;text-align:center;opacity:.6}
.bpi{position:relative;display:grid;gap:3px;justify-items:center;padding:10px 4px 8px;border-radius:12px;border:1px solid #ffb04a40;background:linear-gradient(#3a2d1f,#211910);color:inherit;font:600 11px/1.15 Oswald,system-ui;letter-spacing:.05em;text-transform:uppercase}.bpi span{font-size:28px}.bpi img{width:34px;height:34px;object-fit:contain}.bpi.on{outline:2px solid var(--ac,#e8c030);background:linear-gradient(#4a3920,#2a2014)}
.bpi u{position:absolute;top:4px;right:6px;text-decoration:none;color:var(--am,#ffb04a);font-size:11px}.bpi em{font-style:normal;font-size:9px;color:#111;background:#7ed957;border-radius:4px;padding:1px 5px}.bpi s{display:block;width:80%;height:4px;background:#0008;border-radius:2px;overflow:hidden}.bpi s i{display:block;height:100%}.c0{background:#7ed957}.c1{background:#d8d84a}.c2{background:#ff9a3a}.c3{background:#e8453a}
.bpd{display:flex;align-items:center;gap:12px;padding:12px 14px 14px;border-top:1px solid #ffffff1a;background:#00000040}.bpe{font-size:34px}.bpe img{width:44px;height:44px;object-fit:contain}.bpn{flex:1;min-width:0}.bpn b{display:block;font-size:16px;letter-spacing:.08em;text-transform:uppercase}.bpn small{color:var(--am,#ffb04a);font-size:12px}.bpn p{margin:2px 0 0;font:400 12px system-ui;opacity:.75}
#bpa{padding:10px 14px;border-radius:10px;border:0;background:var(--ac,#e8c030);color:#111;font:700 13px Oswald,system-ui;letter-spacing:.08em;text-transform:uppercase}`;document.head.appendChild(st);
const _p=panel,bar=c=>[100,66,33,8][c]||100,cat=n=>FD[n]?1:PR[n]||n=='Налобник'?2:TRK(n)?3:4,TB=['Все','Еда','Защита','Инструмент','Прочее'],
lab=n=>MATD[n]?'Материал — для верстака':FUR[n]?'Мебель — ставится дома':FD[n]?'Съесть':n=='Аптечка'?'Использовать':n=='Химсвет'?'Зажечь':n=='Налобник'?'Вкл / выкл':n=='Компас ГО'?'Как работает':PR[n]?(worn==n?'Снять':hn==n?'Надеть':'Взять в руку'):n=='Фонарик'?(hn==n?'Вкл / выкл':'Взять в руку'):hn==n?'Убрать из руки':'Взять в руку',
inf=n=>{const a=[];if(MATD[n])a.push(MATD[n]);if(FD[n])a.push('🍞 сытость +'+FD[n][0]+' · 💧 жажда '+(FD[n][1]>=0?'+':'')+FD[n][1]);if(PR[n])a.push('Противогаз · продажа '+PR[n]+' грн');if(n=='Аптечка')a.push('+50 здоровья');if(n=='Часы')a.push('Игровое время — в панели сверху');return a.join('<br>')},
ic=x=>IMG[x.n]?'<img src="'+IMG[x.n]+'">':x.e;
panel=function(t,gi,pk){if(String(t).indexOf('Рюкзак (тапни')!==0)return _p(t,gi,pk);
busy=1;const p=$('p');p.style.display='grid';let tab=0,key=null;
const draw=()=>{const G={};gi().forEach(x=>{const c=TRK(x.n)&&x.i>=0?inv.c[x.i]:0,k=x.n+':'+c;(G[k]=G[k]||{x,c,k,q:0}).q++});
const L=Object.values(G).filter(g=>!tab||cat(g.x.n)==tab),cur=G[key];if(!cur)key=null;const u=used(),cp=cap(),bg=BAGS[bag.l];
p.innerHTML='<div class="bp"><div class="bph"><div><b>Рюкзак</b><small>'+bg[0]+' · '+CL('Рюкзак',bag.c)+'</small></div><button id="bpx">✕</button></div>'
+'<div class="bpc"><i style="width:'+Math.min(100,u/cp*100)+'%"></i><em>'+u+' / '+cp+' мест</em></div>'
+'<div class="bpt">'+TB.map((t,i)=>'<button data-t="'+i+'"'+(i==tab?' class="on"':'')+'>'+t+'</button>').join('')+'</div>'
+'<div class="bpg">'+(L.length?'':'<p>Пусто</p>')+L.map(g=>{const n=g.x.n,tk=TRK(n)&&g.x.i>=0;return'<button class="bpi'+(g.k==key?' on':'')+'" data-k="'+g.k+'"><span>'+ic(g.x)+'</span><b>'+n+'</b>'+(g.q>1?'<u>×'+g.q+'</u>':'')+(worn==n?'<em>надет</em>':hn==n?'<em>в руке</em>':'')+(tk?'<s><i class="c'+g.c+'" style="width:'+bar(g.c)+'%"></i></s>':'')+'</button>'}).join('')+'</div>'
+(cur?'<div class="bpd"><div class="bpe">'+ic(cur.x)+'</div><div class="bpn"><b>'+cur.x.n+'</b><small>'+(TRK(cur.x.n)&&cur.x.i>=0?CL(cur.x.n,cur.c):'')+'</small><p>'+inf(cur.x.n)+'</p></div><button id="bpa">'+lab(cur.x.n)+'</button></div>':'<div class="bpd"><small>Выбери предмет</small></div>')+'</div>';
$('bpx').onclick=()=>{p.style.display='none';busy=0};
p.querySelectorAll('.bpt button').forEach(b=>b.onclick=()=>{tab=+b.dataset.t;key=null;draw()});
p.querySelectorAll('.bpi').forEach(b=>b.onclick=()=>{key=key==b.dataset.k?null:b.dataset.k;draw()});
const a=$('bpa');if(a)a.onclick=()=>{pk(cur.x,cur.x.i);hud();draw()}};draw()}})();

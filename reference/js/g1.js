const KEY='digger_gp5_v1';let SV=null;try{SV=JSON.parse(localStorage.getItem(KEY))}catch(e){}
const SEED=SV&&SV.seed||(Math.random()*4294967296>>>0),_R=Math.random;{let s=SEED;Math.random=()=>{s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296}}
const T=THREE,$=i=>document.getElementById(i),sc=new T.Scene(),cam=new T.PerspectiveCamera(70,1,.1,300),R=new T.WebGLRenderer({antialias:true,powerPreference:'high-performance'});
document.body.prepend(R.domElement);R.setPixelRatio(Math.min(devicePixelRatio*1.5,3));
function rs(){R.setSize(innerWidth,innerHeight);cam.aspect=innerWidth/innerHeight;cam.updateProjectionMatrix()}addEventListener('resize',rs);rs();
cam.rotation.order='YXZ';sc.add(cam);
const SKY=0xc9d2d6,hemi=new T.HemisphereLight(0xcfe3ff,0x6a6a58,.7),sun=new T.DirectionalLight(0xfff0d8,1.1),amb=new T.AmbientLight(0xffe6c8,0),fl=new T.SpotLight(0xfff6dd,7,40,.22,.4,1.3),flt=new T.Object3D();
sun.position.set(30,50,20);sc.add(hemi,sun,amb,sun.target);
R.toneMapping=T.ACESFilmicToneMapping;R.toneMappingExposure=1.35;R.shadowMap.enabled=true;R.shadowMap.type=T.PCFSoftShadowMap;
sun.castShadow=true;sun.shadow.mapSize.set(4096,4096);{const c=sun.shadow.camera;c.left=c.bottom=-48;c.right=c.top=48;c.near=20;c.far=100;c.updateProjectionMatrix()}sun.shadow.bias=-.0004;sun.shadow.normalBias=.04;
fl.castShadow=true;fl.shadow.mapSize.set(2048,2048);fl.shadow.camera.near=.2;fl.shadow.camera.far=40;fl.shadow.bias=-.0006;fl.shadow.normalBias=.02;
sc.add(fl,flt);fl.target=flt;fl.angle=.3;sc.background=new T.Color(SKY);sc.fog=new T.FogExp2(SKY,.006);
function tex(t,bg,fg,w=256,h=128){const c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d');x.fillStyle=bg;x.fillRect(0,0,w,h);
for(let i=0;i<60;i++){x.fillStyle=i%2?'#7a4a20':'#555';x.globalAlpha=.25;x.fillRect(Math.random()*w,Math.random()*h,w*.3,h*.15)}x.globalAlpha=1;
x.strokeStyle='#000';x.lineWidth=12;x.strokeRect(0,0,w,h);x.fillStyle=fg;x.font='bold '+h*.45+'px system-ui,sans-serif';x.textAlign='center';x.textBaseline='middle';x.fillText(t,w/2,h/2+4);return new T.CanvasTexture(c)}
const GR=(()=>{const c=document.createElement('canvas');c.width=c.height=256;const x=c.getContext('2d');x.fillStyle='#d8d8d8';x.fillRect(0,0,256,256);
for(let i=0;i<6000;i++){const v=150+Math.random()*105|0;x.fillStyle='rgba('+v+','+v+','+v+',.6)';x.fillRect(Math.random()*256,Math.random()*256,1+Math.random()*2,1+Math.random()*2)}
for(let i=0;i<40;i++){x.fillStyle='rgba(0,0,0,'+(.03+Math.random()*.05)+')';x.beginPath();x.ellipse(Math.random()*256,Math.random()*256,10+Math.random()*30,6+Math.random()*20,0,0,7);x.fill()}
x.strokeStyle='rgba(0,0,0,.28)';for(let i=0;i<6;i++){x.beginPath();let a=Math.random()*256,b=Math.random()*256;x.moveTo(a,b);for(let k=0;k<6;k++){a+=Math.random()*20-10;b+=Math.random()*20-4;x.lineTo(a,b)}x.stroke()}
const t=new T.CanvasTexture(c);t.wrapS=t.wrapT=T.RepeatWrapping;t.anisotropy=R.capabilities.getMaxAnisotropy();return t})();
const acts=[],fall=[],M=c=>new T.MeshPhongMaterial({color:c,shininess:6,map:GR,bumpMap:GR,bumpScale:2,specular:0x1a1a1a}),MB=m=>new T.MeshBasicMaterial(m),TL=new T.TextureLoader(),
Z={out:{B:[-190,190,-190,190],R:[],y:0,k:'out'}},rects=Z.out.R,UY=-50,PR={'ГП-5':50,'ГП-7':100,'ПДФ-6':300,'ДП-6М':200,'РПГ-67':30,'ГП-9':150,'ПМК-3':250};
function bx(w,h,d,c,x,y,z,m){const g=new T.BoxGeometry(w,h,d);if(!m){const u=g.attributes.uv,k=[[d,h],[d,h],[w,d],[w,d],[w,h],[w,h]];for(let i=0;i<24;i++){const f=i>>2;u.setXY(i,u.getX(i)*k[f][0]/3,u.getY(i)*k[f][1]/3)}}
 const o=new T.Mesh(g,m||M(c));o.position.set(x,y,z);o.receiveShadow=true;o.castShadow=Math.min(w,h,d)>.25;sc.add(o);return o}
function wl(o,L){const p=o.position,g=o.geometry.parameters;L.push([p.x-g.width/2,p.x+g.width/2,p.z-g.depth/2,p.z+g.depth/2])}
function ac(o,hint,fn){o.userData={hint,fn};acts.push(o);return o}
function sp(r,c,x,y,z){const o=new T.Mesh(new T.SphereGeometry(r,32,24),M(c));o.position.set(x,y,z);o.castShadow=o.receiveShadow=true;sc.add(o)}
function room(n,cx,cz,y,w,d,hh,wc,fc,k){const q=Z[n]={B:[cx-w/2,cx+w/2,cz-d/2,cz+d/2],R:[],y,k,cx},m=M(wc);
 bx(w,.2,d,fc,cx,y-.1,cz);bx(w,.2,d,wc,cx,y+hh+.1,cz);bx(w,hh,.4,0,cx,y+hh/2,cz-d/2,m);bx(w,hh,.4,0,cx,y+hh/2,cz+d/2,m);bx(.4,hh,d,0,cx-w/2,y+hh/2,cz,m);bx(.4,hh,d,0,cx+w/2,y+hh/2,cz,m);return q}
class Inv extends Array{constructor(...a){super(...a);this.c=[]}
 push(...a){for(const x of a){super.push(x);const r=Math.random();this.c.push(TRK(x)&&zn[0]=='s'&&zn!='sw'?(r<.4?0:r<.7?1:r<.9?2:3):0)}return this.length}
 splice(i,n){this.c.splice(i,n);return super.splice(i,n)}}
let money=100,inv=new Inv(),crouch=0,busy=1,dead=0,yaw=0,pitch=0,h=1.7,an=null,mt,zn='ap',fon=1,cur,hn=0,worn=0,weld=null,wtm=-1,rt=0,opn=[],hp=100,hg=100,th=100,npc=null;
const has=n=>inv.includes(n),cnt=n=>inv.filter(x=>x==n).length,nm=(n,i)=>({n,i,e:FE[n]||(n=='Фильтр'?'🔩':n=='Фонарик'?'🔦':n=='Счётчик радиации'?'☢️':PR[n]?'😷':'🔧'),s:[worn==n?'надет':hn==n?'в руке':'',TRK(n)&&i>=0?CL(n,inv.c[i]):''].filter(Boolean).join(' · ')});
const FD={'Хлеб':[25,0],'Колбаса':[35,0],'Консервы':[30,0],'Шоколад':[15,0],'Вода':[0,35],'Лимонад':[5,25],'Молоко':[10,20],'Чипсы':[15,-5]},
FP={'Хлеб':15,'Колбаса':45,'Консервы':30,'Шоколад':20,'Вода':12,'Лимонад':20,'Молоко':25,'Чипсы':25},
FE={'Хлеб':'🍞','Колбаса':'🥓','Консервы':'🥫','Шоколад':'🍫','Вода':'💧','Лимонад':'🥤','Молоко':'🥛','Чипсы':'🍟','Аптечка':'🩹'},FC=[0xd9a35a,0xb04a3a,0x8a9a9a,0x6a3a1a,0x5a9aea,0xeaca3a,0xeeeeee,0xea6a2a];
function kit(u){const g=new T.Group(),m=c=>u?MB({color:c}):M(c);g.add(new T.Mesh(new T.BoxGeometry(.2,.1,.14),m(0xeeeeee)),new T.Mesh(new T.BoxGeometry(.12,.105,.03),m(0xcc2222)),new T.Mesh(new T.BoxGeometry(.03,.105,.12),m(0xcc2222)));return g}
function person(o){let Q;const AR={},LG=[],OB=[],G=new T.Group(),gr=o.gran,s=o.sit,f=o.f,sk=0xe3b896,PI=Math.PI,
p=(ge,c,x,y,z,r,k)=>{const m=new T.Mesh(ge,new T.MeshPhongMaterial({color:c,shininess:14}));m.position.set(x,y,z);if(r)m.rotation.set(r[0],r[1],r[2]);if(k)m.scale.set(k[0],k[1],k[2]);Q.add(m);OB.push(m);return m},
cy=(r,h,t)=>new T.CylinderGeometry(t==null?r:t,r,h,12),sp=(r,ts,tl)=>ts==null?new T.SphereGeometry(r,16,12):new T.SphereGeometry(r,16,12,0,PI*2,ts,tl),bo=(w,h,d)=>new T.BoxGeometry(w,h,d),
cd=[0x7a3b6a,0x5a6a3a,0x6a4a3a,0x3a5a7a][Math.random()*4|0],scf=[0xb03a3a,0x3a5a9a,0xc8a030,0x7a7a7a][Math.random()*4|0],
y0=s?.62:.95,H=gr?.46:.6,hy=y0+H+.18,cl=gr?cd:o.c,pn=gr?0x4a3a4a:0x2a2e38;
Q=G;if(s){for(const q of[-1,1]){p(cy(.055,.5),0x8a8a8a,q*.1,.27,.4);p(bo(.11,.07,.2),0x2a1a12,q*.1,.04,.46)}p(cy(.27,.3,.2),pn,0,.72,.02);p(bo(.4,.12,.42),pn,0,.66,.22)}
else for(const q of[-1,1]){const L=new T.Group();L.position.set(q*.1,.9,0);G.add(L);Q=L;p(cy(.075,.9,.07),pn,0,-.43,0);p(bo(.12,.07,.26),0x1a1a1a,0,-.86,.05);Q=G;LG.push(L)}
const t=p(cy(.18,H,.2),cl,0,y0+H/2,0,0,[1,1,.7]);p(sp(.2),cl,0,y0+H-.03,0,0,[1,.45,.7]);
for(const q of[-1,1]){if(s){p(cy(.045,.4),cl,q*.22,y0+H-.16,.15,[-.9,0,0]);p(sp(.045),sk,q*.2,y0+H-.29,.31)}else{const A=new T.Group();A.position.set(q*.25,y0+H-.05,0);A.rotation.z=q*.08;G.add(A);Q=A;p(cy(.05,.5,.055),0xf0f0f0,0,-.25,0);p(sp(.05),sk,0,-.52,0);Q=G;AR[q]=A}}
if(gr){p(cy(.012,.9),0x5a3a1e,.2,.45,.33);p(new T.TorusGeometry(.04,.012,6,8,PI),0x5a3a1e,.24,.92,.33,[0,0,0])}
p(cy(.05,.1),sk,0,y0+H+.04,0);const hd=p(sp(.13),sk,0,hy,0,0,[.92,1.08,.95]);
for(const q of[-1,1]){p(sp(.017),0x151515,q*.045,hy+.02,.12);p(sp(.03),sk,q*.125,hy,0,0,[.5,1,1]);if(gr){p(sp(.025),0xe59a94,q*.075,hy-.035,.105,0,[1,.7,.4]);p(new T.TorusGeometry(.036,.004,6,12),0x333333,q*.045,hy+.02,.125);p(sp(.03),0xd0d0d0,q*.1,hy+.045,.06)}}
p(sp(.025),0xd9a888,0,hy-.02,.13);p(new T.TorusGeometry(.03,.006,6,10,PI),0x8a3a3a,0,hy-.04,.122,[0,0,PI]);
if(gr){p(sp(.138,0,PI*.36),scf,0,hy+.01,-.005,0,[.97,1.05,1.02]);p(sp(.12),scf,0,hy-.02,-.05,0,[.95,1.05,.8]);p(sp(.045),scf,0,hy-.115,.08)}
else{const hc=f?0x4a2a14:0x2a1a10;if(f){p(sp(.138,0,PI*.4),hc,0,hy+.01,-.01,0,[.97,1.05,1.02]);p(sp(.13),hc,0,hy-.06,-.06,0,[.9,1.4,.8])}else{p(sp(.145,0,PI*.4),o.c,0,hy+.01,0);p(bo(.2,.015,.12),o.c,0,hy+.065,.15)}p(bo(.09,.045,.01),0xffffff,.08,y0+H-.15,.135)}
G.userData={AR,t,LG,o,OB};PPL.push(G);G.rotation.order='YXZ';G.position.set(o.x,o.y,o.z);G.rotation.y=o.ry||0;sc.add(G);if(o.fn){ac(t,o.hint,o.fn);ac(hd,o.hint,o.fn)}return G}
const CASH=[];function man(x,y,z,c,fn,ry,f){const G=person({x,y,z,c,fn,ry,f,hint:'Продавец'});CASH.push({G,ry0:ry||0,w:0});return G}
function gran(x,z){let q=0;const fn=()=>{
 if(!q){const ks=Object.keys(FP).sort(()=>Math.random()-.5).slice(0,2+(Math.random()*2|0));q={ks,r:ks.reduce((a,k)=>a+FP[k],0)+50+(Math.random()*51|0)};$('q').textContent='Квест: '+ks.join(', ')+' → '+q.r+' грн';
  return msg('«О, внучок, привет… я уже такая старенькая. Купи мне, пожалуйста: '+ks.join(', ')+'. За это дам '+q.r+' грн»',7500)}
 if(!q.ks.every(k=>has(k)))return msg('«Внучок, ты принёс: '+q.ks.join(', ')+'?»',4500);
 q.ks.forEach(k=>inv.splice(inv.indexOf(k),1));money+=q.r;$('q').textContent='';msg('«Спасибо, внучок!» Получено '+q.r+' грн');q=0;hud()};person({x,y:0,z,sit:1,gran:1,fn,hint:'Бабушка'})}
function spawnNpc(S){const g=new T.Group(),hs=Math.random()<.5,a=(ge,c,x,y,z)=>{const o=new T.Mesh(ge,M(c));o.position.set(x,y,z);g.add(o);return o},
 b=a(new T.BoxGeometry(.55,.9,.35),0x4a5a3a,0,1.15,0);a(new T.SphereGeometry(.17,8,8),0xe3b896,0,1.75,0);a(new T.BoxGeometry(.45,.7,.3),0x2a2a3a,0,.35,0);
 if(hs)a(new T.BoxGeometry(.05,.05,.45),0xcccccc,.35,1.1,.3);g.position.set(S.x+8,UY,S.z+3);g.traverse(o=>{o.castShadow=o.receiveShadow=true});sc.add(g);npc={g,hs,S,cd:0,gave:0,b};
 ac(b,'Другой диггер',()=>{if(npc.hs)return msg('Диггер молча поворачивается. В руке блеснул нож!');if(npc.gave)return msg('Диггер: «Удачи внизу, братан!»');npc.gave=1;const it=Math.random()<.5?'Аптечка':'Фильтр';inv.push(it);hud();msg('Диггер: «Привет! Давай держаться вместе. Держи: '+it+'»')});
 msg(hs?'В темноте слышны чужие шаги…':'В темноте кто-то стоит. Присмотрись.')}
function killNpc(){if(npc){sc.remove(npc.g);acts.splice(acts.indexOf(npc.b),1);npc=null}}
const SH=[],hand=new T.Group(),MC={'ГП-5':[0xb06a10,0x336600,0x888888],'ПДФ-6':[0x3a2408,0x9a6b20,0xdddddd],'ГП-7':[0xb87a10,0x2a2a2a,0x555555],'ДП-6М':[0x2a2a2a,0x1d3a14,0x999999],'РПГ-67':[0xd8d4c8,0x6a6a60,0xcccccc],'ГП-9':[0x2e2e2e,0x3a4a2a,0xbbbbbb],'ПМК-3':[0x4a4a40,0x2a3a22,0x999999]};
hand.position.set(.24,-.22,-.5);cam.add(hand);let rcv,rtx;
function mask3(n,u){const[c,f,g]=MC[n],G=new T.Group(),V=['ГП-5','ГП-7','ПДФ-6','ДП-6М','ГП-9','ПМК-3','РПГ-67'].indexOf(n),ex=V==1?1.3:1,K=0x161616,PI=Math.PI;let P=G;
const mt=(q,o,ge)=>{if(u){const m={color:q};if(o.t){m.transparent=true;m.opacity=o.t}else{const nr=ge.attributes.normal,cl=new Float32Array(nr.count*3);for(let i=0;i<nr.count;i++){const k=Math.max(.4,Math.min(1.15,.72+(nr.getY(i)*.7+nr.getZ(i)*.6-nr.getX(i)*.4)*.45));cl[i*3]=cl[i*3+1]=cl[i*3+2]=k}ge.setAttribute('color',new T.BufferAttribute(cl,3));m.vertexColors=true}return MB(m)}return new T.MeshPhongMaterial({color:q,shininess:o.s||30,specular:o.t?0xffffff:0x333333,transparent:!!o.t,opacity:o.t||1})},
a=(ge,q,x,y,z,o)=>{o=o||{};o.rx&&ge.rotateX(o.rx);o.ry&&ge.rotateY(o.ry);o.rz&&ge.rotateZ(o.rz);o.k&&ge.scale(o.k[0],o.k[1],o.k[2]);const m=new T.Mesh(ge,mt(q,o,ge));m.position.set(x,y,z);P.add(m);return m},
cy=(r,h,s)=>new T.CylinderGeometry(r,r,h,s||18),
can=(x,y,z,rx,rz)=>{P=new T.Group();P.position.set(x,y,z);P.rotation.set(rx||0,0,rz||0);G.add(P);a(cy(.085,.17),f,0,0,0);a(cy(.092,.02),g,0,.09,0,{s:80});a(cy(.092,.02),g,0,-.09,0,{s:80});for(const q of[-.04,0,.04])a(cy(.0865,.008),K,0,q,0);a(cy(.035,.05,10),g,0,.125,0,{s:80});a(new T.TorusGeometry(.035,.007,6,12),K,0,.125,0,{rx:PI/2});P=G};
if(V==6){a(new T.SphereGeometry(.14,16,12),c,0,0,.05,{k:[1.15,.85,.75],s:20});for(const s of[-1,1]){a(cy(.06,.05,16),g,s*.12,-.02,.14,{rx:PI/2,s:60});a(cy(.045,.03,12),f,s*.12,-.02,.17,{rx:PI/2})}a(cy(.03,.03,10),K,0,-.09,.15,{rx:PI/2});a(new T.TorusGeometry(.15,.008,6,16,PI),K,0,0,0,{rx:-PI/2,k:[1,1,.8]});return G}
a(new T.SphereGeometry(.2,20,16),c,0,0,0,{k:[1,1.12,.8],s:22});
a(new T.SphereGeometry(.112,14,10),c,0,-.13,.07,{k:[1,.8,.95],s:22});
a(new T.SphereGeometry(.05,10,8),c,0,.02,.158,{k:[1.4,.8,.7],s:22});
for(const y of[.07,-.05])a(new T.TorusGeometry(.207,.01,6,20,PI),K,0,y,0,{rx:-PI/2,k:[1,1,.82]});
for(const s of[-1,1]){const x=s*.085*(V==1?1.05:1);
 a(new T.TorusGeometry(.064,.013,8,18),c,x,.05,.148,{k:[ex,1,1],s:22});
 a(new T.TorusGeometry(.056,.01,8,18),g,x,.05,.162,{k:[ex,1,1],s:90});
 a(new T.SphereGeometry(.056,14,8),0x24444a,x,.05,.152,{k:[ex,1,.32],t:.62,s:120});
 a(new T.CircleGeometry(.011,8),0xffffff,x-s*.02*ex,.075,.176,{t:.55})}
if(V!=2){a(cy(.05,.04,16),g,0,-.105,.168,{rx:PI/2,s:90});a(new T.TorusGeometry(.05,.008,6,16),K,0,-.105,.19);a(cy(.03,.05,10),g,0,-.19,.13,{s:80})}
if(!V||V==5){const mi=V==5?-1:1,V3=(x,y,z)=>new T.Vector3(x*mi,y,z),cv=new T.CatmullRomCurve3([V3(0,-.2,.13),V3(.04,-.27,.16),V3(.02,-.32,.13),V3(-.025,-.35,.1)]);a(new T.TubeGeometry(cv,14,.02,8),K,0,0,0,{s:10});cv.getPoints(10).forEach(q=>a(new T.SphereGeometry(.027,8,6),K,q.x,q.y,q.z,{s:10}));can(-.13*mi,-.42,.1,0,-mi)}
else if(V==1){a(cy(.04,.07,12),g,-.19,-.1,.07,{rz:PI/2,s:80});can(-.29,-.1,.07,0,-PI/2)}
else if(V==4){a(new T.SphereGeometry(.17,16,10),0x24444a,0,.05,.13,{k:[1.05,.55,.45],t:.4,s:120});a(cy(.04,.07,12),g,.19,-.1,.07,{rz:PI/2,s:80});can(.29,-.1,.07,0,PI/2)}else{can(0,-.2,.27,-PI/2,0);if(V==3){a(cy(.035,.2,12),0x4a4f3c,.13,-.2,.26,{rx:PI/2});a(cy(.037,.02,12),K,.13,-.2,.3,{rx:PI/2})}}
return G}

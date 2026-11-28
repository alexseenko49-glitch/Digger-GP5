/* ===== ДОПОЛНЕНИЕ 15: RTX в духе S.T.A.L.K.E.R. 2 — холодная палитра Зоны, густой туман, приземная дымка, споры, плёночная подача ===== */
(()=>{try{
const cl=(v,a=0,b=1)=>Math.min(b,Math.max(a,v)),mx=(a,b,t)=>a+(b-a)*t,
FD=new T.Color(0x8e9d96),FN=new T.Color(0x0e1820),SG=new T.Color(0xdcdfcc),TC=new T.Color(),MC=new T.Color(),
SV={c:new T.Color(),k:new T.Color(),s:new T.Color(),d:0,e:0,on:0},N=256,cvn=document.createElement('canvas');
cvn.width=cvn.height=N;
/* бесшовный fbm-шум для слоёв дымки */
{const cx=cvn.getContext('2d'),im=cx.createImageData(N,N),lat=[],sm=t=>t*t*(3-2*t);
 for(let o=0;o<4;o++){const g=6<<o,a=new Float32Array(g*g);for(let i=0;i<a.length;i++)a[i]=Math.random();lat.push([g,a])}
 for(let y=0;y<N;y++)for(let x=0;x<N;x++){let v=0,am=.5,s=0;
  for(const[g,a]of lat){const fx=x/N*g,fy=y/N*g,x0=fx|0,y0=fy|0,u=sm(fx-x0),w=sm(fy-y0),x1=(x0+1)%g,y1=(y0+1)%g;
   v+=((a[y0*g+x0]*(1-u)+a[y0*g+x1]*u)*(1-w)+(a[y1*g+x0]*(1-u)+a[y1*g+x1]*u)*w)*am;s+=am;am*=.5}
  const i=(y*N+x)*4;im.data[i]=im.data[i+1]=im.data[i+2]=255;im.data[i+3]=cl((v/s-.36)*2.2)*255}
 cx.putImageData(im,0,0)}
/* 4 слоя приземной дымки вокруг игрока */
const ML=[0,1,2,3].map(i=>{const r=10+i*3,tx=new T.CanvasTexture(cvn);tx.wrapS=tx.wrapT=T.RepeatWrapping;tx.repeat.set(r,r);
 const m=new T.Mesh(new T.PlaneGeometry(700,700),new T.MeshBasicMaterial({map:tx,transparent:true,opacity:0,depthWrite:false,fog:false,side:T.DoubleSide}));
 m.rotation.x=-Math.PI/2;m.renderOrder=3+i;m.frustumCulled=false;m.visible=false;sc.add(m);return{m,tx,i,w:700/r}});
/* споры / пепел в воздухе */
const sp2=document.createElement('canvas');sp2.width=sp2.height=32;
{const x=sp2.getContext('2d'),g=x.createRadialGradient(16,16,0,16,16,16);g.addColorStop(0,'rgba(255,255,255,1)');g.addColorStop(.4,'rgba(255,255,255,.35)');g.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=g;x.fillRect(0,0,32,32)}
const SN=170,sp=new Float32Array(SN*3),vv=[];for(let i=0;i<SN;i++)vv.push([(Math.random()-.5)*.5,.04+Math.random()*.16,(Math.random()-.5)*.5,Math.random()*6.28]);
const sg=new T.BufferGeometry();sg.setAttribute('position',new T.BufferAttribute(sp,3));
const SP=new T.Points(sg,new T.PointsMaterial({map:new T.CanvasTexture(sp2),size:.11,transparent:true,opacity:0,depthWrite:false,fog:false,color:0xe9eddc}));SP.frustumCulled=false;SP.visible=false;sc.add(SP);
/* экранные слои: оливково-серый грейдинг, холодное небо / тёмный низ, тяжёлая виньетка */
const pa=R.domElement.parentNode,mk=css=>{const d=document.createElement('div');d.style.cssText='position:fixed;inset:0;pointer-events:none;opacity:0;transition:opacity .5s;'+css;R.domElement.after(d);return d},
gA=mk('mix-blend-mode:color;background:#5b7a6a'),
gB=mk('mix-blend-mode:soft-light;background:linear-gradient(180deg,rgba(150,185,195,.55),rgba(0,0,0,0) 42%,rgba(25,18,6,.6))'),
gV=mk('background:radial-gradient(ellipse at 50% 46%,transparent 40%,rgba(3,7,5,.5) 72%,rgba(2,4,3,.85) 100%)');
let gta=null,k=0,ema=.016,lo=0,ini=0,said=0,want='',norm='';
const _g=gfx;gfx=function(dt,t){
 /* вернуть исходные значения, чтобы остальные модули (дождь, лучи, трава) видели «чистое» состояние */
 if(SV.on){sc.fog.density=SV.d;sc.fog.color.copy(SV.c);dome.material.color.copy(SV.k);R.toneMappingExposure=SV.e;sun.color.copy(SV.s);SV.on=0}
 _g(dt,t);
 try{const on=GS.rtx?1:0;k+=(on-k)*Math.min(1,dt*2.2);if(on&&dt>0){ema+=(dt-ema)*.04;lo=ema>.05?1:ema<.032?0:lo}
 const out=zn=='out',s=Math.sin(TOD*6.2832),day=cl(s*1.6+.35),nl=cl(.5-s*2),f=out?k:0;
 if(k>.01){
  SV.d=sc.fog.density;SV.c.copy(sc.fog.color);SV.k.copy(dome.material.color);SV.e=R.toneMappingExposure;SV.s.copy(sun.color);SV.on=1;
  R.toneMappingExposure=SV.e*(1-.09*k);
  if(f>0){sc.fog.density=SV.d*(1+.75*f)+.0014*f;
   TC.copy(FD).lerp(FN,nl);sc.fog.color.lerp(TC,.7*f);
   dome.material.color.setRGB(mx(1,.78,f),mx(1,.86,f),mx(1,.84,f));sun.color.lerp(SG,.4*f)}}
 /* приземная дымка */
 MC.copy(FD).lerp(FN,nl);
 ML.forEach(l=>{const v=f>.02&&l.i<(lo?2:4);l.m.visible=v;if(v){l.m.position.set(P.x,P.y-1.35+l.i*.62,P.z);
  l.tx.offset.set(P.x/l.w+t*1e-5*(.6+l.i*.35)*(l.i%2?1:-1),-P.z/l.w+t*1e-5*(.3+l.i*.2));
  l.m.material.opacity=f*(.09+.05*nl)*(1.1-.1*l.i);l.m.material.color.copy(MC)}});
 /* споры */
 if(f>.02&&!lo){if(!ini){ini=1;for(let i=0;i<SN;i++){sp[i*3]=P.x+(Math.random()-.5)*36;sp[i*3+1]=P.y-2+Math.random()*9;sp[i*3+2]=P.z+(Math.random()-.5)*36}}
  if(dt>0)for(let i=0;i<SN;i++){const v=vv[i],q=i*3;sp[q]+=(v[0]+Math.sin(t*.0007+v[3])*.25)*dt;sp[q+1]+=v[1]*dt;sp[q+2]+=(v[2]+Math.cos(t*.0006+v[3])*.25)*dt;
   if(sp[q]-P.x>18)sp[q]-=36;else if(sp[q]-P.x<-18)sp[q]+=36;if(sp[q+2]-P.z>18)sp[q+2]-=36;else if(sp[q+2]-P.z<-18)sp[q+2]+=36;if(sp[q+1]>P.y+7)sp[q+1]=P.y-2}
  sg.attributes.position.needsUpdate=true;SP.visible=true;SP.material.opacity=f*.6;SP.material.color.setHex(0xe9eddc).lerp(MC.setHex(0x9fc0b0),nl)}
 else SP.visible=false;
 /* экранный грейдинг; GTA-слой из модуля 6 прячем, пока включён Зона-режим */
 const q=k*(out?1:.55);gA.style.opacity=(.26*q*(1-.3*nl)).toFixed(3);gB.style.opacity=(.7*q).toFixed(3);gV.style.opacity=(.95*k).toFixed(3);
 if(k>.5){if(!gta)gta=[...pa.children].filter(d=>d.tagName=='DIV'&&/20,\s*110,\s*150/.test(d.style.cssText));gta.forEach(d=>d.style.display='none')}
 else if(gta&&k<.05)gta.forEach(d=>d.style.display='');
 if(on){const w='contrast('+(1.2+.06*nl).toFixed(2)+') saturate('+(.74-.1*nl).toFixed(2)+') brightness('+(.97+.06*nl).toFixed(2)+')',st=R.domElement.style;
  if(w!==want){want=w;st.filter=w;norm=st.filter}else if(st.filter!==norm){st.filter=w;norm=st.filter}
  if(out&&!said){said=1;msg('RTX: атмосфера Зоны — холодная палитра, туман, споры',3800)}}
 }catch(e){console.warn('RTX S2',e)}};
}catch(e){console.warn('RTX S.T.A.L.K.E.R. 2',e)}})();

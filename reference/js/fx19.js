
/* ===== RTX: реалистичная еда и вода (модели с отражениями, лаком, фольгой; пруд с волнами, бликами и берегом) ===== */
(()=>{
const TH=THREE,PI=Math.PI,rn=Math.random,AN=R.capabilities.getMaxAnisotropy();
const tx=(w,h,f)=>{const c=document.createElement('canvas');c.width=w;c.height=h;f(c.getContext('2d'),w,h);const t=new TH.CanvasTexture(c);t.anisotropy=AN;t.wrapS=t.wrapT=TH.RepeatWrapping;return t};
const ET=new TH.CanvasTexture(dome.material.map.image);ET.mapping=TH.EquirectangularReflectionMapping;
const MS=[],C={},c=(k,f)=>C[k]||(C[k]=f());
const PH=(o,e)=>{const m=new TH.MeshPhysicalMaterial(Object.assign({roughness:.5,metalness:0,envMap:ET,envMapIntensity:e==null?.6:e},o));m.userData.e=m.envMapIntensity;MS.push(m);return m};
const ms=(g,m,x,y,z)=>{const o=new TH.Mesh(g,m);o.position.set(x||0,y||0,z||0);return o};
const lathe=(p,n)=>new TH.LatheGeometry(p.map(q=>new TH.Vector2(q[0],q[1])),n||32);
const noise=(x,w,h,n,a)=>{for(let i=0;i<n;i++){x.fillStyle='rgba('+(rn()<.5?'0,0,0':'255,255,255')+','+rn()*a+')';x.fillRect(rn()*w,rn()*h,1+rn()*2,1+rn()*2)}};
const FX={};
/* ---- хлеб: корка с надрезами, мучная пыль ---- */
FX['Хлеб']=()=>{const g=new TH.Group(),t=c('brT',()=>tx(256,128,(x,w,h)=>{const q=x.createLinearGradient(0,0,0,h);q.addColorStop(0,'#a95e26');q.addColorStop(.5,'#dc9a44');q.addColorStop(1,'#a45c26');x.fillStyle=q;x.fillRect(0,0,w,h);noise(x,w,h,1600,.25);for(let i=0;i<260;i++){x.fillStyle='rgba(255,240,210,'+rn()*.35+')';x.fillRect(rn()*w,rn()*h*.7,1+rn()*2,1)}})),
 m=c('brM',()=>PH({map:t,bumpMap:t,bumpScale:2,roughness:.85},.12)),b=ms(c('sph',()=>new TH.SphereGeometry(1,32,20)),m,0,.13,0);b.scale.set(.34,.16,.18);g.add(b);
 const cm=c('brC',()=>PH({color:0xf0d49a,roughness:.9},.1));for(let i=-1;i<2;i++){const x=i*.12,s=ms(c('sph'),cm,x,.13+.16*Math.sqrt(1-(x/.34)*(x/.34))+.002,0);s.scale.set(.05,.008,.11);s.rotation.y=.5;g.add(s)}return g};
/* ---- колбаса: оболочка с жиром, шпагат, нарезка ---- */
FX['Колбаса']=()=>{const g=new TH.Group(),t=c('saT',()=>tx(256,128,(x,w,h)=>{x.fillStyle='#8c2a24';x.fillRect(0,0,w,h);for(let i=0;i<700;i++){x.fillStyle=rn()<.45?'rgba(240,225,200,'+(.45+rn()*.4)+')':'rgba(50,8,8,'+rn()*.4+')';x.beginPath();x.arc(rn()*w,rn()*h,.8+rn()*2.2,0,7);x.fill()}x.fillStyle='rgba(255,255,255,.06)';for(let i=0;i<h;i+=8)x.fillRect(0,i,w,2)})),
 m=c('saM',()=>PH({map:t,bumpMap:t,bumpScale:1,roughness:.36,clearcoat:.7,clearcoatRoughness:.3},.55)),p=[];
 for(let i=0;i<=8;i++){const a=-PI/2+i/8*PI/2;p.push([Math.cos(a)*.065,-.185+Math.sin(a)*.065])}for(let i=0;i<=8;i++){const a=i/8*PI/2;p.push([Math.cos(a)*.065,.185+Math.sin(a)*.065])}
 const s=ms(c('saG',()=>lathe(p,28)),m,0,.07,0);s.rotation.z=PI/2;g.add(s);
 const tw=c('twM',()=>PH({color:0xd8c89c,roughness:1},.05)),tg=c('twG',()=>new TH.TorusGeometry(.066,.004,6,20));for(const q of[-.2,.2]){const r=ms(tg,tw,q,.07,0);r.rotation.y=PI/2;g.add(r)}
 const cut=c('saC',()=>{const ct=tx(128,128,(x,w,h)=>{x.fillStyle='#b9564a';x.fillRect(0,0,w,h);for(let i=0;i<90;i++){x.fillStyle=rn()<.6?'#f0e0d0':'#7a2a24';x.beginPath();x.arc(rn()*w,rn()*h,2+rn()*5,0,7);x.fill()}x.strokeStyle='#8c2a24';x.lineWidth=8;x.beginPath();x.arc(64,64,60,0,7);x.stroke()});return[m,PH({map:ct,roughness:.5,clearcoat:.4},.3),m]}),cg=c('saS',()=>new TH.CylinderGeometry(.062,.062,.014,28));
 [[.08,.007,.14,0],[.16,.012,.12,.2]].forEach(q=>{const o=ms(cg,cut,q[0],q[1],q[2]);o.rotation.y=q[3];g.add(o)});return g};
/* ---- консервы: металл, ободок, этикетка, кольцо ---- */
FX['Консервы']=()=>{const g=new TH.Group(),mt=c('cnM',()=>PH({color:0xc6cbd0,metalness:.95,roughness:.28},1.3)),
 b=ms(c('cnG',()=>lathe([[0,0],[.108,0],[.121,.008],[.121,.014],[.1155,.018],[.1155,.18],[.121,.186],[.121,.198],[.126,.203],[.126,.209],[.1,.209],[.1,.2],[0,.2]],40)),mt);g.add(b);
 const lt=c('cnT',()=>tx(512,128,(x,w,h)=>{x.fillStyle='#b32a1f';x.fillRect(0,0,w,h);x.fillStyle='#f2e6c8';x.fillRect(0,38,w,52);x.fillStyle='#e8b830';x.fillRect(0,32,w,6);x.fillRect(0,90,w,6);x.fillStyle='#8a1a12';x.font='bold 40px Oswald,Arial Narrow,sans-serif';x.textAlign='center';x.fillText('ТУШЁНКА',128,76);x.fillStyle='#f2e6c8';x.font='bold 22px Oswald,Arial,sans-serif';x.fillText('ГОВЯДИНА · ГОСТ',128,22);x.fillText('525 г',128,118);noise(x,w,h,500,.12)}));
 lt.repeat.set(1,1);const l=ms(c('cnL',()=>new TH.CylinderGeometry(.1218,.1218,.11,48,1,true)),c('cnLM',()=>PH({map:lt,roughness:.55,clearcoat:.3},.4)),0,.1,0);l.rotation.y=PI*.5;g.add(l);
 const ring=ms(c('cnR',()=>new TH.TorusGeometry(.024,.004,8,20)),mt,.04,.212,0);ring.rotation.x=PI/2;g.add(ring);const tab=ms(c('cnB',()=>new TH.BoxGeometry(.06,.003,.03)),mt,.02,.21,0);g.add(tab);
 for(const r of[.045,.07]){const q=ms(c('cnQ'+r,()=>new TH.TorusGeometry(r,.0018,6,36)),mt,0,.2,0);q.rotation.x=PI/2;g.add(q)}return g};
/* ---- шоколад: фольга, дольки-пирамидки с глянцем ---- */
FX['Шоколад']=()=>{const g=new TH.Group();g.rotation.x=-.5;
 const wt=c('chT',()=>tx(256,256,(x,w,h)=>{x.fillStyle='#b8281c';x.fillRect(0,0,w,h);x.fillStyle='#e5b53a';x.fillRect(0,100,w,56);x.fillStyle='#7a1010';x.font='bold 44px Oswald,Arial Narrow,sans-serif';x.textAlign='center';x.fillText('ШОКОЛАД',w/2,142);x.fillStyle='#f6e6b0';x.font='bold 22px Oswald,Arial,sans-serif';x.fillText('ТЁМНЫЙ · 72%',w/2,196);noise(x,w,h,900,.12)})),
 wm=c('chW',()=>PH({map:wt,bumpMap:wt,bumpScale:.8,roughness:.3,metalness:.55},1)),pl=c('chP',()=>PH({color:0xb8281c,roughness:.3,metalness:.55},1));
 g.add(ms(c('chB',()=>new TH.BoxGeometry(.17,.045,.22)),[pl,pl,wm,pl,pl,pl],-.1,.1,0));
 g.add(ms(c('chF',()=>new TH.BoxGeometry(.172,.049,.04)),c('chFM',()=>PH({color:0xd9dde0,metalness:1,roughness:.2},1.4)),-.1,.1,-.075));
 const cm=c('chC',()=>PH({color:0x3a1a0c,roughness:.3,clearcoat:.8,clearcoatRoughness:.25},.7)),cg=c('chG',()=>new TH.CylinderGeometry(.036,.046,.04,4,1));
 for(let i=0;i<3;i++)for(let j=0;j<2;j++){const o=ms(cg,cm,i*.075+.04,.1,-.055+j*.11);o.rotation.y=PI/4;o.scale.set(1,1,1.4);g.add(o)}return g};
/* ---- бутылка ПЭТ: прозрачный корпус, жидкость, пузырьки, конденсат ---- */
const bottle=(liq,cap,bg,fg,txt,fizz)=>{const g=new TH.Group(),k=txt+liq,
 sh=c('btS',()=>PH({color:0xeaf6ff,roughness:.03,transparent:true,opacity:.3,side:TH.DoubleSide,depthWrite:false,clearcoat:1,clearcoatRoughness:.02,reflectivity:.8},2.6)),
 sg=c('btG',()=>lathe([[0,0],[.042,0],[.06,.005],[.069,.018],[.0665,.03],[.07,.04],[.07,.28],[.064,.31],[.046,.333],[.031,.347],[.031,.362]])),
 lq=c('lq'+k,()=>PH({color:liq,roughness:.04,transparent:true,opacity:.8,side:TH.DoubleSide,depthWrite:false,clearcoat:1},1.1)),
 lg=c('lqG',()=>lathe([[0,.004],[.042,.004],[.058,.012],[.0655,.028],[.0655,.25],[.0635,.255],[0,.255]]));
 const a=ms(lg,lq);a.renderOrder=1;g.add(a);const b=ms(sg,sh);b.renderOrder=2;g.add(b);
 const lt=c('lb'+k,()=>tx(256,64,(x,w,h)=>{x.fillStyle=bg;x.fillRect(0,0,w,h);x.fillStyle=fg;x.fillRect(0,0,w,7);x.fillRect(0,h-7,w,7);x.globalAlpha=.35;for(let i=0;i<5;i++){x.beginPath();x.moveTo(0,28+i*5);for(let u=0;u<=w;u+=8)x.lineTo(u,28+i*5+Math.sin(u/14+i)*4);x.lineWidth=2;x.strokeStyle=fg;x.stroke()}x.globalAlpha=1;x.fillStyle=fg;x.font='bold 30px Oswald,Arial Narrow,sans-serif';x.textAlign='center';x.fillText(txt,w*.25,44);x.fillText(txt,w*.75,44)}));
 const l=ms(c('lbG',()=>new TH.CylinderGeometry(.0712,.0712,.1,36,1,true)),c('lbM'+k,()=>PH({map:lt,roughness:.5,clearcoat:.2},.4)),0,.13,0);g.add(l);
 const cp=ms(c('cpG',()=>new TH.CylinderGeometry(.033,.034,.04,32)),c('cp'+cap,()=>PH({color:cap,roughness:.28,clearcoat:.6},.7)),0,.378,0);g.add(cp);
 const rg=ms(c('rgG',()=>new TH.TorusGeometry(.0325,.0028,6,24)),c('rgM',()=>PH({color:0xdde8ee,roughness:.2,transparent:true,opacity:.7},.8)),0,.351,0);rg.rotation.x=PI/2;g.add(rg);
 const im=(geo,mat,n,f)=>{const q=new TH.InstancedMesh(geo,mat,n),m4=new TH.Matrix4(),p=new TH.Vector3(),s=new TH.Vector3(),qt=new TH.Quaternion();for(let i=0;i<n;i++){f(p,s,i);m4.compose(p,qt,s);q.setMatrixAt(i,m4)}q.frustumCulled=false;q.renderOrder=3;return q};
 if(fizz)g.add(im(c('bbG',()=>new TH.SphereGeometry(.0045,6,4)),c('bbM',()=>PH({color:0xffffff,roughness:.1,transparent:true,opacity:.55,depthWrite:false},1)),26,(p,s)=>{const r=Math.sqrt(rn())*.055,t=rn()*6.28;p.set(Math.cos(t)*r,.02+rn()*.23,Math.sin(t)*r);s.setScalar(.5+rn()*1.2)}));
 g.add(im(c('cdG',()=>new TH.SphereGeometry(.0035,6,4)),c('cdM',()=>PH({color:0xffffff,roughness:0,transparent:true,opacity:.5,depthWrite:false,clearcoat:1},2.2)),46,(p,s)=>{const t=rn()*6.28;p.set(Math.cos(t)*.0715,.04+rn()*.24,Math.sin(t)*.0715);s.set(.8+rn()*.8,1+rn()*1.6,.5)}));
 return g};
FX['Вода']=()=>bottle(0xa9dcff,0x2a7fd0,'#f4fbff','#2a7fd0','ВОДА',0);
FX['Лимонад']=()=>bottle(0xe9f06a,0xd42a2a,'#2a9a3a','#f7f2a8','ЛИМОНАД',1);
/* ---- молоко: картонная пачка с рисунком ---- */
FX['Молоко']=()=>{const g=new TH.Group(),t=c('mlT',()=>tx(256,256,(x,w,h)=>{x.fillStyle='#f8f8f4';x.fillRect(0,0,w,h);x.fillStyle='#2a6ac0';x.fillRect(0,150,w,106);x.fillStyle='#1a4a98';x.beginPath();x.moveTo(0,150);for(let u=0;u<=w;u+=8)x.lineTo(u,150+Math.sin(u/22)*8);x.lineTo(w,170);x.lineTo(0,170);x.fill();x.fillStyle='#1a4a98';x.font='bold 46px Oswald,Arial Narrow,sans-serif';x.textAlign='center';x.fillText('МОЛОКО',w/2,96);x.fillStyle='#fff';x.font='bold 26px Oswald,Arial,sans-serif';x.fillText('2,5% · 1 л',w/2,214);x.fillStyle='rgba(40,40,60,.8)';for(const[a,b,r]of[[40,40,16],[210,60,12],[60,120,10]]){x.beginPath();x.ellipse(a,b,r,r*.7,.5,0,7);x.fill()}noise(x,w,h,400,.05)})),
 m=c('mlM',()=>PH({map:t,roughness:.38,clearcoat:.35,clearcoatRoughness:.3},.4)),wm=c('mlW',()=>PH({color:0xf4f4f0,roughness:.4,clearcoat:.3},.4));
 g.add(ms(c('mlB',()=>new TH.BoxGeometry(.16,.24,.16)),m,0,.12,0));
 for(const q of[-1,1]){const r=ms(c('mlR',()=>new TH.BoxGeometry(.1,.012,.16)),wm,q*.04,.26,0);r.rotation.z=-q*.75;g.add(r)}
 g.add(ms(c('mlF',()=>new TH.BoxGeometry(.012,.04,.16)),wm,0,.3,0));g.add(ms(c('mlC',()=>new TH.CylinderGeometry(.016,.018,.02,20)),c('mlCM',()=>PH({color:0x2a6ac0,roughness:.3,clearcoat:.5},.6)),.04,.285,0));return g};
/* ---- чипсы: надутый пакет из фольги ---- */
FX['Чипсы']=()=>{const g=new TH.Group(),ft=c('cpT',()=>tx(256,256,(x,w,h)=>{x.fillStyle='#c9302a';x.fillRect(0,0,w,h);noise(x,w,h,2600,.3);for(let i=0;i<40;i++){x.strokeStyle='rgba(255,255,255,'+rn()*.25+')';x.lineWidth=1+rn()*2;x.beginPath();x.moveTo(rn()*w,rn()*h);x.lineTo(rn()*w,rn()*h);x.stroke()}})),
 fm=c('cpM',()=>PH({map:ft,bumpMap:ft,bumpScale:3,roughness:.32,metalness:.55},1.1)),b=ms(c('sph2',()=>new TH.SphereGeometry(1,28,20)),fm,0,.19,0);b.scale.set(.135,.18,.034);g.add(b);
 const pt=c('cpP',()=>tx(256,320,(x,w,h)=>{const q=x.createRadialGradient(128,140,10,128,140,120);q.addColorStop(0,'#ffe25a');q.addColorStop(1,'#f2a81c');x.fillStyle=q;x.beginPath();x.arc(128,140,118,0,7);x.fill();for(let i=0;i<6;i++){x.fillStyle='#e8b04a';x.strokeStyle='#8a5a1a';x.lineWidth=3;x.beginPath();x.ellipse(60+i%3*65,90+(i>>1)*50,34,22,i*.7,0,7);x.fill();x.stroke()}x.fillStyle='#fff';x.strokeStyle='#8a1a12';x.lineWidth=8;x.font='bold 54px Oswald,Arial Narrow,sans-serif';x.textAlign='center';x.strokeText('ХРУСТ',128,290);x.fillText('ХРУСТ',128,290)}));
 g.add(ms(c('cpD',()=>new TH.PlaneGeometry(.19,.24)),c('cpPM',()=>PH({map:pt,transparent:true,roughness:.4,metalness:.3},.8)),0,.19,.0375));
 const sm=c('cpS',()=>PH({color:0xb8281c,roughness:.3,metalness:.6,bumpMap:tx(32,32,(x,w,h)=>{x.fillStyle='#888';x.fillRect(0,0,w,h);x.fillStyle='#fff';for(let i=0;i<w;i+=4)x.fillRect(i,0,2,h)}),bumpScale:2},1)),sg=c('cpSG',()=>new TH.BoxGeometry(.27,.03,.012));g.add(ms(sg,sm,0,.375,0),ms(sg,sm,0,.01,0));return g};
/* ---- включение RTX-версий предметов рядом с игроком ---- */
const REG=window.FXR||[];let prev=-1,fr=0;
/* ---- пруд: шейдер воды (волны, Френель, блики солнца, дождь, мальки), камни, камыш, кувшинки ---- */
let pond=null,tried=0;const fish={x:0,y:0,t:-1,n:3},SD=new TH.Vector3(),LC=new TH.Color(),HC=new TH.Color(),SC=new TH.Color(),N1=new TH.Color(0x050a1c),D1=new TH.Color(0x3f82d4);
const wob=a=>.05*Math.sin(a*3+1)+.04*Math.sin(a*5+2)+.03*Math.sin(a*7+.5);
const VS='varying vec3 vW;varying vec2 vP;\n#include <fog_pars_vertex>\nvoid main(){vec4 wp=modelMatrix*vec4(position,1.);vW=wp.xyz;vP=position.xy;vec4 mvPosition=viewMatrix*wp;gl_Position=projectionMatrix*mvPosition;\n#include <fog_vertex>\n}';
const FS='uniform float uT,uDay,uRain;uniform vec3 uL,uLC,uHor,uSky,uFish;varying vec3 vW;varying vec2 vP;\n#include <common>\n#include <fog_pars_fragment>\n'
+'float hs(vec2 p){return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);}\n'
+'float nz(vec2 p){vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);return mix(mix(hs(i),hs(i+vec2(1.,0.)),f.x),mix(hs(i+vec2(0.,1.)),hs(i+vec2(1.,1.)),f.x),f.y);}\n'
+'void main(){vec2 p=vP;float an=atan(p.y,p.x);float r=length(p/vec2(6.7,4.7))+.05*sin(an*3.+1.)+.04*sin(an*5.+2.)+.03*sin(an*7.+.5);float edge=1.-r;if(edge<0.)discard;\n'
+' float depth=clamp(edge*3.2,0.,1.);vec2 g=vec2(0.);\n'
+' for(int i=0;i<4;i++){float a=float(i)*1.7+.5;vec2 d=vec2(cos(a),sin(a));float f=1.3+float(i)*.9;g+=d*cos(dot(p,d)*f+uT*(.7+float(i)*.25))*f*.011;}\n'
+' g+=(vec2(nz(p*3.+uT*.4),nz(p*3.+9.-uT*.35))-.5)*.05;\n'
+' vec2 cl=floor(p*2.4),fl=fract(p*2.4)-.5;vec2 ce=(vec2(hs(cl+1.),hs(cl+2.))-.5)*.6;float tt=fract(uT*.8+hs(cl));float dd=length(fl-ce);float rg=sin((dd-tt*.45)*48.)*exp(-abs(dd-tt*.45)*20.)*(1.-tt);g+=normalize(fl-ce+1e-4)*rg*uRain*.07;\n'
+' if(uFish.z>=0.){vec2 q=p-uFish.xy;float fd=length(q),fa=fd-uFish.z*.9;g+=normalize(q+1e-4)*sin(fa*30.)*exp(-abs(fa)*9.)*exp(-uFish.z*.7)*.05;}\n'
+' vec3 N=normalize(vec3(-g.x,1.,-g.y));vec3 V=normalize(cameraPosition-vW);float ct=clamp(dot(N,V),0.,1.);float fr=.02+.98*pow(1.-ct,5.);\n'
+' vec3 Rf=reflect(-V,N);vec3 sky=mix(uHor,uSky,pow(clamp(Rf.y,0.,1.),.45));float sd=max(dot(Rf,uL),0.);\n'
+' vec3 shallow=vec3(.17,.34,.25),deep=vec3(.02,.1,.16);vec3 body=mix(shallow,deep,smoothstep(0.,.85,depth))*(.25+.75*uDay);\n'
+' float cau=sin(p.x*9.+uT*1.3+sin(p.y*7.))*sin(p.y*8.-uT+sin(p.x*6.));body+=vec3(.5,.8,.7)*smoothstep(.35,1.,cau)*(1.-depth)*.22*uDay;\n'
+' vec3 col=mix(body,sky,clamp(fr+.04,0.,1.))+uLC*(pow(sd,900.)*4.+pow(sd,70.)*.3);\n'
+' float foam=smoothstep(.1,.0,edge)*(.5+.5*nz(p*7.+uT*.25));col=mix(col,vec3(.85,.9,.88)*(.3+.7*uDay),foam*.5);\n'
+' gl_FragColor=vec4(col,smoothstep(0.,.06,edge)*(.55+.42*depth));\n'
+'#include <tonemapping_fragment>\n#include <encodings_fragment>\n#include <fog_fragment>\n}';
const initPond=()=>{const o=sc.children.find(m=>m.isMesh&&m.geometry&&m.geometry.parameters&&m.geometry.parameters.width===14&&m.geometry.parameters.height===.05&&m.geometry.parameters.depth===10&&Math.abs(m.position.x-65)<.2);if(!o)return;
 const U=TH.UniformsUtils.merge([TH.UniformsLib.fog,{uT:{value:0},uDay:{value:1},uRain:{value:0},uL:{value:new TH.Vector3(0,1,0)},uLC:{value:new TH.Color(1,.95,.8)},uHor:{value:new TH.Color(.8,.85,.9)},uSky:{value:new TH.Color(.25,.5,.85)},uFish:{value:new TH.Vector3(0,0,-1)}}]);
 const mat=new TH.ShaderMaterial({uniforms:U,vertexShader:VS,fragmentShader:FS,transparent:true,depthWrite:false,fog:true});
 const w=new TH.Mesh(new TH.PlaneGeometry(15.4,11.4),mat);w.rotation.x=-PI/2;w.position.set(o.position.x,.075,o.position.z);w.renderOrder=3;w.visible=false;sc.add(w);
 const d=new TH.Group(),cx=o.position.x,cz=o.position.z,edge=a=>{const k=1-wob(Math.atan2(4.7*Math.sin(a),6.7*Math.cos(a)));return[6.7*k*Math.cos(a),4.7*k*Math.sin(a)]};
 const st=new TH.InstancedMesh(new TH.IcosahedronGeometry(.2,1),new TH.MeshStandardMaterial({color:0xffffff,roughness:.9,flatShading:true}),52),m4=new TH.Matrix4(),q=new TH.Quaternion(),e=new TH.Euler(),p=new TH.Vector3(),s=new TH.Vector3(),cc=new TH.Color();
 for(let i=0;i<52;i++){const a=i/52*6.283+rn()*.1,E=edge(a),k=1.03+rn()*.1;p.set(cx+E[0]*k,.05,cz-E[1]*k);e.set(rn(),rn()*6,rn());q.setFromEuler(e);const z=.5+rn()*1;s.set(z,z*.55,z*(.8+rn()*.4));m4.compose(p,q,s);st.setMatrixAt(i,m4);const v=.35+rn()*.3;st.setColorAt(i,cc.setRGB(v,v*.97,v*.92))}st.frustumCulled=false;d.add(st);
 const rg=new TH.ConeGeometry(.013,1,4);rg.translate(0,.5,0);const rd=new TH.InstancedMesh(rg,new TH.MeshStandardMaterial({color:0xffffff,roughness:.8,side:TH.DoubleSide}),130),ct=new TH.InstancedMesh(new TH.CylinderGeometry(.02,.02,.14,6),new TH.MeshStandardMaterial({color:0x5a3a1e,roughness:.9}),36);let ci=0;
 for(let i=0,cl=0;cl<26;cl++){const a=rn()*6.283,E=edge(a);for(let j=0;j<5&&i<130;j++,i++){const k=.97+rn()*.16,h=.9+rn()*.8,x=cx+E[0]*k+(rn()-.5)*.5,z=cz-E[1]*k+(rn()-.5)*.5;e.set((rn()-.5)*.3,rn()*6,(rn()-.5)*.3);q.setFromEuler(e);p.set(x,0,z);s.set(1,h,1);m4.compose(p,q,s);rd.setMatrixAt(i,m4);rd.setColorAt(i,cc.setHSL(.2+rn()*.08,.45,.22+rn()*.14));
  if(ci<36&&rn()<.35){p.set(x,h-.05,z);s.set(1,1,1);q.identity();m4.compose(p,q,s);ct.setMatrixAt(ci++,m4)}}}ct.count=ci;rd.frustumCulled=ct.frustumCulled=false;d.add(rd,ct);
 const lp=new TH.InstancedMesh(new TH.CircleGeometry(.3,20,.3,5.7),new TH.MeshStandardMaterial({color:0x3f8a3a,roughness:.55,side:TH.DoubleSide}),11);
 for(let i=0;i<11;i++){const a=rn()*6.283,rr=rn()*.62;p.set(cx+Math.cos(a)*6.7*rr,.085,cz-Math.sin(a)*4.7*rr);e.set(-PI/2,0,rn()*6);q.setFromEuler(e);const z=.6+rn()*.8;s.set(z,z,z);m4.compose(p,q,s);lp.setMatrixAt(i,m4)}lp.frustumCulled=false;d.add(lp);d.visible=false;sc.add(d);
 pond={o,mat,w,d,U,ck:0,bad:0}};
const updPond=(t,dt)=>{if(!pond||pond.bad)return;const on=GS.rtx&&zn=='out'&&Math.abs(P.x-pond.w.position.x)<130&&Math.abs(P.z-pond.w.position.z)<130;pond.w.visible=pond.d.visible=on;pond.o.visible=!on;if(!on)return;
 const U=pond.U,a=TOD*6.2832,s=Math.sin(a),day=Math.min(1,Math.max(0,s*1.6+.35)),ra=Math.min(1,Math.max(0,(sc.fog.density-.0063)/.011));
 SD.set(Math.cos(a)*.85,s,.5).normalize();const sun_=SD.y>0;U.uL.value.copy(SD).multiplyScalar(sun_?1:-1);
 LC.setHex(0xfff0d8).multiplyScalar(sun_?day*(1-ra*.8):.35*(1-day)*(1-ra));U.uLC.value.copy(LC);
 HC.copy(sc.fog.color);U.uHor.value.copy(HC);SC.copy(N1).lerp(D1,day);U.uSky.value.copy(SC);
 U.uT.value=t/1000%1000;U.uDay.value=day;U.uRain.value=ra;
 fish.n-=dt;if(fish.n<=0&&fish.t<0){fish.n=4+rn()*8;fish.t=0;const q=rn()*6.283,r=Math.sqrt(rn())*.55;fish.x=Math.cos(q)*6.7*r;fish.y=Math.sin(q)*4.7*r}if(fish.t>=0){fish.t+=dt;if(fish.t>3)fish.t=-1}U.uFish.value.set(fish.x,fish.y,fish.t);
 if(!pond.ck){const pr=R.properties.get(pond.mat);if(pr&&pr.currentProgram){pond.ck=1;const d=pr.currentProgram.diagnostics;if(d&&d.runnable===false){pond.bad=1;pond.w.visible=pond.d.visible=false;pond.o.visible=true;console.warn('RTX вода: шейдер не собрался, оставлена обычная')}}}};
/* ---- лужа в водяной комнате убежища: глянцевая мокрая поверхность ---- */
let pud=null;
const initPud=()=>{pud=[];sc.traverse(o=>{if(o.isMesh&&o.geometry&&o.geometry.parameters&&o.geometry.parameters.width===1.6&&o.geometry.parameters.height===.02&&o.geometry.parameters.depth===1.2&&o.material&&o.material.color&&o.material.color.getHex()===0x1a2a36)pud.push([o,o.material])});
 const wm=new TH.MeshPhysicalMaterial({color:0x07141c,roughness:.03,metalness:.2,clearcoat:1,clearcoatRoughness:.02,reflectivity:.9});pud.wm=wm};
/* ---- общий цикл ---- */
const _g=gfx;gfx=function(dt,t){_g(dt,t);try{
 const r=GS.rtx?1:0;
 if(!tried&&r){tried=1;try{initPond();initPud()}catch(e){console.warn('RTX пруд',e)}}
 if(r!==prev){prev=r;if(!r){REG.forEach(q=>{q.a.visible=true;if(q.r)q.r.visible=false});if(pond){pond.w.visible=pond.d.visible=false;pond.o.visible=true}}if(pud)pud.forEach(q=>{q[0].material=r?pud.wm:q[1]})}
 if(r){if(fr++%6===0){let nb=0;const ie=zn=='out'?1:.5;MS.forEach(m=>m.envMapIntensity=m.userData.e*ie);
  for(const q of REG){if(q.f)continue;const e=q.g.matrixWorld.elements,dx=e[12]-P.x,dy=e[13]-P.y,dz=e[14]-P.z,near=dx*dx+dy*dy+dz*dz<900;
   if(near&&!q.r&&nb<8){nb++;try{q.r=FX[q.n]();q.g.add(q.r)}catch(er){q.f=1;q.r=null;console.warn('RTX еда',q.n,er)}}
   if(q.r){q.r.visible=near;q.a.visible=!near}}}
  updPond(t,Math.min(dt||.016,.1))}
}catch(e){}};
})();

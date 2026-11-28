/* ===== ДОПОЛНЕНИЕ 6: реалистичный фонарик в убежище + ночной RTX как в GTA 5 ===== */
{const rn=_R,V=new T.Vector3(),Q=new T.Vector3(),SM=new T.Vector3(),RC=new T.Raycaster(),
SL=(c,i,d,an,pe)=>{const l=new T.SpotLight(c,i,d,an,pe,2);l.visible=false;sc.add(l,l.target);return l},
fs=SL(0xfff0d0,0,24,.9,1),hs=SL(0xffffff,0,40,.085,.9),bn=new T.PointLight(0xffe2b8,0,9,2),
LP=[0,1,2,3].map(()=>{const l=new T.PointLight(0xffb870,0,26,2);l.visible=false;sc.add(l);return l}),
HL=[SL(0xfff0dc,0,32,.5,.6),SL(0xfff0dc,0,32,.5,.6)],MC=new T.Color(0x7f9bff),HC=new T.Color(0x5a74c0),lamps=[],cars=[],GM=[],AM=[];
bn.visible=false;sc.add(bn);
sc.traverse(o=>{if(!o.isMesh)return;const m=o.material;if(m.isMeshBasicMaterial&&m.color.getHex()==0xfff0c0&&Math.abs(o.position.y-5.9)<.01)lamps.push(o.position);if(m.isMeshPhongMaterial){if(m.shininess>=70&&!GM.includes(m))GM.push(m);if(m.color.getHex()==0x383838&&m.bumpMap&&!AM.includes(m))AM.push(m)}});
sc.children.forEach(o=>{if(o.isGroup&&o.children.length>=7&&o.position.y==0&&Math.abs(Math.abs(o.position.z)-2.8)<.01)cars.push(o)});
/* отражения неба на глянце (кузова, стёкла, лужа) */
const envT=new T.CanvasTexture(dome.material.map.image);envT.mapping=T.EquirectangularReflectionMapping;GM.forEach(m=>{m.envMap=envT;m.combine=T.AddOperation;m.reflectivity=0;m.needsUpdate=true});
/* пыль в луче фонарика */
const dN=200,mg=new T.BufferGeometry(),dB=[];for(let i=0;i<dN;i++){const z=-(.5+rn()*12),r=Math.tan(.3)*-z*Math.sqrt(rn()),a=rn()*6.283;dB.push([Math.cos(a)*r+.1,Math.sin(a)*r-.1,z,rn()*6.28])}
mg.setAttribute('position',new T.BufferAttribute(new Float32Array(dN*3),3));
const dcv=document.createElement('canvas');dcv.width=dcv.height=32;{const x=dcv.getContext('2d'),g=x.createRadialGradient(16,16,0,16,16,16);g.addColorStop(0,'rgba(255,255,255,1)');g.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=g;x.fillRect(0,0,32,32)}
const DM=new T.Points(mg,new T.PointsMaterial({map:new T.CanvasTexture(dcv),color:0xfff1d0,size:.05,transparent:true,opacity:.7,blending:T.AdditiveBlending,depthWrite:false,fog:false}));DM.frustumCulled=false;DM.visible=false;cam.add(DM);
/* фонарик: обратный квадрат, яркое ядро, мягкая корона, рассеянный свет */
const _e=env;env=function(k){_e(k);fl.decay=2;fl.distance=36;fl.penumbra=.6;fl.angle=.26;fl.intensity*=1.35;fs.visible=hs.visible=bn.visible=fl.visible;fs.color.copy(fl.color);fs.intensity=fl.intensity*.13;hs.intensity=fl.intensity*.55;bn.intensity=0};
/* GTA-грейдинг: бирюзовые тени, оранжевые света, виньетка, зерно */
const bcv=R.domElement.nextElementSibling,mk=css=>{const d=document.createElement('div');d.style.cssText='position:fixed;inset:0;pointer-events:none;opacity:0;transition:opacity .8s;'+css;R.domElement.after(d);return d},
ov=mk('mix-blend-mode:soft-light;background:linear-gradient(180deg,rgba(20,110,150,.7),rgba(0,0,0,0) 48%,rgba(255,140,50,.65))'),
vg=mk('background:radial-gradient(ellipse at center,transparent 52%,rgba(0,0,0,.6) 100%)'),gn=mk('mix-blend-mode:overlay;background-size:160px');
{const c=document.createElement('canvas');c.width=c.height=160;const x=c.getContext('2d'),d=x.createImageData(160,160);for(let i=0;i<d.data.length;i+=4){d.data[i]=d.data[i+1]=d.data[i+2]=rn()*255;d.data[i+3]=255}x.putImageData(d,0,0);gn.style.backgroundImage='url('+c.toDataURL()+')'}
const _a=applyG;applyG=function(){_a();if(GS.rtx)R.domElement.style.filter='contrast(1.16) saturate(1.3) brightness(1.04)'};
let wasLit=0,fr=0,lOn=0,ex=0,cache=[];const _g=gfx;
gfx=function(dt,t){_g(dt,t);
const out=zn=='out',a=TOD*6.2832,s=Math.sin(a),day=Math.min(1,Math.max(0,s*1.6+.35)),nl=Math.min(1,Math.max(0,.5-s*2)),on=GS.rtx&&out,lit=fl.visible;
if(lit){if(!wasLit)SM.copy(flt.position);SM.lerp(flt.position,1-Math.exp(-dt*11));flt.position.copy(SM);flt.position.x+=Math.sin(t*.0021)*.05;flt.position.y+=Math.cos(t*.0017)*.04;
 fs.position.copy(fl.position);hs.position.copy(fl.position);fs.target.position.copy(flt.position);hs.target.position.copy(flt.position);
 if(fr%30==0){cache=[];sc.traverse(o=>{if(o.isMesh&&!o.isInstancedMesh&&o.visible&&!o.material.transparent&&Math.abs(o.position.y-P.y)<14&&Math.abs(o.position.x-P.x)<40&&Math.abs(o.position.z-P.z)<40)cache.push(o)})}
 if(fr%2==0){V.copy(flt.position).sub(fl.position).normalize();RC.set(fl.position,V);RC.far=28;const h=RC.intersectObjects(cache,false)[0];
  if(h&&h.face){Q.copy(h.face.normal).transformDirection(h.object.matrixWorld).multiplyScalar(.5).add(h.point);bn.position.lerp(Q,.4);bn.intensity=fl.intensity*.07*Math.max(.2,1-h.distance/28)}else bn.intensity*=.85}
 DM.visible=true;const q=mg.attributes.position.array;for(let i=0;i<dN;i++){const b=dB[i];q[i*3]=b[0]+Math.sin(t*.0006+b[3])*.12;q[i*3+1]=b[1]+Math.cos(t*.0007+b[3]*1.3)*.1;q[i*3+2]=b[2]+Math.sin(t*.0004+b[3]*.7)*.25}mg.attributes.position.needsUpdate=true}
else DM.visible=false;
wasLit=lit;
/* ночной RTX: настоящие фонари, фары, луна, мокрый асфальт */
const act=on&&nl>.04;if(act!=lOn){lOn=act;LP.forEach(l=>l.visible=act);HL.forEach(l=>l.visible=act)}
if(act){if(fr%8==0){lamps.sort((p,r)=>p.distanceToSquared(P)-r.distanceToSquared(P));cars.sort((p,r)=>p.position.distanceToSquared(P)-r.position.distanceToSquared(P))}
 LP.forEach((l,i)=>{const p=lamps[i];if(p){l.position.set(p.x,p.y-.6,p.z);l.intensity=1.9*nl}else l.intensity=0});
 HL.forEach((l,i)=>{const g=cars[i];if(g){const d=Math.cos(g.rotation.y)>0?1:-1;l.position.set(g.position.x+d*2.4,.8,g.position.z);l.target.position.set(g.position.x+d*14,-.2,g.position.z);l.intensity=2.8*nl}})}
if(on){hemi.color.setHex(0xcfe3ff).lerp(HC,nl*.85);if(nl>0){sun.color.lerp(MC,nl);sun.intensity=Math.max(sun.intensity,.55*nl);hemi.intensity=Math.max(hemi.intensity,.34*nl)}R.toneMappingExposure=1.5+.35*nl;ex=1}
else{hemi.color.setHex(0xcfe3ff);if(ex){ex=0;R.toneMappingExposure=GS.rtx ? 1.5 : 1.35}}
const rf=on ? (.1+.6*day) : 0,wet=on&&nl>.1;GM.forEach(m=>m.reflectivity=rf);AM.forEach(m=>{m.shininess=wet ? 150 : 6;m.specular.setHex(wet ? 0x909090 : 0x1a1a1a)});
const gt=GS.rtx;ov.style.opacity=(gt&&out) ? (.5+.2*nl) : 0;vg.style.opacity=gt ? (out ? (.55+.2*nl) : .85) : 0;gn.style.opacity=gt ? .1 : 0;
if(gt&&fr%3==0)gn.style.backgroundPosition=(rn()*160|0)+'px '+(rn()*160|0)+'px';
if(bcv&&bcv.tagName=='CANVAS')bcv.style.opacity=gt ? (.6+(out ? .3*nl : 0)) : 0;
fr++}}
/* ===== ДОПОЛНЕНИЕ 7: заметно лучшие текстуры + дневная имба (RTX) ===== */
{const rn=_R,AN=R.capabilities.getMaxAnisotropy();
/* небо: градиент, объёмные облака с тенью снизу, перистые полосы */
{const SK=dome.material.map.image,x=SK.getContext('2d'),W=SK.width,H=SK.height,g=x.createLinearGradient(0,0,0,H);
[[0,'#2a66bd'],[.2,'#4f8fd8'],[.38,'#9cc6ee'],[.48,'#f3e8d0'],[.52,'#cfc9b8'],[.6,'#7f8c76'],[1,'#566050']].forEach(([p,c])=>g.addColorStop(p,c));x.fillStyle=g;x.fillRect(0,0,W,H);
const puff=(ox,oy,rr,al)=>{for(const o of[-W,0,W]){let q=x.createRadialGradient(ox+o,oy+rr*.28,0,ox+o,oy+rr*.28,rr);q.addColorStop(0,'rgba(110,125,155,'+al*.5+')');q.addColorStop(1,'rgba(110,125,155,0)');x.fillStyle=q;x.fillRect(ox+o-rr,oy-rr*.7,rr*2,rr*2);
 q=x.createRadialGradient(ox+o,oy-rr*.12,0,ox+o,oy-rr*.12,rr*.9);q.addColorStop(0,'rgba(255,255,255,'+al+')');q.addColorStop(.6,'rgba(250,250,255,'+al*.55+')');q.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=q;x.fillRect(ox+o-rr,oy-rr,rr*2,rr*2)}};
for(let i=0;i<110;i++){const cx=rn()*W,cy=H*(.1+rn()*.33),r=W*(.02+rn()*.055);for(let k=0;k<10;k++)puff(cx+(rn()-.5)*r*2.2,cy+(rn()-.5)*r*.4,r*(.35+rn()*.55),.5+rn()*.35)}
x.globalAlpha=.16;for(let i=0;i<50;i++){x.fillStyle='#fff';x.save();x.translate(rn()*W,H*(.06+rn()*.3));x.rotate(rn()*.2-.1);x.scale(1,.05);x.beginPath();x.arc(0,0,W*(.04+rn()*.07),0,7);x.fill();x.restore()}x.globalAlpha=1;
dome.material.map.needsUpdate=true}
/* текстуры: стены Lambert -> Phong с рельефом, bump у всех, детализация */
const WM=new Map(),tm=new Map();
sc.traverse(o=>{if(!o.isMesh)return;const ar=[].concat(o.material);ar.forEach((m,i)=>{
 if(m.isMeshLambertMaterial&&m.map&&!m.vertexColors){let n=WM.get(m);if(!n){n=new T.MeshPhongMaterial({map:m.map,bumpMap:m.map,bumpScale:1.8,color:m.color,shininess:10,specular:0x1c1c1c});WM.set(m,n)}if(Array.isArray(o.material))o.material[i]=n;else o.material=n;m=n}
 if(m.isMeshPhongMaterial&&m.map){if(!m.bumpMap){m.bumpMap=m.map;m.bumpScale=1.2;m.needsUpdate=true}else m.bumpScale=Math.max(m.bumpScale,3);const im=m.map.image;if(im&&im.getContext&&!tm.has(m.map))tm.set(m.map,m)}})});
tm.forEach((m,t)=>{const c=t.image,x=c.getContext('2d'),h=m.color.getHex();let w=c.width;
 if(w==256&&(h==0x55664a||h==0x383838||h==0x9a9a9a)){const tmp=document.createElement('canvas');tmp.width=tmp.height=256;tmp.getContext('2d').drawImage(c,0,0);c.width=c.height=512;x.imageSmoothingQuality='high';x.drawImage(tmp,0,0,512,512);w=512}
 const hh=c.height;
 for(let i=0;i<w*hh/45;i++){x.fillStyle=rn()<.5?'rgba(0,0,0,'+(.04+rn()*.08)+')':'rgba(255,255,255,'+(.03+rn()*.07)+')';x.fillRect(rn()*w,rn()*hh,1+rn()*1.6,1+rn()*1.6)}
 if(h==0x55664a){for(let i=0;i<6000;i++){x.strokeStyle='hsla('+(78+rn()*40|0)+','+(40+rn()*30|0)+'%,'+(28+rn()*34|0)+'%,.8)';x.lineWidth=1+rn();const a=rn()*w,b=rn()*hh;x.beginPath();x.moveTo(a,b);x.lineTo(a+rn()*5-2.5,b-4-rn()*8);x.stroke()}}
 else if(h==0x383838){for(let i=0;i<5000;i++){const v=110+rn()*140|0;x.fillStyle='rgba('+v+','+v+','+v+','+(.25+rn()*.4)+')';x.beginPath();x.arc(rn()*w,rn()*hh,.6+rn()*1.8,0,7);x.fill()}x.strokeStyle='rgba(0,0,0,.5)';for(let i=0;i<6;i++){x.lineWidth=1+rn()*1.5;x.beginPath();let a=rn()*w,b=rn()*hh;x.moveTo(a,b);for(let k=0;k<14;k++){a+=rn()*22-6;b+=rn()*18-9;x.lineTo(a,b)}x.stroke()}}
 else if(h==0x9a9a9a){const s=w/4;x.lineWidth=2;for(let i=0;i<4;i++)for(let j=0;j<4;j++){x.strokeStyle='rgba(255,255,255,.4)';x.beginPath();x.moveTo(i*s+2,j*s+s-2);x.lineTo(i*s+2,j*s+2);x.lineTo(i*s+s-2,j*s+2);x.stroke();x.strokeStyle='rgba(0,0,0,.4)';x.beginPath();x.moveTo(i*s+s-2,j*s+2);x.lineTo(i*s+s-2,j*s+s-2);x.lineTo(i*s+2,j*s+s-2);x.stroke()}}
 else{for(let i=0;i<w/10;i++){const a=rn()*w,b=rn()*hh*.8,l=hh*(.1+rn()*.35),g=x.createLinearGradient(0,b,0,b+l);g.addColorStop(0,'rgba(40,30,20,'+(.05+rn()*.08)+')');g.addColorStop(1,'rgba(40,30,20,0)');x.fillStyle=g;x.fillRect(a,b,1+rn()*3,l)}}
 t.anisotropy=AN;t.needsUpdate=true});
/* день в RTX: лучи солнца, пылинки в воздухе, яркое солнце, чистый воздух, тёплые отражения земли */
const WG=new T.Color(0xa08a5c),PV=new T.Vector3(),SD=new T.Vector3(),
rays=document.createElement('div');rays.style.cssText='position:fixed;left:0;top:0;width:120vmax;height:120vmax;margin:-60vmax 0 0 -60vmax;pointer-events:none;opacity:0;mix-blend-mode:screen;background:repeating-conic-gradient(from 0deg,rgba(255,236,190,0) 0deg,rgba(255,236,190,.5) 2.5deg,rgba(255,236,190,0) 6deg);-webkit-mask-image:radial-gradient(circle,#000 0,transparent 55%);mask-image:radial-gradient(circle,#000 0,transparent 55%)';R.domElement.after(rays);
const PN=260,pp=new Float32Array(PN*3),pg=new T.BufferGeometry(),pc=document.createElement('canvas');for(let i=0;i<PN*3;i++)pp[i]=(rn()-.5)*32;
pg.setAttribute('position',new T.BufferAttribute(pp,3));pc.width=pc.height=32;{const x=pc.getContext('2d'),g=x.createRadialGradient(16,16,0,16,16,16);g.addColorStop(0,'rgba(255,255,255,1)');g.addColorStop(1,'rgba(255,255,255,0)');x.fillStyle=g;x.fillRect(0,0,32,32)}
const PM=new T.Points(pg,new T.PointsMaterial({map:new T.CanvasTexture(pc),color:0xfff4d0,size:.09,transparent:true,opacity:0,blending:T.AdditiveBlending,depthWrite:false,fog:false}));PM.frustumCulled=false;PM.visible=false;sc.add(PM);
const _a7=applyG;applyG=function(){if(GS.rtx&&!GS.sh){GS.sh=1;sc.traverse(o=>{if(o.material)[].concat(o.material).forEach(m=>m.needsUpdate=true)})}_a7()};
const _g7=gfx;gfx=function(dt,t){_g7(dt,t);
const out=zn=='out',a=TOD*6.2832,s=Math.sin(a),day=Math.min(1,Math.max(0,s*1.6+.35)),on=GS.rtx&&out,dn=sc.fog.density,ra=Math.max(0,(dn-.0063)/.011),d=on&&day>.15&&ra<.05;
if(on&&day>0){sun.intensity*=1+.35*day;hemi.groundColor.setHex(0x6a6a58).lerp(WG,day*.8)}else hemi.groundColor.setHex(0x6a6a58);
if(d&&dn>.0053&&dn<.0075)sc.fog.density=.0052;
PM.visible=d;if(d){PM.material.opacity=.55*day;const c=[P.x,P.y,P.z];for(let i=0;i<PN;i++)for(let j=0;j<3;j++){const q=i*3+j;pp[q]+=((j==0?.4:j==1?.05*Math.sin(t*.001+i):.15)+Math.sin(t*.0007+i*1.7+j)*.2)*dt;pp[q]=c[j]+(((pp[q]-c[j]+16)%32)+32)%32-16}pg.attributes.position.needsUpdate=true}
let f=0;if(on){SD.set(Math.cos(a)*.85,s,.5).normalize();PV.copy(P).addScaledVector(SD,225).project(cam);if(PV.z<1&&SD.y>0)f=Math.min(1,Math.max(0,1.3-Math.hypot(PV.x,PV.y)*.7))*Math.min(1,SD.y*3)*Math.max(0,1-ra*5)}
rays.style.opacity=f*.55;if(f)rays.style.transform='translate('+((PV.x*.5+.5)*innerWidth)+'px,'+((-PV.y*.5+.5)*innerHeight)+'px) rotate('+t*.002+'deg)'}}

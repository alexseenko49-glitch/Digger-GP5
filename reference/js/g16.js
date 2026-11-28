/* ===== ДОПОЛНЕНИЕ: машина, на которой можно ездить (звука нет) ===== */
try{{
const PI=Math.PI,ENV=new T.CanvasTexture(dome.material.map.image);ENV.mapping=T.EquirectangularReflectionMapping;
const RF=[],ev=(m,k)=>{m.envMap=ENV;m.combine=T.AddOperation;m.reflectivity=0;RF.push([m,k]);return m},PM=o=>new T.MeshPhongMaterial(o),
paint=ev(PM({color:0xb3171c,shininess:220,specular:0xffffff}),1),
glass=ev(PM({color:0x0c1620,transparent:true,opacity:.72,shininess:250,specular:0xffffff}),1.1),
chrome=ev(PM({color:0xe4e4e4,shininess:300,specular:0xffffff}),1.5),
tire=PM({color:0x121212,shininess:25}),dark=PM({color:0x1a1a1c,shininess:40}),seatM=PM({color:0x33333a,shininess:10}),
hl=new T.MeshBasicMaterial({color:0xfff6e0}),tl=new T.MeshBasicMaterial({color:0x7a1010}),
HB=new T.MeshBasicMaterial({color:0xfff2cc,transparent:true,opacity:0,blending:T.AdditiveBlending,depthWrite:false,side:T.DoubleSide,fog:false});
const G=new T.Group(),X=G.position,m=(ge,mt,x,y,z,cs,p)=>{const o=new T.Mesh(ge,mt);o.position.set(x,y,z);if(cs)o.castShadow=o.receiveShadow=true;(p||G).add(o);return o},
b2=(a,b,c)=>new T.BoxGeometry(a,b,c),cyl=(r,w,n)=>new T.CylinderGeometry(r,r,w,n).rotateX(PI/2),
ex=(sh,d,b)=>{const g=new T.ExtrudeGeometry(sh,{depth:d,bevelEnabled:true,bevelThickness:b,bevelSize:b,bevelSegments:3,curveSegments:8});g.translate(0,0,-d/2);return g},
S1=new T.Shape(),S2=new T.Shape();
S1.moveTo(-2.05,.34);S1.lineTo(2.05,.34);S1.lineTo(2.1,.58);S1.quadraticCurveTo(2.1,.78,1.8,.84);S1.lineTo(1.05,.93);S1.lineTo(-1.55,.95);S1.quadraticCurveTo(-2.1,.93,-2.1,.7);
S2.moveTo(-1.25,.92);S2.lineTo(-.85,1.5);S2.quadraticCurveTo(-.8,1.58,-.6,1.58);S2.lineTo(.35,1.58);S2.quadraticCurveTo(.5,1.58,.58,1.5);S2.lineTo(1.05,.92);
m(ex(S1,1.68,.06),paint,0,0,0,1);m(ex(S2,1.42,.03),glass,0,0,0);m(b2(1.15,.06,1.5),paint,-.12,1.6,0,1);m(b2(3.9,.1,1.6),dark,0,.32,0);
for(const x of[2.12,-2.12])m(b2(.14,.07,1.7),chrome,x,.4,0);
for(const s of[-1,1]){m(b2(.08,.14,.4),hl,2.12,.68,s*.62);m(b2(.08,.12,.45),tl,-2.14,.62,s*.6);m(b2(.14,.1,.2),paint,.62,1.02,s*.98,1);
 m(b2(.5,.2,.5),seatM,0,.75,s*.4);m(b2(.22,.6,.5),seatM,-.35,1.02,s*.4)}
m(b2(.04,.16,.9),dark,2.13,.6,0);m(b2(.3,.28,1.3),dark,.65,1.0,0);m(new T.TorusGeometry(.13,.018,8,18),dark,.5,1.12,-.4).rotation.y=PI/2;
const TG=cyl(.38,.24,28),RG=cyl(.27,.25,24),HG=cyl(.07,.28,12),SK=b2(.5,.05,.04),WS=[];
[[1.4,1],[1.4,-1],[-1.4,1],[-1.4,-1]].forEach(([x,s],i)=>{const o=new T.Group(),r=new T.Group();o.position.set(x,.38,s*.88);o.add(r);G.add(o);
 m(TG,tire,0,0,0,1,r);m(RG,chrome,0,0,s*.01,0,r);for(let k=0;k<5;k++)m(SK,dark,0,0,s*.135,0,r).rotation.z=k*PI/5;m(HG,chrome,0,0,s*.01,0,r);WS.push([o,r,i<2])});
const cg=new T.ConeGeometry(3.4,16,20,1,true);cg.translate(0,-8,0);cg.rotateZ(PI/2);
for(const s of[-1,1]){const o=new T.Mesh(cg,HB);o.position.set(2.2,.7,s*.62);o.rotation.z=-.04;o.renderOrder=2;G.add(o)}
let DRV=0,v=0,ry=0,sa=0,cyw=0,oy=0,op=0,ly=0,lp=0;
X.set(-22,0,-11.5);G.rotation.y=ry;sc.add(G);
const CR=[0,0,0,0],upd=()=>{const c=Math.abs(Math.cos(ry)),s=Math.abs(Math.sin(ry)),hx=c*2.2+s*1.05,hz=s*2.2+c*1.05;CR[0]=X.x-hx;CR[1]=X.x+hx;CR[2]=X.z-hz;CR[3]=X.z+hz};upd();rects.push(CR);
const SP=document.createElement('div');SP.style.cssText='position:fixed;left:50%;bottom:calc(14px + env(safe-area-inset-bottom,0px));transform:translateX(-50%);padding:4px 14px;border-radius:10px;background:#000a;color:#fff;font:600 22px Oswald,system-ui,sans-serif;display:none;z-index:6;pointer-events:none';document.body.append(SP);
const hit=new T.Mesh(b2(4.6,1.9,2.2),new T.MeshBasicMaterial({side:T.DoubleSide}));hit.visible=false;hit.position.y=.95;G.add(hit);
const kk=(...a)=>a.some(k=>K[k]),CP=[[2.1,0],[2.1,.85],[2.1,-.85],[-2.1,.85],[-2.1,-.85],[-2.1,0],[0,.9],[0,-.9]],
fr=(x,z,a)=>{const c=Math.cos(a),s=Math.sin(a);return CP.every(([l,t])=>!blk(x+l*c+t*s,z-l*s+t*c))};
function enter(){if(busy||paused||dead||zn!='out'||DRV)return;DRV=1;busy=1;crouch=0;$('cb').textContent='Присесть';const i=rects.indexOf(CR);if(i>=0)rects.splice(i,1);
 v=0;sa=0;cyw=ry-PI/2;oy=op=0;yaw=ly=cyw;pitch=lp=-.2;SEAT={x:X.x,z:X.z};hand.visible=false;SP.style.display='block';
 msg('За рулём. W/S или джойстик — газ и тормоз, A/D — руль, Пробел — ручник. «Действие» — выйти',6500)}
ac(hit,'Машина (сесть)',enter);
const _su=standUp;standUp=function(){if(!DRV)return _su();if(Math.abs(v)>4)return msg('Сначала остановись');
 const c=Math.cos(ry),s=Math.sin(ry),L=[[-s,-c],[s,c],[-c,s]];let ex2=X.x+L[0][0]*2.7,ez=X.z+L[0][1]*2.7;
 for(const q of L){const x=X.x+q[0]*2.7,z=X.z+q[1]*2.7;if(!blk(x,z)){ex2=x;ez=z;break}}
 DRV=0;SEAT={x:ex2,z:ez};v=0;upd();rects.push(CR);hand.visible=true;SP.style.display='none';HB.opacity=0;tl.color.setHex(0x7a1010);cam.fov=70;cam.updateProjectionMatrix();_su()};
function drive(dt){busy=1;
 const th=Math.max(-1,Math.min(1,mv.y+(kk('w','ц','arrowup')?1:0)-(kk('s','ы','arrowdown')?1:0))),
 st=Math.max(-1,Math.min(1,-mv.x+(kk('a','ф','arrowleft')?1:0)-(kk('d','в','arrowright')?1:0))),hb=K[' ']?1:0;
 let acc=0;if(th>.05)acc=v<-.3?16:8.5*th*(1-Math.max(0,v)/36);else if(th<-.05)acc=v>.3?-16:-4*(-th)*(1-Math.max(0,-v)/9);
 if(hb)acc-=Math.sign(v)*20;v+=acc*dt;v-=v*.18*dt+(th?0:Math.sign(v)*Math.min(Math.abs(v),2.2*dt));if(hb&&Math.abs(v)<.5)v=0;v=Math.max(-9,Math.min(34,v));
 sa+=(st*.6/(1+Math.abs(v)*.09)-sa)*Math.min(1,dt*8);
 const nry=ry+v/2.8*Math.tan(sa)*dt,nx=X.x+Math.cos(ry)*v*dt,nz=X.z-Math.sin(ry)*v*dt,x0=X.x,z0=X.z;
 if(fr(nx,nz,nry)){X.x=nx;X.z=nz;ry=nry}else if(fr(nx,z0,ry)){X.x=nx;v*=.6}else if(fr(x0,nz,ry)){X.z=nz;v*=.6}else v*=-.25;
 G.rotation.y=ry;for(const[o,r,f]of WS){r.rotation.z-=v*dt/.38;if(f)o.rotation.y=sa}
 tl.color.setHex((acc<-4&&v>.3)||hb?0xff2418:v<-.3?0xffe0c0:0x7a1010);
 const sn=Math.sin(TOD*6.2832),nl=Math.min(1,Math.max(0,.55-sn*1.8));HB.opacity=.015+.085*nl;
 const dy=yaw-ly,dp=pitch-lp;oy+=dy;op+=dp;if(Math.abs(dy)<1e-3&&Math.abs(dp)<1e-3){const k=Math.exp(-dt*1.6);oy*=k;op*=k}op=Math.max(-.6,Math.min(1.1,op));
 let da=ry-PI/2-cyw;da=Math.atan2(Math.sin(da),Math.cos(da));cyw+=da*Math.min(1,dt*5);
 yaw=cyw+oy;pitch=-.2+op;ly=yaw;lp=pitch;const d=6.5+Math.min(2,Math.abs(v)*.05),cp=Math.cos(pitch);
 P.set(X.x+Math.sin(yaw)*d*cp,Math.max(.7,1.3-Math.sin(pitch)*d),X.z+Math.cos(yaw)*d*cp);cam.rotation.set(pitch,yaw,0);
 const fv=70+Math.min(14,Math.abs(v)*.42);if(Math.abs(cam.fov-fv)>.05){cam.fov=fv;cam.updateProjectionMatrix()}
 SP.textContent=Math.round(Math.abs(v)*3.6)+' км/ч';$('t').textContent='';document.body.classList.remove('tg')}
const _gf=gfx;gfx=function(dt,t){if(DRV)drive(dt);
 const sn=Math.sin(TOD*6.2832),day=Math.min(1,Math.max(0,sn*1.6+.35)),rf=GS.rtx?(zn=='out'?.12+.7*day:.1):.06;RF.forEach(([q,k])=>q.reflectivity=rf*k);_gf(dt,t)};
}}catch(e){console.warn('car',e)}

/* ===== WIAPON: магазин оружия на улице + стрельба по военным в бомбоубежище ===== */
(()=>{
const W={'Пистолет ПМ':{p:250,d:26,c:.38},'Дробовик МР-153':{p:700,d:75,c:1},'Автомат АКС-74У':{p:1400,d:20,c:.11}},AP=40,AN=20,CX=-230,SX=92;
window.AMMO=window.AMMO|0;
Object.keys(W).forEach(n=>FE[n]='🔫');
const gun=n=>{const g=new T.Group(),s=n[0]=='П'?0:n[0]=='Д'?1:2,L=[.2,.55,.4][s],a=(ge,c,x,y,z)=>{const o=new T.Mesh(ge,MB({color:c}));o.position.set(x,y,z);g.add(o);return o},B=(w,h,d)=>new T.BoxGeometry(w,h,d);
 a(B(.04,.06,L),0x26262a,0,0,-L/2);a(new T.CylinderGeometry(.012,.012,[.12,.5,.28][s],8).rotateX(Math.PI/2),0x111111,0,.01,-L-[.04,.22,.12][s]);
 a(B(.035,.11,.05),s==1?0x5a3a1e:0x1a1a1a,0,-.08,-.02).rotation.x=.25;
 if(s)a(B(.04,.08,.25),0x5a3a1e,0,-.01,.12);if(s==2)a(B(.03,.13,.05),0x1a1a1a,0,-.1,-.2).rotation.x=-.3;
 g.userData.f=a(new T.SphereGeometry(.05,8,6),0xffe070,0,.01,-L-[.1,.5,.3][s]);g.userData.f.visible=false;return g};
let WG=0,nx=0,fh=0;
const css=document.createElement('style');css.textContent='#fb{bottom:calc(env(safe-area-inset-bottom,0px) + 214px);width:70px;height:70px;font-size:28px;touch-action:none;display:none;border-color:#e44}';document.head.append(css);
const fb=document.createElement('button');fb.className='b';fb.id='fb';fb.textContent='🔫';document.body.append(fb);
const hm=document.createElement('div');hm.style.cssText='position:fixed;left:50%;top:50%;transform:translate(-50%,-50%);color:#f33;font:700 26px system-ui;pointer-events:none;opacity:0;transition:opacity .15s;z-index:50;text-shadow:0 0 4px #000';hm.textContent='✕';document.body.append(hm);
const armed=()=>!!(W[hn]&&has(hn)&&(window.AMMO|0)>0),ui=()=>{fb.style.display=W[hn]&&has(hn)&&!SEAT?'grid':'none'};
const _sh=setHand;setHand=function(n){_sh(n);if(W[n]){WG=gun(n);hand.add(WG);hand.rotation.y=.06}else WG=0;ui()};
const _hud=hud;hud=function(){_hud();const e=$('h');if(e&&W[hn]&&has(hn))e.insertAdjacentHTML('beforeend','<span class="ch">🔫 <b>'+(window.AMMO|0)+'</b></span>');ui()};
const shoot=()=>{const w=W[hn];if(!w||!has(hn)||busy||paused||dead||an||SEAT)return;const t=performance.now();if(t<nx)return;
 if(!SLD.on()){nx=t+900;return msg('Стрелять можно только по военным в бомбоубежище')}
 if(!(window.AMMO|0)){nx=t+700;return msg('Нет патронов — купи в Wiapon')}
 nx=t+w.c*1e3;window.AMMO--;SLD.bang();
 if(WG){WG.userData.f.visible=true;hand.rotation.x=.18;setTimeout(()=>{if(WG)WG.userData.f.visible=false;hand.rotation.x=0},60)}
 const r=SLD.hit(w.d);if(r){hm.style.opacity=1;hm.style.color=r>1?'#fd0':'#f33';setTimeout(()=>hm.style.opacity=0,120)}
 hud()};
window.WPN={armed,shoot};
const _use=use;use=function(){if(W[hn]&&has(hn)&&!SEAT&&!busy&&!paused&&!look()&&SLD.on())return shoot();return _use()};
fb.addEventListener('pointerdown',e=>{e.preventDefault();e.stopPropagation();fh=1;shoot()});
['pointerup','pointerleave','pointercancel'].forEach(k=>fb.addEventListener(k,()=>fh=0));
addEventListener('keydown',e=>{if(e.key=='f'||e.key=='F'){fh=1;shoot()}});addEventListener('keyup',e=>{if(e.key=='f'||e.key=='F')fh=0});
setInterval(()=>{if(fh)shoot()},40);
const _pn=penalty;penalty=function(){_pn();ui()};
/* вход с улицы: справа от больницы */
wl(bx(14,6,8,0x4a4a3a,SX,3,16),rects);bx(14.3,.5,8.3,0x999999,SX,6.2,16);
bx(9.4,1.5,.15,0x111111,SX,5,11.9);bx(8.8,1.2,.1,0,SX,5,11.8,MB({map:tex('WIAPON','#111','#ff4030',512,128)}));
[-4.2,4.2].forEach(s=>bx(3.4,2,.06,0x1a2430,SX+s,2,11.9));
ac(bx(2.4,3,.2,0x2a1a10,SX,1.5,11.9),'Войти в «Wiapon»',()=>tp('wpn',CX,3.5,0));
/* интерьер */
const q=room('wpn',CX,0,300,14,10,3.5,0x6a6a60,0x3a3a3a,'in');
door(CX,300,'Выйти на улицу',0,SX,10);
bx(11,2.2,.3,0x3a3a34,CX,301.4,-4.6);
Object.keys(W).forEach((n,i)=>{const g=gun(n);g.scale.setScalar(2.2);g.rotation.y=Math.PI/2;g.position.set(CX-3.4+i*3.4,301.6,-4.3);sc.add(g)});
const menu=()=>panel('Wiapon: оружие и патроны',()=>[...Object.keys(W).map(n=>({n,e:'🔫',s:W[n].p+' грн'+(has(n)?' · куплено':'')})),{n:'Патроны ×'+AN,e:'🔸',s:AP+' грн · сейчас: '+(window.AMMO|0),a:1}],x=>{
 if(x.a){if(money<AP)return msg('Не хватает денег: '+AP+' грн');money-=AP;window.AMMO+=AN;return msg('Куплено патронов: '+AN)}
 const n=x.n;if(has(n))return msg('Уже куплено: '+n);if(full())return;if(money<W[n].p)return msg('Не хватает денег: '+W[n].p+' грн');
 money-=W[n].p;give(n,1);msg('Куплено: '+n+'. Патроны — тут же. Стрельба: кнопка 🔫 или клавиша F')});
const cn=bx(2.4,1,.8,0x6a4a2a,CX+5,300.5,-1.4);wl(cn,q.R);ac(cn,'Прилавок Wiapon (тапни)',menu);
man(CX+5,300,-2.4,0x4a4a2a,menu);
})();

/* ===== город: площадки, остановки, гаражи, машины, люди ===== */
const bb=(w,h,d,c,x,y,z,k)=>{const o=bx(w,h,d,c,x,y+h/2,z);if(k)rects.push([x-w/2,x+w/2,z-d/2,z+d/2]);return o},AM=[],area=(x0,x1,z0,z1)=>AM.push([x0-1,x1+1,z0-1,z1+1]),
 bench=(x,z,s)=>{BN.push({x,z,s,w:2,o:[bb(2,.08,.5,0x6b4a2a,x,.45,z),bb(2,.45,.08,0x6b4a2a,x,.55,z-.25*s),bb(.08,.45,.08,0x333333,x-.9,0,z),bb(.08,.45,.08,0x333333,x+.9,0,z)]});rects.push([x-1,x+1,z-.3,z+.3])},
 car=(x,z,c,r)=>{const g=new T.Group();pp(g,BX(4.3,.75,1.8),c,0,.65,0,70);pp(g,BX(2.3,.62,1.6),0x1a2530,-.2,1.3,0,90);pp(g,BX(2.1,.06,1.5),c,-.2,1.64,0,70);for(const[a,b]of[[-1.4,-.85],[1.4,-.85],[-1.4,.85],[1.4,.85]])pp(g,new T.CylinderGeometry(.36,.36,.25,12),0x111111,a,.36,b,10).rotation.x=Math.PI/2;g.position.set(x,0,z);g.rotation.y=r;sc.add(g);rects.push([x-2.2,x+2.2,z-1.2,z+1.2])},
 stop=(x,z,s)=>{STP.push({x,z,s,o:[bb(.1,2.4,.1,0x445566,x-1.4,0,z,1),bb(.1,2.4,.1,0x445566,x+1.4,0,z,1),bb(3.2,.1,1.4,0x3a6a9a,x,2.4,z),bb(3,1.6,.05,0x9ec3d8,x,.7,z-.6*s)]});bench(x,z-.3*s,s)};
{let x=-80,z=-50;area(x-10,x+10,z-8,z+8);bb(20,.05,16,0x8a5a3a,x,0,z);
 for(const s of[-1.2,1.2]){bb(.08,2.2,.08,0x3a5a8a,x-6+s,0,z-.5);bb(.08,2.2,.08,0x3a5a8a,x-6+s,0,z+.5)}bb(2.6,.08,.08,0x3a5a8a,x-6,2.2,z);for(const s of[-.5,.5]){bb(.02,1.6,.02,0x888888,x-6+s,.6,z);bb(.4,.05,.25,0xccaa33,x-6+s,.55,z)}
 bb(.9,.08,.9,0xd03030,x+5,1.4,z-1.4,1);bb(.7,.06,2.6,0xd8d8d8,x+5,.7,z+.1).rotation.x=.55;bb(.08,1.4,.08,0x555555,x+4.6,0,z-1.7);bb(.08,1.4,.08,0x555555,x+5.4,0,z-1.7);
 bb(2.6,.25,2.6,0x8a6a3a,x,0,z+4,1);bb(2.3,.27,2.3,0xd8c080,x,0,z+4);bench(x-7,z-6.5,1);bench(x+7,z-6.5,1);bench(x,z+7.2,-1);
 x=30;z=-52;area(x-21,x+21,z-9,z+9);bb(40,.04,16,0x3f8a3a,x,0,z);bb(.2,.05,16,0xeeeeee,x,.04,z);bb(.2,.05,16,0xeeeeee,x-19.9,.04,z);bb(.2,.05,16,0xeeeeee,x+19.9,.04,z);bb(40,.05,.2,0xeeeeee,x,.04,z-7.9);bb(40,.05,.2,0xeeeeee,x,.04,z+7.9);
 for(const s of[-1,1]){const gx=x+s*19.5;bb(.1,2.4,.1,0xeeeeee,gx,0,z-1.8,1);bb(.1,2.4,.1,0xeeeeee,gx,0,z+1.8,1);bb(.1,.1,3.7,0xeeeeee,gx,2.4,z)}bench(x-6,z+9.8,-1);bench(x+6,z+9.8,-1);
 x=-40;z=45;area(x-12,x+12,z-11,z+11);bb(24,.04,22,0x5a6a7a,x,0,z);bb(.2,.05,22,0xeeeeee,x,.04,z);
 for(const s of[-1,1]){const gx=x+s*11;bb(.12,3.2,.12,0x555555,gx,0,z,1);bb(.08,1,1.6,0xeeeeee,gx-s*.2,2.7,z);const r=new T.Mesh(new T.TorusGeometry(.25,.025,6,14),M(0xff6a2a));r.rotation.x=Math.PI/2;r.position.set(gx-s*.55,3,z);sc.add(r)}
 bb(.1,2.3,.1,0x3a5a8a,x-3,0,z+8,1);bb(.1,2.3,.1,0x3a5a8a,x+3,0,z+8,1);bb(6,.08,.08,0x3a5a8a,x,2.3,z+8);bench(x-6,z+12.5,-1);bench(x+6,z+12.5,-1);
 x=65;z=45;area(40,90,32,58);bx(14,.05,10,0,x,.04,z,new T.MeshPhongMaterial({color:0x3a6a9a,shininess:120,specular:0xffffff}));rects.push([58,72,40,50]);
 for(let i=0;i<16;i++){const tx=42+Math.random()*46,tz=34+Math.random()*22;if(tx>55&&tx<75&&tz>37&&tz<53)continue;tree(tx,tz,.9+Math.random()*.5)}bench(58,54,-1);bench(72,54,-1);bench(65,36,1);
 area(57,93,-56,-48);for(let i=0;i<6;i++){const gx=60+i*6;bb(5.5,3,4,[0x8a8a7a,0x7a6a5a,0x6a7a7a][i%3],gx,0,-52,1);bb(4.2,2.4,.1,[0x6a3a2a,0x3a5a6a,0x5a5a3a][i%3],gx,0,-49.95)}
 stop(-76,-7.2,1);stop(76,7.2,-1);
 const CC=[0x7a2a2a,0x2a4a7a,0xcfcfcf,0x25282c,0x9a8a2a,0x3a6a4a];for(const cx of[-110,-95,-80,-62,-40,-8,15,38,60,85,105])if(Math.random()<.7)car(cx,-17,CC[Math.random()*6|0],Math.random()<.5?0:Math.PI);
 for(let i=0;i<8;i++)if(Math.random()<.8)car(-62+i*17,31,CC[Math.random()*6|0],Math.random()<.5?0:Math.PI);
 for(const[dx,dz]of[[-107.5,-30],[-57.5,-30],[-7.5,-30],[42.5,-30],[92.5,-30],[-85,-68],[-35,-68],[15,-68],[65,-68],[-75,68],[-25,68],[25,68],[75,68]]){bb(1.8,1.2,1.1,0x2f5a3a,dx,0,dz,1);bb(1.8,.12,1.2,0x244a2e,dx,1.2,dz)}
 for(let i=0;i<8;i++){const wz=i%2?6.5:-6.5,wx=-150+Math.random()*100,G=person({x:wx,y:.1,z:wz,c:[0x8a3a3a,0x3a5a8a,0x5a7a3a,0x7a6a2a][i%4],ry:Math.PI/2,f:i%3==0}),dr=Math.random()<.5?1:-1;G.rotation.y=dr*Math.PI/2;WK.push({G,x:wx,a:-155,b:155,d:dr,s:.9+Math.random()*.8})}}
const okp=(x,z)=>!rects.some(r=>x>r[0]-.3&&x<r[1]+.3&&z>r[2]-.3&&z<r[3]+.3)&&!AM.some(r=>x>r[0]&&x<r[1]&&z>r[2]&&z<r[3]);
function scat(geo,mat,n,minZ,fy,pal){const m=new T.InstancedMesh(geo,mat,n),o=new T.Object3D(),c=new T.Color();let i=0,t=0;while(i<n&&t++<n*6){const x=(Math.random()-.5)*360,z=(Math.random()-.5)*360;if(Math.abs(z)<minZ||!okp(x,z))continue;o.position.set(x,fy,z);o.rotation.y=Math.random()*6;o.scale.setScalar(.7+Math.random()*.8);o.updateMatrix();m.setMatrixAt(i,o.matrix);m.setColorAt(i,c.setHex(pal[Math.random()*pal.length|0]));i++}m.count=i;m.frustumCulled=false;sc.add(m)}
{const NG=[...AM,[-200,200,-22,12],[-70,70,12,37],[-135,120,-40,-22],[-125,105,-78,-62],[-115,115,62,78]],hit=(a,b)=>a[0]<b[1]&&a[1]>b[0]&&a[2]<b[3]&&a[3]>b[2],FPs=[];
 for(let i=0;i<5;i++){let k=1,ok=0;while(!ok){const q=v=>Math.round(v*k),D={A:q(46+Math.random()*16),Bw:q(46+Math.random()*16),rdN:q(17+Math.random()*5),rdS:q(17+Math.random()*5)};
  for(let t=0;t<800&&!ok;t++){const sx=(Math.random()-.5)*340,sz=(Math.random()-.5)*340,Rb=[sx-4,sx+4,sz-1,sz+8],F=[sx-D.A-4,sx+D.Bw+4,sz-D.rdN-4,sz+6+D.rdS+4];
   if(Math.abs(sx)>175||Math.abs(sz)>172||NG.some(r=>hit(r,Rb))||FPs.some(f=>hit(f,F)))continue;
   ok=1;FPs.push(F);shelter(i,sx,sz,D);const S=SH[SH.length-1];S.objs=sc.children.slice(S.i0);S.objs.forEach(o=>o.visible=false)}
  k*=.88}}}
function go(d,S){cur=S;busy=1;an={t:0,a:d>0?1.2:UY+1.7,b:d>0?UY+1.7:1.5,d};$('o').textContent=d>0?'Спускаемся по длинной лестнице…':'Поднимаемся по лестнице…';$('o').style.opacity=1;$('o').style.background='radial-gradient(ellipse at 50% 50%,#0000 35%,#000b 100%)';S.tube.visible=true;P.set(S.x,an.a,S.z+4.2)}
function arrive(d){$('o').style.opacity=0;$('o').style.background='';const S=cur;S.tube.visible=false;
 if(d>0){S.objs.forEach(o=>o.visible=true);zn=S.n;bnyOn(S);weld=null;wtm=Math.random()<.05?20+Math.random()*40:-1;env('dark');P.set(S.x,UY+1.7,S.z+1.5);yaw=0;busy=0;if(Math.random()<.05)spawnNpc(S);window.SLD&&SLD.enter(S);msg(hn=='Фонарик'?'Темно. Свети фонариком на то, что ищешь':'Темно. Без фонарика почти ничего не видно')}
 else{S.objs.forEach(o=>o.visible=false);bnyOff(S);zn='out';wtm=-1;weld=null;$('w').textContent='';killNpc();window.SLD&&SLD.leave();env('out');P.set(S.x,1.7,S.z+6.5);yaw=0;if(Math.random()<.03)over('Бабушка с лавки заметила тебя и вызвала Чопов.');else{busy=0;msg('Бабушки на лавках тебя не заметили. В этот раз.')}}}
/* ===== управление ===== */
const mv={x:0,y:0},tch={},K={},rc=new T.Raycaster(),jb=$('jb'),jk=$('jk');rc.far=4.5;
function look(){rc.setFromCamera({x:0,y:0},cam);const r=rc.intersectObjects(acts)[0];return r&&r.object}
function use(){if(SEAT){standUp();return}if(busy||paused)return;const o=look();if(o)o.userData.fn.call(o);else if(hn=='Молоток')hamm()}
function cr(){if(busy||paused||(window.CHT&&CHT.fly))return;crouch=!crouch;$('cb').textContent=crouch?'Встать':'Присесть'}
function invp(){if(busy||paused)return;panel('Рюкзак (тапни: в руку / съесть)',()=>inv.map(nm).map(x=>PR[x.n]?{...x,s:(x.s?x.s+' · ':'')+PR[x.n]+' грн'}:x),x=>{const n=x.n;if(FUR[n])return msg('Мебель ставят молотком в своей квартире');
  if(n=='Компас ГО')return msg('Компас работает сам: стрелка справа сверху ведёт к ближайшему люку');
  if(n=='Налобник'){fon=!fon;env(Z[zn].k);return msg('Налобник '+(fon?'включён':'выключен'))}
  if(n=='Химсвет'){const q=Z[zn];if(q.k!='dark')return msg('Химсвет нужен под землёй');if(q.lit)return msg('Здесь и так светло');inv.splice(inv.indexOf(n),1);q.lit=1;env('dark');setTimeout(()=>{q.lit=0;env(Z[zn].k)},60000);return msg('Химсвет вспыхнул: вокруг светло целую минуту')}
 
 if(FD[n]){inv.splice(inv.indexOf(n),1);hg=Math.min(100,hg+FD[n][0]);th=Math.max(0,Math.min(100,th+FD[n][1]));return msg('Съедено: '+n)}
 if(n=='Аптечка'){if(hp>=100)return msg('Здоровье полное');inv.splice(inv.indexOf(n),1);hp=Math.min(100,hp+50);return msg('Аптечка использована: +50 здоровья')}
 if(PR[n]&&hn==n){worn=worn==n?0:n;$('mk').style.opacity=worn?1:0;if(worn)setHand(0);else setHand(n);msg(worn?'Противогаз надет':'Противогаз снят')}
 else if(n=='Фонарик'&&hn==n){fon=!fon;env(Z[zn].k);msg('Фонарик '+(fon?'включён':'выключен'))}
 else{if(worn){worn=0;$('mk').style.opacity=0}setHand(hn==n&&n!='Фонарик'?0:n);msg(PR[n]?'В руке. Тапни ещё раз, чтобы надеть':'В руке: '+n)}})}
for(const [i,f] of [['ab',use],['cb',cr],['ib',invp],['fs',fsc],['jp',jmp],['rn',trun]]){$(i).addEventListener('touchstart',e=>{e.preventDefault();f()},{passive:false});$(i).addEventListener('click',f)}
addEventListener('touchstart',e=>{if(e.target.closest('.b,.ov'))return;for(const t of e.changedTouches){const m=t.clientX<innerWidth*.45;tch[t.identifier]={m,x:t.clientX,y:t.clientY,sx:t.clientX,sy:t.clientY,d:0,t:Date.now()};
 if(m){jb.style.display='block';jb.style.left=t.clientX-50+'px';jb.style.top=t.clientY-50+'px';jk.style.transform=''}}},{passive:true});
addEventListener('touchmove',e=>{if(!e.target.closest('.ov'))e.preventDefault();for(const t of e.changedTouches){const o=tch[t.identifier];if(!o)continue;
 if(o.m){let dx=(t.clientX-o.sx)/50,dy=(t.clientY-o.sy)/50,l=Math.hypot(dx,dy);if(l>1){dx/=l;dy/=l}mv.x=dx;mv.y=-dy;jk.style.transform=`translate(${dx*30}px,${dy*30}px)`}
 else{const a=t.clientX-o.x,b=t.clientY-o.y;o.d+=Math.abs(a)+Math.abs(b);yaw-=a*.006;pitch=Math.max(-1.4,Math.min(1.4,pitch-b*.005));o.x=t.clientX;o.y=t.clientY}}},{passive:false});
const te=e=>{for(const t of e.changedTouches){const o=tch[t.identifier];if(o){if(o.m){mv.x=mv.y=0;jb.style.display='none'}else if(o.d<12&&Date.now()-o.t<250)use()}delete tch[t.identifier]}};
addEventListener('touchend',te);addEventListener('touchcancel',te);
addEventListener('keydown',e=>{K[e.key.toLowerCase()]=1;if(e.key=='e')use();if(e.key==' '){e.preventDefault();jmp()}if(e.key=='c')cr();if(e.key=='i')invp()});addEventListener('keyup',e=>K[e.key.toLowerCase()]=0);
/* старт игры — в блоке «МЕНЮ» в конце скрипта */
function blk(x,z){if(window.CHT&&CHT.nc)return 0;const q=Z[zn],B=q.B;if(x<B[0]+.4||x>B[1]-.4||z<B[2]+.4||z>B[3]-.4)return 1;return q.R.some(r=>x>r[0]-.4&&x<r[1]+.4&&z>r[2]-.4&&z<r[3]+.4)}
let last=0;
function loop(t){requestAnimationFrame(loop);RM=1;MV=0;const dt=paused?0:Math.min((t-last)/1e3,.05);last=t;
 for(let i=fall.length-1;i>=0;i--){const f=fall[i];f.t+=dt;f.o.position.y-=dt*4;f.o.rotation.z+=dt*5;if(f.t>1){sc.remove(f.o);fall.splice(i,1)}}
 if(an){an.t+=dt;const k=Math.min(an.t/3.5,1);P.y=an.a+(an.b-an.a)*k;if(k>=1){const d=an.d;an=null;arrive(d)}}
 else if(!busy){yaw+=((K.arrowleft|0)-(K.arrowright|0))*dt*2;
  const f=mv.y+((K.w|0)-(K.s|0)),s=mv.x+((K.d|0)-(K.a|0)),v=(crouch?2:(RN||K.shift)?7:4.2)*dt,nx=P.x+(-Math.sin(yaw)*f+Math.cos(yaw)*s)*v,nz=P.z+(-Math.cos(yaw)*f-Math.sin(yaw)*s)*v;
  MV=Math.min(1,Math.hypot(f,s));RM=MV>.1&&(RN||K.shift)&&!crouch?2.2:1;if(jv||jy){jv-=16*dt;jy=Math.max(0,jy+jv*dt);if(!jy)jv=0}if(!blk(nx,P.z))P.x=nx;if(!blk(P.x,nz))P.z=nz;
  h+=((crouch?.9:1.7)-h)*Math.min(1,dt*10);P.y=Z[zn].y+(Z[zn].hf?Z[zn].hf(P.z,P.x):0)+h+jy+(window.CHT?CHT.tick(dt):0);
  const o=look();document.body.classList.toggle('tg',!!o);$('t').textContent=o?(weld&&o.userData.exit?'Бей по двери! (тапай)':o.userData.hint):''}
 if(!dead&&(!busy||an)){hg=Math.max(0,hg-dt*RM*100/2100);th=Math.max(0,th-dt*RM*100/2100);if(!hg||!th){hp-=dt*2;if(hp<=0)over(hg?'Ты умер от жажды.':'Ты умер от голода.')}}
 sb(1,hp);sb(2,hg);sb(3,th);
 if(npc&&npc.hs&&zn==npc.S.n&&!busy){const g=npc.g,dx=P.x-g.position.x,dz=P.z-g.position.z,d=Math.hypot(dx,dz);npc.cd-=dt;
  if(d<14&&d>.9){const nx=g.position.x+dx/d*3.4*dt,nz=g.position.z+dz/d*3.4*dt;if(!blk(nx,g.position.z))g.position.x=nx;if(!blk(g.position.x,nz))g.position.z=nz}g.rotation.y=Math.atan2(dx,dz);
  if(d<1.4&&npc.cd<=0){npc.cd=1.2;hp-=25;msg('Диггер ударил тебя ножом!');if(hp<=0)over('Другой диггер зарезал тебя ножом.')}}
 for(const l of opn)l.rotation.x+=(-1.9-l.rotation.x)*Math.min(1,dt*8);
 if(wtm>0&&(wtm-=dt)<=0){weld={t:30,h:0};msg('Чопы заварили люк! Выбивай дверь, пока шов не остыл!')}
 if(weld){weld.t-=dt;$('w').textContent='🔥 Заварка остынет через '+Math.ceil(weld.t)+' с. Бей по двери!';if(weld.t<=0)over('Заварка остыла. Люк закрыт навсегда, а ты остался под землёй.')}
 if(hn=='Счётчик радиации'&&(rt-=dt)<0){rt=.2;const v=rad(),x=rcv.getContext('2d');x.fillStyle='#10200f';x.fillRect(0,0,128,64);x.fillStyle='#7f7';x.strokeStyle='#7f7';x.font='bold 22px monospace';x.fillText(v.toFixed(2)+' мЗв/ч',4,26);x.fillRect(6,40,Math.min(116,v/5*116),12);x.strokeRect(6,40,116,12);rtx.needsUpdate=true}
 wfall(dt);for(const w of WK){w.x+=w.d*w.s*dt;if(w.x>w.b||w.x<w.a){w.d*=-1;w.G.rotation.y=w.d>0?Math.PI/2:-Math.PI/2}w.G.position.x=w.x}
 if(fl.visible&&(FW+=dt)>150){FW=0;wear(hn=='Фонарик'?'Фонарик':'Налобник',.3);env(Z[zn].k)}
 MVs+=(MV-MVs)*Math.min(1,dt*8);{const ph=t*.0011*(5+MVs*3.5);hand.position.set(.24+Math.sin(ph*.5)*(.004+.014*MVs),-.22+Math.sin(ph)*(.004+.016*MVs),-.5);hand.rotation.z=Math.sin(ph*.5)*(.012+.04*MVs)}
 cmp();anim(dt);cam.rotation.set(pitch,yaw,0);FWV.set(0,0,-1).applyQuaternion(cam.quaternion);fl.position.copy(P).addScaledVector(FWV,.15);flt.position.copy(P).addScaledVector(FWV,12);gfx(dt,t);window.AUD&&AUD.run(RM>1);window.SLD&&SLD.tick(dt);R.render(sc,cam)}

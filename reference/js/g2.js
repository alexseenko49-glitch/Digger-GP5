function mkcv(w,h,f){const c=document.createElement('canvas');c.width=w;c.height=h;f(c.getContext('2d'),w,h);const t=new T.CanvasTexture(c);t.anisotropy=8;return t}
function bake(ge){const nr=ge.attributes.normal,cl=new Float32Array(nr.count*3);for(let i=0;i<nr.count;i++){const k=Math.max(.4,Math.min(1.15,.72+(nr.getY(i)*.7+nr.getZ(i)*.6-nr.getX(i)*.4)*.45));cl[i*3]=cl[i*3+1]=cl[i*3+2]=k}ge.setAttribute('color',new T.BufferAttribute(cl,3))}
const TXW=mkcv(128,512,(x,w,h)=>{const g=x.createLinearGradient(0,0,w,0);g.addColorStop(0,'#7c8288');g.addColorStop(.5,'#e6eaee');g.addColorStop(1,'#8a9096');x.fillStyle=g;x.fillRect(0,0,w,h);for(let i=0;i<600;i++){x.fillStyle='rgba('+(Math.random()<.5?'255,255,255':'0,0,0')+','+Math.random()*.12+')';x.fillRect(Math.random()*w,Math.random()*h,1,10+Math.random()*50)}x.fillStyle='#3a3e44';x.font='bold 13px system-ui,sans-serif';x.textAlign='center';x.save();x.translate(w/2+2,h/2);x.rotate(-Math.PI/2);x.fillText('ХРОМ-ВАНАДИЙ 17×19',0,0);x.restore();x.fillStyle='#2a2e34';x.fillRect(0,0,w,6);x.fillRect(0,h-6,w,6)}),
TXK=mkcv(128,128,(x,w,h)=>{x.fillStyle='#2b2b2b';x.fillRect(0,0,w,h);x.strokeStyle='#5a5a5a';x.lineWidth=2;for(let i=-h;i<w+h;i+=8){x.beginPath();x.moveTo(i,0);x.lineTo(i+h,h);x.stroke();x.beginPath();x.moveTo(i,h);x.lineTo(i+h,0);x.stroke()}}),
TXB=mkcv(128,128,(x,w,h)=>{x.fillStyle='#e0a820';x.fillRect(0,0,w,h);x.fillStyle='#1c1c1c';x.fillRect(0,14,w,8);x.fillRect(0,106,w,8);x.fillStyle='rgba(0,0,0,.25)';for(let i=0;i<400;i++)x.fillRect(Math.random()*w,Math.random()*h,2,2);x.fillStyle='#1c1c1c';x.font='bold 15px system-ui,sans-serif';x.textAlign='center';x.fillText('ФОНАРЬ',w/2,70)}),
WP=[[.016,-.215],[.034,-.2],[.045,-.17],[.04,-.14],[.0175,-.115],[.0175,.115],[.04,.14],[.045,.17],[.034,.2],[.016,.215],[.016,.17],[-.016,.17],[-.016,.215],[-.034,.2],[-.045,.17],[-.04,.14],[-.0175,.115],[-.0175,-.115],[-.04,-.14],[-.045,-.17],[-.034,-.2],[-.016,-.215],[-.016,-.17],[.016,-.17]];
function tool(n,u){const G=new T.Group(),PI=Math.PI,
mk=(ge,o)=>{o=o||{};const c=o.c==null?0xffffff:o.c;if(u){bake(ge);return new T.MeshBasicMaterial({map:o.m||null,color:c,vertexColors:true})}return new T.MeshPhongMaterial({map:o.m||null,color:c,shininess:o.s||60,specular:o.sp||0x888888,emissive:o.e||0})},
a=(ge,x,y,z,o)=>{const m=new T.Mesh(ge,mk(ge,o));m.position.set(x,y,z);G.add(m);return m},
cz=(rt,rb,h)=>new T.CylinderGeometry(rt,rb,h,24).rotateX(PI/2);
if(n=='Гаечный ключ'){const sh=new T.Shape();WP.forEach((q,i)=>i?sh.lineTo(q[0],q[1]):sh.moveTo(q[0],q[1]));const ge=new T.ExtrudeGeometry(sh,{depth:.016,bevelEnabled:true,bevelThickness:.003,bevelSize:.003,bevelSegments:2});ge.translate(0,0,-.008);const uv=ge.attributes.uv,ps=ge.attributes.position;for(let i=0;i<uv.count;i++)uv.setXY(i,(ps.getX(i)+.05)/.1,(ps.getY(i)+.22)/.44);ge.rotateX(-PI/2);a(ge,0,0,0,{m:TXW,sp:0xffffff,s:140});G.scale.setScalar(.85)}
else{a(cz(.03,.03,.14),0,0,.04,{m:TXB,s:40});a(cz(.0315,.0315,.07),0,0,.045,{m:TXK,s:20});a(cz(.032,.032,.03),0,0,.125,{c:0x222222});a(cz(.012,.012,.016),0,0,.148,{c:0xcc2222,s:20});
a(cz(.032,.052,.07),0,0,-.065,{c:0x2a2a2e,s:90,sp:0xaaaaaa});for(const z of[-.05,-.065,-.08])a(cz(.054,.054,.006),0,0,z,{c:0x1a1a1e,s:90});
a(cz(.056,.056,.012),0,0,-.106,{c:0xd0d0d0,s:150,sp:0xffffff});a(cz(.046,.046,.004),0,0,-.113,{c:0xfff2b8,e:0xaa8830});a(new T.BoxGeometry(.014,.01,.034),0,.034,.07,{c:0xcc2222,s:20})}
return G}
function filt(u){const g=new T.Group(),m=new T.Mesh(new T.CylinderGeometry(.06,.06,.16,10),u?MB({color:0x335533}):M(0x335533));m.rotation.z=Math.PI/2;g.add(m);return g}
function setHand(n){hn=n;while(hand.children.length)hand.remove(hand.children[0]);hand.rotation.x=0;if(n)env(Z[zn].k);else env(Z[zn].k);if(!n)return;
 const a=(g,c,x,y,z)=>{const o=new T.Mesh(g,MB({color:c}));o.position.set(x,y,z);hand.add(o);return o};
 if(n=='Фонарик'||n=='Гаечный ключ')hand.add(tool(n,1));
 
 else if(n=='Фильтр')hand.add(filt(1));
  else if(n=='Молоток'){a(new T.CylinderGeometry(.014,.014,.34,8),0x8a5a2a,0,0,0);a(new T.BoxGeometry(.14,.07,.06),0x8a8a8a,0,.17,0);hand.rotation.x=-.3}
  else if(n=='Лом'){a(new T.CylinderGeometry(.014,.014,.62,8),0x3a3a3e,0,0,0);a(new T.CylinderGeometry(.017,.017,.16,8),0xb02a1a,0,-.23,0);hand.rotation.x=-.3}
 else if(n=='Счётчик радиации'){a(new T.BoxGeometry(.12,.2,.04),0x555555,0,0,0);rcv=document.createElement('canvas');rcv.width=128;rcv.height=64;rtx=new T.CanvasTexture(rcv);
  const q=new T.Mesh(new T.PlaneGeometry(.1,.05),MB({map:rtx}));q.position.set(0,.04,.021);hand.add(q);hand.rotation.x=-.5}
 else if(PR[n]){const g=mask3(n,1);g.scale.setScalar(.7);g.userData.hm=n;hand.add(g)}}
function give(n,eq){inv.push(n);if(eq||(!hn&&!worn&&!NH.includes(n)))setHand(n);hud()}
function rad(){const S=SH[zn.slice(1)];if(S)return .2+Math.max(0,5-Math.hypot(P.x-(S.x+14),P.z-(S.z-19))/3)+Math.random()*.05;return zn=='out'?.12+Math.random()*.03:.08}
function fsc(q){const e=document.documentElement,f=e.requestFullscreen||e.webkitRequestFullscreen,fe=document.fullscreenElement||document.webkitFullscreenElement;
 if(fe)return(document.exitFullscreen||document.webkitExitFullscreen).call(document);if(!f)return q===1||msg('Полный экран не поддерживается. На iPhone: «Поделиться» → «На экран Домой»');
 try{Promise.resolve(f.call(e)).catch(()=>q===1||msg('Полный экран заблокирован в этом окне. Открой игру отдельной вкладкой'))}catch(x){}}
function msg(s,d){const m=$('m');m.textContent=s;m.style.opacity=1;clearTimeout(mt);mt=setTimeout(()=>m.style.opacity=0,d||3200)}
function sb(i,v){v=Math.max(0,v);const e=$('b'+i),u=e.parentNode,r=Math.round(v);e.style.width=v+'%';if(u.dataset.v!=r){u.dataset.v=r;u.parentNode.classList.toggle('low',v<25)}}
function hud(){$('h').innerHTML='<span class="ch cm">💰 <b>'+money+'</b><small>грн</small></span><span class="ch">🎒 <b>'+used()+'/'+cap()+'</b></span><span class="ch">🎭 <b>'+inv.filter(x=>PR[x]).length+'</b></span><span class="ch">🔩 <b>'+cnt('Фильтр')+'</b></span>'+(has('Гаечный ключ')?'<span class="ch">🔧</span>':'')}
function env(k){const fc=hn=='Фонарик'&&cond('Фонарик')<3?cond('Фонарик'):has('Налобник')&&cond('Налобник')<3?cond('Налобник'):3,f=fc<3&&fon&&k=='dark';fl.intensity=[8,6.8,4][fc]||0;hemi.visible=sun.visible=k=='out';amb.intensity=k=='dark'?(Z[zn].lit?.85:.16):k=='in'?.9:0;const c=k=='out'?SKY:k=='in'?0x20150d:0;
 dome.visible=k=='out';APL.forEach(l=>l.visible=zn=='ap');sc.background.set(c);sc.fog.color.set(c);sc.fog.density=k=='out'?.006:k=='dark'?(Z[zn].lit?.012:f?.03:.07):.002;fl.visible=f}
function over(s){if(!dead)penalty();dead=1;busy=1;$('p').style.display='none';const o=$('o');o.style.opacity=1;o.style.pointerEvents='auto';o.innerHTML='<div><h1 style="color:var(--ac)">Game Over</h1><p>'+s+'</p><p>Вещи при тебе потеряны, деньги поделены пополам. Квартира, мебель и рюкзак остались.</p><button onclick="location.reload()">Ещё раз</button></div>'}
function panel(t,gi,pk){busy=1;const p=$('p');p.style.display='grid';const draw=()=>{const it=gi();p.innerHTML='<div class="pc"><h2>'+t+'</h2><div class="g">'+(it.length?'':'<i>Пусто</i>')+'</div><button id="px">Закрыть</button></div>';
 it.forEach((x,i)=>{const b=document.createElement('button');b.className='it';b.innerHTML=(IMG[x.n]?'<img src="'+IMG[x.n]+'">':'<span>'+x.e+'</span>')+'<b>'+x.n+'</b>'+(x.s?'<small>'+x.s+'</small>':'');b.onclick=()=>{pk(x,i);hud();draw()};p.querySelector('.g').append(b)});
 $('px').onclick=()=>{p.style.display='none';busy=0}};draw()}
function buy(n,p){if(full())return;if(UNI.includes(n)&&has(n))return msg('Уже куплено');if(money<p)return msg('Не хватает денег');money-=p;if(UNI.includes(n))give(n,n=='Фонарик');else{inv.push(n);hud()}msg('Куплено: '+n+' за '+p+' грн')}
function sell(n,i){if(worn==n&&cnt(n)==1)return msg('Сначала сними противогаз');let p=PR[n]*[1,.75,.45,.15][inv.c[i]];inv.splice(i,1);const f=inv.indexOf('Фильтр');if(f<0)p/=2;else inv.splice(f,1);p=Math.round(p);money+=p;if(hn==n&&!has(n))setHand(0);msg('Продан '+n+' за '+p+' грн'+(f<0?' (без фильтра вдвое дешевле)':''))}
function tp(n,x,z,yw){busy=1;const o=$('o');o.textContent='';o.style.opacity=1;setTimeout(()=>{zn=n;P.set(x,Z[n].y+1.7,z);yaw=yw;h=1.7;env(Z[n].k);o.style.opacity=0;busy=0;greet(n)},350)}
const P=cam.position;
/* ===== улица ===== */
const BN=[],STP=[],SHP=[],PPL=[];
bx(400,.1,400,0x55664a,0,-.05,0);bx(400,.1,9,0x383838,0,.01,0);bx(400,.12,3,0x9a9a9a,0,.03,-6.5);bx(400,.12,3,0x9a9a9a,0,.03,6.5);
for(let i=-19;i<20;i++)bx(2,.02,.2,0xeeeeee,i*10,.07,0);
const wc=document.createElement('canvas');wc.width=wc.height=128;{const x=wc.getContext('2d');x.fillStyle='#e8e2d6';x.fillRect(0,0,128,128);
for(let i=0;i<900;i++){x.fillStyle='rgba(0,0,0,'+Math.random()*.07+')';x.fillRect(Math.random()*128,Math.random()*128,2,2)}
x.fillStyle='rgba(80,70,60,.4)';x.fillRect(0,0,128,3);x.fillRect(0,0,3,128);
x.fillStyle='#f4f1ea';x.fillRect(22,14,84,70);const g=x.createLinearGradient(0,18,0,80);g.addColorStop(0,'#9db4c9');g.addColorStop(1,'#2f4358');x.fillStyle=g;x.fillRect(27,19,74,60);
x.fillStyle='rgba(255,255,255,.2)';x.beginPath();x.moveTo(27,19);x.lineTo(62,19);x.lineTo(27,62);x.fill();x.fillStyle='rgba(205,170,120,.55)';x.fillRect(27,19,22,60);
x.fillStyle='#f4f1ea';x.fillRect(62,19,4,60);x.fillRect(27,46,74,4);x.fillStyle='#8c8478';x.fillRect(18,84,92,6);x.fillStyle='rgba(60,50,40,.2)';x.fillRect(18,90,92,12)}
const wt=new T.CanvasTexture(wc);wt.wrapS=wt.wrapT=T.RepeatWrapping;wt.repeat.set(4,4);wt.anisotropy=8;
function bl(x,z,bn){wl(bx(18,16,10,0,x,8,z,new T.MeshLambertMaterial({map:wt,color:[0xd9cdb8,0xc8c8c0,0xe2d4bc][Math.abs(x/5|0)%3]})),rects);bx(18.2,1.2,10.1,0x6e6a62,x,.6,z);bx(18.8,.6,10.8,0x7a756c,x,16.3,z);if(!bn)return;bx(4.4,.2,2,0x5a5750,x,3.5,z+5.9);
 ac(bx(2.4,2.8,.2,0x3b2a1e,x,1.4,z+5.1),'Подъезд',x==-20?()=>tp('sw',150,-9.8,Math.PI):()=>msg('Домофон. Здесь делать нечего'));
 const hb=[bx(2.2,.1,.6,0x6b4a2a,x+5,.5,z+8.5),bx(2.2,.5,.1,0x6b4a2a,x+5,.85,z+8.2)];for(const q of[-.95,.95])for(const e of[.22,-.18])hb.push(bx(.1,.45,.1,0x333333,x+5+q,.225,z+8.5+e));hb.push(bx(2,.06,.06,0x333333,x+5,.2,z+8.5));BN.push({x:x+5,z:z+8.5,s:1,w:2.2,o:hb});Math.random()<.2&&gran(x+5,z+8.5)}
[-120,-95,-70,-45,-20,5,30,55,80,105].forEach(x=>bl(x,-32,1));[-110,-60,-10,40,90].forEach(x=>bl(x,-70,1));[-100,-50,0,50,100].forEach(x=>bl(x,70,1));
function winT(c){const k=document.createElement('canvas');k.width=128;k.height=80;const x=k.getContext('2d'),g=x.createLinearGradient(0,0,0,80);g.addColorStop(0,'#fff2c8');g.addColorStop(1,'#c89a5a');x.fillStyle=g;x.fillRect(0,0,128,80);for(let r=0;r<3;r++){x.fillStyle='#5a4028';x.fillRect(0,21+r*24,128,3);for(let i=0;i<9;i++){x.fillStyle=c[(i+r)%c.length];const h=10+(i*5+r*3)%9;x.fillRect(4+i*14,21+r*24-h,8+(i*7+r*5)%6,h)}}return new T.CanvasTexture(k)}
function awn(col){const k=document.createElement('canvas');k.width=256;k.height=32;const x=k.getContext('2d'),c=new T.Color(col).offsetHSL(0,.1,.08).getStyle();for(let i=0;i<8;i++){x.fillStyle=i%2?'#f2ecdf':c;x.fillRect(i*32,0,32,32)}return new T.MeshPhongMaterial({map:new T.CanvasTexture(k),shininess:8,side:T.DoubleSide})}

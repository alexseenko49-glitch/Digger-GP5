/* ===== ДОПОЛНЕНИЕ 14: RTX — состарённые бомбоубежища (облупленная краска, дыры, трещины, ржавчина, плесень, лужи) ===== */
(()=>{try{
const AN=R.capabilities.getMaxAnisotropy(),K=4.5,E=.012;
const mk=s=>()=>{s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
let rn=mk(777);
const r=(a,b)=>a+rn()*(b-a),cv=w=>{const c=document.createElement('canvas');c.width=c.height=w;return c},tx=c=>{const t=new T.CanvasTexture(c);t.anisotropy=AN;return t};
const pl=(x,p)=>{x.beginPath();p.forEach((q,i)=>i?x.lineTo(q[0],q[1]):x.moveTo(q[0],q[1]));x.closePath()};
const bl=(cx,cy,rx,ry,n,j)=>{const a=r(0,6.3),a2=r(0,6.3),o=[];for(let i=0;i<n;i++){const t=i/n*6.2832,m=1+Math.sin(t*3+a)*.2+Math.sin(t*5+a2)*.14+r(-j,j);o.push([cx+Math.cos(t)*rx*m,cy+Math.sin(t)*ry*m])}return o};
const sh=(p,cx,cy,s)=>p.map(q=>[cx+(q[0]-cx)*s,cy+(q[1]-cy)*s]);
/* трещина: тёмная жила + светлая кромка + углубление в bump */
function crack(c,b,x,y,a,n,w,d){const p=[[x,y]];for(let i=0;i<n;i++){a+=r(-.5,.5);x+=Math.cos(a)*r(10,24);y+=Math.sin(a)*r(10,24);p.push([x,y]);if(d<2&&rn()<.12)crack(c,b,x,y,a+r(-1.2,1.2),n>>1,w*.7,d+1)}
 [[c,'rgba(0,0,0,.22)',w*3],[c,'rgba(6,5,4,.88)',w],[c,'rgba(255,255,255,.08)',w*.6,1],[b,'#262626',w*2.4]].forEach(([q,s,l,o])=>{q.strokeStyle=s;q.lineWidth=l;q.beginPath();p.forEach((v,i)=>i?q.lineTo(v[0]+(o||0),v[1]+(o||0)):q.moveTo(v[0]+(o||0),v[1]+(o||0)));q.stroke()})}
/* стеновая панель 4.5×4 м: [низ, верх, облупленностей, дыр, кирпич] ; null = голый бетон */
const PAL=[['#4e5a3c','#b9b39b',11,1,0],['#44596a','#a9aba4',12,1,0],['#7b5b36','#9f9a84',10,0,0],['#2f4c47','#b2b1a2',13,1,0],['#566248','#aaa48e',9,3,1],['#5a5f6a','#a29c8c',10,3,1],null];
function panel(k){const W=1024,C=cv(W),B=cv(512),c=C.getContext('2d'),b=B.getContext('2d'),P=PAL[k];b.fillStyle='#808080';b.fillRect(0,0,512,512);b.scale(.5,.5);
 const dy=640;
 if(P){c.globalAlpha=.95;c.fillStyle=P[1];c.fillRect(0,0,W,dy);c.fillStyle=P[0];c.fillRect(0,dy,W,W-dy);c.globalAlpha=1;
  for(let i=0;i<2400;i++){c.fillStyle=rn()<.5?'rgba(0,0,0,.05)':'rgba(255,255,255,.04)';c.fillRect(r(0,W),r(0,W),r(1,3),r(20,160))}
  for(let i=0;i<30;i++){const x=r(0,W),y=r(0,W),q=r(40,140),g=c.createRadialGradient(x,y,0,x,y,q);g.addColorStop(0,'rgba(30,25,15,.16)');g.addColorStop(1,'rgba(30,25,15,0)');c.fillStyle=g;c.fillRect(x-q,y-q,q*2,q*2)}
  c.fillStyle='rgba(20,18,12,.55)';c.fillRect(0,dy-5,W,9);c.fillStyle='rgba(255,255,240,.25)';c.fillRect(0,dy+5,W,2);b.fillStyle='#969696';b.fillRect(0,0,W,W)}
 else{c.fillStyle='rgba(118,114,106,.45)';c.fillRect(0,0,W,W);for(let i=0;i<5000;i++){c.fillStyle=rn()<.5?'rgba(0,0,0,.12)':'rgba(255,255,255,.08)';c.fillRect(r(0,W),r(0,W),r(1,3),r(1,3))}
  for(const x of[340,690]){c.fillStyle='rgba(0,0,0,.5)';c.fillRect(x,0,3,W);b.fillStyle='#303030';b.fillRect(x-1,0,5,W)}
  for(let i=0;i<4;i++)for(let j=0;j<3;j++){const x=130+i*250,y=200+j*260;c.fillStyle='rgba(10,8,6,.85)';c.beginPath();c.arc(x,y,5,0,6.3);c.fill();if(rn()<.5){const f=c.createLinearGradient(0,y,0,y+120);f.addColorStop(0,'rgba(120,55,20,.45)');f.addColorStop(1,'rgba(120,55,20,0)');c.fillStyle=f;c.fillRect(x-3,y,6,120)}}}
 const UN=['#6b5f52','#857f72','#5a3a2a','#7a3d2c'];
 const peel=(cx,cy,rx,ry)=>{const p=bl(cx,cy,rx,ry,22,.3),u=sh(p,cx,cy,.84);
  c.save();c.globalCompositeOperation='destination-out';pl(c,p);c.fill();c.restore();
  c.fillStyle=UN[rn()*4|0];pl(c,u);c.fill();
  for(let i=0;i<70;i++){c.fillStyle=rn()<.5?'rgba(0,0,0,.18)':'rgba(255,255,255,.1)';c.fillRect(cx+r(-rx,rx)*.8,cy+r(-ry,ry)*.8,r(1,4),r(1,3))}
  if(rn()<.6){c.save();c.globalCompositeOperation='destination-out';pl(c,sh(p,cx,cy,.5));c.fill();c.restore()}
  c.lineWidth=2;c.strokeStyle='rgba(255,250,230,.35)';c.save();c.translate(0,-1.5);pl(c,p);c.stroke();c.restore();c.strokeStyle='rgba(0,0,0,.45)';c.save();c.translate(0,2.5);pl(c,p);c.stroke();c.restore();
  b.fillStyle='#707070';pl(b,p);b.fill();b.fillStyle='#585858';pl(b,u);b.fill()};
 const n=P?P[2]:0;for(let i=0;i<n;i++){const z=rn(),cy=z<.4?r(0,200):z<.65?r(580,720):z<.9?r(720,W):r(0,W);peel(r(0,W),cy,r(25,120),r(18,90))}
 for(let i=0;i<7;i++){const x=r(0,W),w=r(8,40),y=r(0,300),L=r(200,600),g=c.createLinearGradient(0,y,0,y+L),col=rn()<.5?'110,70,30':'60,55,40';g.addColorStop(0,'rgba('+col+','+r(.18,.34)+')');g.addColorStop(1,'rgba('+col+',0)');c.fillStyle=g;c.fillRect(x,y,w,L)}
 for(let i=0;i<3;i++){const x=r(0,W),y=r(80,700),q=r(8,24),g=c.createRadialGradient(x,y,0,x,y,q);g.addColorStop(0,'rgba(140,65,22,.75)');g.addColorStop(1,'rgba(140,65,22,0)');c.fillStyle=g;c.fillRect(x-q,y-q,q*2,q*2);const f=c.createLinearGradient(0,y,0,y+q*9);f.addColorStop(0,'rgba(120,55,20,.38)');f.addColorStop(1,'rgba(120,55,20,0)');c.fillStyle=f;c.fillRect(x-q*.3,y,q*.6,q*9)}
 for(let i=0;i<3;i++){const x=r(0,W),y=rn()<.6?r(780,W):r(0,130);for(let j=0;j<90;j++){const a=r(0,6.3),d=r(0,90)*rn();c.fillStyle=rn()<.7?'rgba(14,22,12,'+r(.15,.4)+')':'rgba(80,98,66,.18)';c.beginPath();c.arc(x+Math.cos(a)*d*1.5,y+Math.sin(a)*d*.8,r(1.5,6),0,6.3);c.fill()}}
 for(let i=0;i<5;i++){c.strokeStyle=rn()<.5?'rgba(235,230,210,.13)':'rgba(0,0,0,.1)';c.lineWidth=r(1,2.5);const x=r(0,W-200),y=r(dy+20,dy+240);c.beginPath();c.moveTo(x,y);c.lineTo(x+r(40,200),y+r(-4,4));c.stroke()}
 if(P&&P[4])for(let i=0;i<2;i++){const cx=r(120,W-120),cy=r(150,800),rx=r(60,120),ry=r(45,90),p=bl(cx,cy,rx,ry,18,.3);
  c.save();c.globalCompositeOperation='destination-out';pl(c,p);c.fill();c.restore();c.save();pl(c,p);c.clip();b.save();pl(b,p);b.clip();b.fillStyle='#484848';b.fillRect(cx-rx*1.5,cy-ry*1.5,rx*3,ry*3);
  c.fillStyle='#a29a8a';c.fillRect(cx-rx*1.5,cy-ry*1.5,rx*3,ry*3);
  for(let y=cy-ry*1.5,j=0;y<cy+ry*1.5;y+=30,j++)for(let x=cx-rx*1.5-(j&1)*31;x<cx+rx*1.5;x+=62){if(rn()<.1)continue;const v=r(-22,22)|0;c.fillStyle='rgb('+(143+v)+','+(77+v/2|0)+','+(56+v/2|0)+')';c.fillRect(x+2,y+2,58,26);b.fillStyle='#707070';b.fillRect(x+2,y+2,58,26)}
  c.restore();b.restore();c.strokeStyle='rgba(0,0,0,.45)';c.lineWidth=3;pl(c,p);c.stroke()}
 let g=c.createLinearGradient(0,W,0,W*.75);g.addColorStop(0,'rgba(12,9,6,.65)');g.addColorStop(1,'rgba(12,9,6,0)');c.fillStyle=g;c.fillRect(0,W*.75,W,W*.25);
 g=c.createLinearGradient(0,0,0,W*.14);g.addColorStop(0,'rgba(12,9,6,.5)');g.addColorStop(1,'rgba(12,9,6,0)');c.fillStyle=g;c.fillRect(0,0,W,W*.14);
 const nc=P?3:5;for(let i=0;i<nc;i++)crack(c,b,r(0,W),r(0,W),r(0,6.3),r(8,16)|0,r(1.2,2.2),0);
 const nh=P?P[3]:3;
 for(let i=0;i<nh+2;i++){const cx=r(80,W-80),cy=r(120,W-160),tiny=i>=nh||rn()<.35,R=tiny?r(4,9):r(18,44),p=bl(cx,cy,R,R*r(.8,1.3),tiny?8:14,.35),big=sh(p,cx,cy,tiny?2:1.6);
  c.fillStyle='rgba(170,162,146,.5)';pl(c,big);c.fill();for(let j=0;j<(tiny?3:6);j++)crack(c,b,cx,cy,r(0,6.3),tiny?2:4,1.3,2);
  const q=c.createRadialGradient(cx,cy,R*.1,cx,cy,R*1.2);q.addColorStop(0,'#040303');q.addColorStop(.75,'#15110d');q.addColorStop(1,'#2c261f');c.fillStyle=q;pl(c,p);c.fill();
  if(!tiny&&rn()<.5){c.lineCap='round';c.strokeStyle='#5e3418';c.lineWidth=3;c.beginPath();c.moveTo(cx-R,cy-R*.3);c.lineTo(cx+R,cy+R*.2);c.stroke();c.strokeStyle='rgba(200,110,50,.55)';c.lineWidth=1;c.stroke()}
  c.strokeStyle='rgba(235,228,210,.3)';c.lineWidth=2;pl(c,sh(p,cx,cy,1.08));c.stroke();
  if(!tiny){const f=c.createLinearGradient(0,cy+R,0,cy+R*5);f.addColorStop(0,'rgba(160,150,135,.3)');f.addColorStop(1,'rgba(160,150,135,0)');c.fillStyle=f;c.fillRect(cx-R*.8,cy+R,R*1.6,R*4)}
  b.fillStyle='#b4b4b4';pl(b,big);b.fill();b.fillStyle='#0c0c0c';pl(b,p);b.fill()}
 return[tx(C),tx(B)]}
/* спрайты: 0,1 лужи; 2 трещины и грязь; 3 мусор и хлопья краски; 4 потолок: потёки; 5 потолок: плесень и арматура */
function sprite(t){const S=512,C=cv(S),B=cv(S),c=C.getContext('2d'),b=B.getContext('2d');b.fillStyle='#808080';b.fillRect(0,0,S,S);
 if(t<2){for(let k=0;k<(t?3:1);k++){const cx=t?r(120,390):256,cy=t?r(120,390):256,R=t?r(50,90):r(110,170);for(let i=0;i<5;i++){c.fillStyle='rgba(16,24,32,'+(.14+i*.13)+')';pl(c,bl(cx,cy,R*(1-i*.1),R*(1-i*.1)*.75,20,.25));c.fill()}
   c.strokeStyle='rgba(200,210,220,.15)';c.lineWidth=2;pl(c,bl(cx,cy,R,R*.75,20,.2));c.stroke();for(let i=1;i<5;i++){b.strokeStyle='#9a9a9a';b.lineWidth=3;b.beginPath();b.arc(cx+r(-8,8),cy+r(-8,8),i*R/6,0,6.3);b.stroke()}}}
 else if(t==2){for(let i=0;i<10;i++){const x=r(0,S),y=r(0,S),q=r(30,90),g=c.createRadialGradient(x,y,0,x,y,q);g.addColorStop(0,'rgba(20,16,10,.28)');g.addColorStop(1,'rgba(20,16,10,0)');c.fillStyle=g;c.fillRect(x-q,y-q,q*2,q*2)}for(let i=0;i<4;i++)crack(c,b,r(0,S),r(0,S),r(0,6.3),r(8,16)|0,r(1.5,2.5),0)}
 else if(t==3){for(let i=0;i<9;i++){const x=r(0,S),y=r(0,S),q=r(30,80),g=c.createRadialGradient(x,y,0,x,y,q);g.addColorStop(0,'rgba(140,134,120,.22)');g.addColorStop(1,'rgba(140,134,120,0)');c.fillStyle=g;c.fillRect(x-q,y-q,q*2,q*2)}
  const CL=['#8a8678','#6b675c','#a9a28c','#4e5a3c','#44596a','#b9b39b'];for(let i=0;i<160;i++){const x=r(0,S),y=r(0,S),p=bl(x,y,r(2,8),r(2,5),5,.5);c.fillStyle='rgba(0,0,0,.4)';pl(c,p.map(q=>[q[0]+2,q[1]+2]));c.fill();c.fillStyle=CL[rn()*6|0];pl(c,p);c.fill();b.fillStyle='#b0b0b0';pl(b,p);b.fill()}}
 else if(t==4){for(let i=0;i<4;i++){const cx=r(100,410),cy=r(100,410),R=r(40,110);c.fillStyle='rgba(90,65,35,.14)';pl(c,bl(cx,cy,R,R*.8,20,.25));c.fill();for(let j=1;j<5;j++){c.strokeStyle='rgba(100,70,30,'+(.35-j*.06)+')';c.lineWidth=2;pl(c,bl(cx,cy,R*(.35+j*.17),R*(.35+j*.17)*.8,20,.15));c.stroke()}}}
 else{for(let i=0;i<3;i++){const x=r(60,450),y=r(60,450);for(let j=0;j<120;j++){const a=r(0,6.3),d=r(0,80)*rn();c.fillStyle=rn()<.7?'rgba(14,22,12,'+r(.15,.4)+')':'rgba(80,98,66,.18)';c.beginPath();c.arc(x+Math.cos(a)*d,y+Math.sin(a)*d,r(1.5,6),0,6.3);c.fill()}}
  const cx=r(140,370),cy=r(140,370),p=bl(cx,cy,r(70,120),r(60,90),16,.3);c.save();pl(c,p);c.clip();c.fillStyle='#2a2622';c.fillRect(0,0,S,S);c.strokeStyle='#6b3a1c';c.lineWidth=5;for(let i=-200;i<S+200;i+=44){c.beginPath();c.moveTo(i,cy-120);c.lineTo(i,cy+120);c.stroke();c.beginPath();c.moveTo(cx-170,i);c.lineTo(cx+170,i);c.stroke()}c.restore();
  c.strokeStyle='rgba(150,142,128,.5)';c.lineWidth=3;pl(c,p);c.stroke();b.fillStyle='#303030';pl(b,p);b.fill()}
 return[tx(C),tx(B)]}
/* ===== сборка ===== */
let POOL=null;const MT={};
function pool(){if(POOL)return;rn=mk(777);POOL=1;
 const mat=(a,gl)=>new T.MeshPhongMaterial({map:a[0],bumpMap:a[1],bumpScale:gl?.6:2.2,transparent:true,depthWrite:false,polygonOffset:true,polygonOffsetFactor:-2,polygonOffsetUnits:-2,shininess:gl?160:7,specular:gl?0xdddddd:0x111111});
 for(let k=0;k<7;k++)MT[k]=mat(panel(k));for(let t=0;t<6;t++)MT[10+t]=mat(sprite(t),t<2)}
const G18=new Map(),WT=[17,17,17,17,10,10,12];
function build(S){pool();const i0=SH.indexOf(S),B=Z[S.n].B,x0=B[0],x1=B[1],zN=B[2],zS=B[3],sz=S.z,zc=sz+6;rn=mk((typeof SEED=='number'?SEED:1)^(i0*7919+13));
 const bk={},add=(k,q,nx,ny,nz,fl,u0,u1,v0,v1)=>{const b=bk[k]||(bk[k]={p:[],n:[],u:[],i:[],c:0}),o=b.c;q.forEach(p=>{b.p.push(p[0],p[1],p[2]);b.n.push(nx,ny,nz)});if(fl){const t=u0;u0=u1;u1=t}b.u.push(u0,v0,u1,v0,u1,v1,u0,v1);b.i.push(o,o+1,o+2,o,o+2,o+3);b.c+=4};
 const pick=pv=>{let k;do{let t=r(0,100),i=0;while(i<6&&(t-=WT[i])>0)i++;k=i}while(k==pv);return k};
 /* стена: O — левый нижний угол (по взгляду на неё), (rx,rz) — вправо вдоль стены */
 const face=(ox,oz,rx,rz,L)=>{const nx=-rz,nz=rx;ox+=nx*E;oz+=nz*E;const n=Math.ceil(L/K),sg=L/n;let pv=-1;for(let j=0;j<n;j++){const k=pick(pv);pv=k;const a=j*sg,b=a+sg,fw=sg/K,u0=r(0,1-fw),y0=UY,y1=UY+4,X=s=>ox+rx*s,Zz=s=>oz+rz*s;
   add(k,[[X(a),y0,Zz(a)],[X(b),y0,Zz(b)],[X(b),y1,Zz(b)],[X(a),y1,Zz(a)]],nx,0,nz,rn()<.5,u0,u0+fw,0,1)}};
 face(x0,zN+.2,1,0,x1-x0);face(x1,zS-.2,-1,0,x1-x0);face(x0+.2,zS,0,-1,zS-zN);face(x1-.2,zN,0,1,zS-zN);
 const rooms=[];
 S.objs.forEach(o=>{const g=o.geometry&&o.geometry.parameters;if(!g||!o.isMesh)return;const p=o.position;
  if(g.height===4&&Math.abs(p.y-(UY+2))<.05){if(g.width>=g.depth){face(p.x-g.width/2,p.z+g.depth/2,1,0,g.width);face(p.x+g.width/2,p.z-g.depth/2,-1,0,g.width)}else{face(p.x+g.width/2,p.z+g.depth/2,0,-1,g.depth);face(p.x-g.width/2,p.z-g.depth/2,0,1,g.depth)}}
  else if(g.height===.02&&g.width>2)rooms.push([p.x,p.z,g.width,g.depth,o.material&&o.material.color&&o.material.color.getHex()==0x2a3a42])});
 /* пол: лужи, трещины, мусор */
 const hq=(k,cx,cz,y,w,d,ang,up)=>{const ca=Math.cos(ang),sa=Math.sin(ang),pt=(u,v)=>[cx+(u*ca-v*sa)*w/2,y,cz+(u*sa+v*ca)*d/2];
  add(k,up?[pt(-1,1),pt(1,1),pt(1,-1),pt(-1,-1)]:[pt(-1,-1),pt(1,-1),pt(1,1),pt(-1,1)],0,up?1:-1,0,rn()<.5,0,1,0,1)};
 const fk=wet=>wet?[10,10,11,12,13][rn()*5|0]:[10,11,12,12,13,13,12,13][rn()*8|0];
 for(let i=0,n=Math.round((x1-x0)/4);i<n;i++){const w=r(3.5,6.5);hq(10+(rn()*4|0),r(x0+1,x1-1),r(sz+.5,zc-.5),UY+E,w,w*r(.7,1.3),r(0,6.3),1)}
 rooms.forEach(([cx,cz,w,d,wet])=>{for(let i=0,n=Math.ceil(w*d/45);i<n;i++){const s=r(3.5,6.5);hq(fk(wet),cx+r(-.4,.4)*w,cz+r(-.4,.4)*d,UY+.02+E,s,s*r(.7,1.3),r(0,6.3),1)}});
 /* потолок: потёки, плесень, оголённая арматура */
 for(let i=0;i<55;i++){const s=r(3.5,7);hq(14+(rn()*2|0),r(x0+1,x1-1),r(zN+1,zS-1),UY+4-E,s,s*r(.7,1.3),r(0,6.3),0)}
 const grp=new T.Group();
 for(const k in bk){const b=bk[k],ge=new T.BufferGeometry();ge.setAttribute('position',new T.BufferAttribute(new Float32Array(b.p),3));ge.setAttribute('normal',new T.BufferAttribute(new Float32Array(b.n),3));ge.setAttribute('uv',new T.BufferAttribute(new Float32Array(b.u),2));ge.setIndex(new T.BufferAttribute(new Uint32Array(b.i),1));
  const m=new T.Mesh(ge,MT[k]);m.frustumCulled=false;m.receiveShadow=true;m.castShadow=false;m.renderOrder=2;grp.add(m)}
 grp.visible=false;sc.add(grp);return grp}
const ens=S=>{if(!G18.has(S)){try{G18.set(S,build(S))}catch(e){G18.set(S,null);console.warn('RTX shelter',e)}}};
const _a=arrive;arrive=function(d){_a(d);try{if(d>0&&GS.rtx&&cur)ens(cur)}catch(e){}};
const _g=gfx;gfx=function(dt,t){_g(dt,t);try{for(const S of SH){const g=G18.get(S);if(g)g.visible=!!GS.rtx&&zn===S.n}if(GS.rtx){const S=SH.find(q=>q.n===zn);if(S&&!G18.has(S))ens(S)}}catch(e){}};
}catch(e){console.warn('RTX shelter module',e)}})();

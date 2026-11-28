function shop(x,n,col,rn){const WC={'БТА':['#888','#e8c030','#335533','#ddd','#c33'],'LambARDd':['#556b2f','#3a4a2a','#888','#a07a20'],'Четверочка':['#d33','#fc3','#3a9','#963','#39f','#eee'],'Мебель':['#8a5a2a','#c89a5a','#5a3a1a','#d8c8a8','#3a5a8a']}[n],
 sg=new T.MeshPhongMaterial({color:0x9ec3d8,shininess:110,specular:0xffffff,transparent:true,opacity:.4}),wt2=winT(WC),fr=0xd8d2c4,aw=awn(col);
 wl(bx(14,6,8,col,x,3,16),rects);const i0=sc.children.length;
 bx(14.3,.9,8.3,0x77736a,x,.45,16);bx(14.9,.45,8.9,0x2a2824,x,6.2,16);[-6.8,6.8].forEach(q=>bx(.5,5.6,.5,fr,x+q,2.8,11.85));
 bx(9.4,1.9,.35,0x15130f,x,5.05,11.85);bx(8.8,1.5,.1,0,x,5.05,11.65,MB({map:tex(n,'#1c1a16','#ffcc00',704,128)}));
 [-4.2,4.2].forEach(s=>{const wx=x+s;bx(3.8,.22,.2,fr,wx,3.2,11.85);bx(4,.28,.32,fr,wx,.85,11.8);[-1.9,1.9].forEach(q=>bx(.2,2.4,.2,fr,wx+q,2,11.85));bx(3.4,2,.05,0,wx,2,11.93,MB({map:wt2}));bx(3.4,2,.04,0,wx,2,11.8,sg)});
 ac(bx(2.4,3,.2,0x2a1a10,x,1.5,11.9),'Войти в «'+n+'»',()=>tp(rn,Z[rn].cx,3.5,0));
 bx(1.7,1.3,.05,0,x,2.05,11.76,sg);bx(.07,.45,.07,0xd8d8d8,x+.9,1.45,11.72);[-1.3,1.3].forEach(q=>bx(.2,3.2,.3,fr,x+q,1.6,11.8));bx(2.8,.2,.3,fr,x,3.1,11.8);
 bx(.8,.26,.03,0,x-.55,1.05,11.77,MB({map:tex('ОТКРЫТО','#222','#6f6',256,80)}));
 const a=bx(13.6,.1,2,0,x,3.9,10.9,aw);a.rotation.x=-.28;bx(13.6,.38,.06,0,x,3.45,9.92,aw);
 bx(14.6,.1,3.2,0x8d8b86,x,.05,10.3);bx(2.2,.03,1,0x2a2a2a,x,.11,11.3);
 [-2.3,2.3].forEach(q=>{bx(.5,.55,.5,0x9a5a3a,x+q,.375,11.3);sp(.36,0x2f6a2a,x+q,1.05,11.3);sp(.24,0x3f7a34,x+q+.12,1.35,11.3);rects.push([x+q-.25,x+q+.25,11.05,11.55])});SHP.push({x,n,col,o:sc.children.slice(i0)})}
shop(0,'БТА',0x4a6a8a,'bta');shop(22,'LambARDd',0x7a4a6a,'lam');shop(-30,'Четверочка',0x3a7a3a,'chet');shop(46,'Мебель',0x8a5a2a,'meb');
/* ===== модели товаров ===== */
const fm=(c,s,o)=>new T.MeshPhongMaterial(Object.assign({color:c,shininess:s||40},o)),
pp=(g,ge,c,x,y,z,s,o)=>{const m=new T.Mesh(ge,fm(c,s,o));m.position.set(x,y,z);g.add(m);return m},
CY=(r,h,n)=>new T.CylinderGeometry(r,r,h,n||18),BX=(w,h,d)=>new T.BoxGeometry(w,h,d);
function bottle(c,lc,cc,op){const g=new T.Group(),o={transparent:true,opacity:op};pp(g,CY(.07,.28),c,0,.14,0,90,o);pp(g,new T.CylinderGeometry(.03,.07,.07,18),c,0,.315,0,90,o);pp(g,CY(.033,.045),cc,0,.375,0,50);pp(g,CY(.073,.12),lc,0,.13,0,30);return g}
const MD={
'Хлеб':()=>{const g=new T.Group(),b=pp(g,new T.SphereGeometry(1,16,10),0xc98a3c,0,.13,0,15);b.scale.set(.34,.16,.18);for(let i=-1;i<2;i++)pp(g,BX(.05,.012,.2),0xe8bd78,i*.12,.285,0,10).rotation.y=.5;return g},
'Колбаса':()=>{const g=new T.Group();pp(g,CY(.065,.5,16),0xa8352f,0,.07,0,50).rotation.z=Math.PI/2;for(const q of[-.12,.12])pp(g,CY(.067,.025,16),0xe8d8c0,q,.07,0,20).rotation.z=Math.PI/2;for(const q of[-.25,.25])pp(g,CY(.05,.015,16),0xeee0c8,q,.07,0,20).rotation.z=Math.PI/2;return g},
'Консервы':()=>{const g=new T.Group();pp(g,CY(.12,.2),0xb9bec2,0,.1,0,90);pp(g,CY(.123,.11),0xc83a2a,0,.1,0,20);pp(g,CY(.126,.018),0xd8dde0,0,.205,0,100);pp(g,CY(.126,.018),0xd8dde0,0,.009,0,100);pp(g,CY(.05,.012),0xe8c030,0,.21,0,80);return g},
'Шоколад':()=>{const g=new T.Group();g.rotation.x=-.5;pp(g,BX(.17,.045,.22),0xb8281c,-.1,.1,0,40);pp(g,BX(.17,.047,.05),0xe5b53a,-.1,.1,0,60);for(let i=0;i<3;i++)for(let j=0;j<2;j++)pp(g,BX(.065,.04,.1),0x4e2410,i*.075+.04,.1,-.055+j*.11,30);return g},
'Вода':()=>bottle(0xbfe4ff,0x2a7fd0,0xffffff,.65),'Лимонад':()=>bottle(0xe3ea4a,0x2a9a3a,0xd42a2a,.8),
'Молоко':()=>{const g=new T.Group();pp(g,BX(.16,.24,.16),0xf6f6f6,0,.12,0,30);pp(g,BX(.162,.09,.162),0x2a6ac0,0,.065,0,30);for(const q of[-1,1])pp(g,BX(.1,.012,.16),0xf6f6f6,q*.04,.26,0,30).rotation.z=-q*.75;pp(g,BX(.012,.04,.16),0xdddddd,0,.3,0,20);return g},
'Чипсы':()=>{const g=new T.Group();pp(g,BX(.26,.36,.06),0xd33a2a,0,.19,0,60);pp(g,BX(.27,.03,.075),0xa82a1c,0,.375,0,20);pp(g,BX(.27,.03,.075),0xa82a1c,0,.01,0,20);pp(g,BX(.17,.17,.01),0xffd23a,0,.2,.034,30);pp(g,new T.SphereGeometry(.05,10,8),0xd69a3a,0,.2,.04,30);return g},
'Гаечный ключ':()=>{const g=new T.Group(),t=tool('Гаечный ключ',0);t.position.y=.015;g.add(t);g.rotation.y=.5;return g},
'Фонарик':()=>{const g=new T.Group(),t=tool('Фонарик',0);t.position.y=.056;g.add(t);g.rotation.y=Math.PI/2;return g},
'Фильтр':()=>{const g=new T.Group();pp(g,CY(.085,.17,20),0x3d5a3a,0,.085,0,30);pp(g,CY(.088,.02,20),0x1a1a1a,0,.01,0,20);pp(g,CY(.074,.03,20),0x1a1a1a,0,.185,0,20);pp(g,CY(.03,.04,12),0xb0b4b8,0,.22,0,90);for(const y of[.05,.12])pp(g,CY(.0865,.012,20),0x24391f,0,y,0,20);return g},
'Аптечка':()=>{const g=new T.Group();pp(g,BX(.32,.2,.14),0xf2f2f2,0,.1,0,40);pp(g,BX(.15,.05,.012),0xcc2222,0,.1,.072,20);pp(g,BX(.05,.14,.012),0xcc2222,0,.1,.072,20);pp(g,BX(.12,.02,.03),0x444444,0,.21,0,30);pp(g,BX(.325,.02,.145),0xd8d8d8,0,.19,0,30);return g}};
/* RTX: у каждой еды рядом с обычной моделью появляется улучшенная (см. модуль «Еда и вода (RTX)») */
{const FXO={};window.FXR=[];['Хлеб','Колбаса','Консервы','Шоколад','Вода','Лимонад','Молоко','Чипсы'].forEach(n=>{FXO[n]=MD[n];MD[n]=()=>{const g=new T.Group(),a=FXO[n]();g.add(a);FXR.push({g,a,n,r:0,f:0});return g}})}
function itm(n,x,y,z,p){p=p||FP[n];const g=MD[n]();g.scale.setScalar(1.4);g.position.set(x,y,z);sc.add(g);const h=new T.Mesh(new T.BoxGeometry(.6,.6,.6),MB({}));h.visible=false;h.position.set(x,y+.3,z);sc.add(h);ac(h,n+' — '+p+' грн (тапни, чтобы купить)',()=>buy(n,p))}
/* ===== новые предметы и мебель ===== */
Object.assign(FE,{'Лом':'⛏️','Компас ГО':'🧭','Химсвет':'🟢','Налобник':'🪖','Молоток':'🔨'});
const UNI=['Гаечный ключ','Фонарик','Молоток','Лом','Компас ГО','Налобник'],NH=['Компас ГО','Налобник'];
Object.assign(MD,{
'Молоток':()=>{const g=new T.Group();pp(g,CY(.018,.32,10),0x8a5a2a,0,.03,0,20).rotation.z=Math.PI/2;pp(g,BX(.07,.1,.07),0x8a8a8e,.15,.05,0,90);return g},
'Лом':()=>{const g=new T.Group();pp(g,CY(.02,.7,10),0x2c2c30,0,.03,0,60).rotation.z=Math.PI/2;pp(g,CY(.022,.14,10),0xb02a1a,-.28,.03,0,40).rotation.z=Math.PI/2;pp(g,CY(.02,.16,10),0x2c2c30,.36,.08,0,60).rotation.z=.9;return g},
'Компас ГО':()=>{const g=new T.Group();pp(g,CY(.12,.04,24),0x4a5a3a,0,.02,0,60);pp(g,CY(.1,.02,24),0xeeeadb,0,.045,0,20);pp(g,BX(.02,.012,.15),0xcc2222,0,.06,0,20);return g},
'Химсвет':()=>{const g=new T.Group();pp(g,CY(.025,.22,12),0x66ff66,0,.03,0,30,{emissive:0x33cc33}).rotation.z=Math.PI/2;return g},
'Налобник':()=>{const g=new T.Group();pp(g,new T.TorusGeometry(.1,.014,8,20),0x222222,0,.02,0,30).rotation.x=Math.PI/2;pp(g,CY(.04,.05,12),0xffe070,0,.03,.1,30,{emissive:0x806010}).rotation.x=Math.PI/2;return g}});
const FUR={
'Диван':[350,'🛋️',b=>{b(2.1,.45,.9,0x6a3a5a,0,0,0);b(2.1,.55,.22,0x5a2f4c,0,.45,-.34);b(.2,.3,.9,0x5a2f4c,-1,.45,0);b(.2,.3,.9,0x5a2f4c,1,.45,0)}],
'Кресло':[180,'💺',b=>{b(.9,.4,.85,0x3a5a7a,0,0,0);b(.9,.6,.2,0x2f4c66,0,.4,-.32);b(.14,.28,.85,0x2f4c66,-.4,.4,0);b(.14,.28,.85,0x2f4c66,.4,.4,0)}],
'Стол':[150,'🍽️',b=>{b(1.4,.08,.8,0x7a5a3a,0,.72,0);for(const x of[-.6,.6])for(const z of[-.32,.32])b(.07,.72,.07,0x5a3a1e,x,0,z)}],
'Шкаф':[220,'🚪',b=>{b(1.2,2.1,.55,0x6a4a2a,0,0,0);b(.02,1.9,.02,0x2a1a0a,0,.1,.28);b(.05,.18,.04,0xd8c070,-.08,1,.29);b(.05,.18,.04,0xd8c070,.08,1,.29)}],
'Кровать':[300,'🛏️',b=>{b(1.5,.35,2.1,0x5a3a1e,0,0,0);b(1.4,.2,1.9,0xe8e0d0,0,.35,.05);b(1.4,.1,1,0x3a5a8a,0,.55,.45);b(.6,.12,.35,0xffffff,0,.55,-.8);b(1.5,.9,.1,0x4a2a14,0,0,-1.05)}],
'Аквариум':[600,'🐠',b=>{b(1.2,.7,.5,0x3a2a1a,0,0,0);b(1.1,.5,.45,0x66c8ff,0,.7,0,{transparent:true,opacity:.45});b(.12,.07,.04,0xff8a2a,.2,.85,0)}],
'Пианино':[1200,'🎹',b=>{b(1.5,1.1,.6,0x1a1a1e,0,0,0);b(1.4,.05,.4,0xf4f4ee,0,.7,.35);b(1.5,.06,.7,0x111114,0,1.1,.02)}],
'Лампа':[60,'💡',b=>{b(.3,.04,.3,0x333333,0,0,0);b(.04,1.4,.04,0x333333,0,0,0);b(.4,.3,.4,0xffe2a8,0,1.35,0,{emissive:0xaa8830})}],
'Ковёр':[80,'🟫',b=>{b(2.4,.03,1.6,0x8a2a2a,0,0,0);b(2,.035,1.2,0xc8a030,0,0,0)}],
'Холодильник':[450,'🧊',b=>{b(.8,1.9,.7,0xe8e8e8,0,0,0);b(.76,.02,.02,0x888888,0,1.1,.36);b(.04,.5,.04,0x888888,.3,1.25,.37);b(.04,.7,.04,0x888888,.3,.2,.37)}],
'Стул':[60,'🪑',b=>{b(.5,.06,.5,0x7a5a3a,0,.45,0);b(.5,.5,.06,0x6a4a2a,0,.5,-.22);[[-.2,-.2],[.2,-.2],[-.2,.2],[.2,.2]].forEach(([x,z])=>b(.05,.45,.05,0x5a3a1e,x,0,z))}],'Картина':[450,'🖼️',b=>{b(1.2,1.15,.08,0x5a3a1e,0,0,0);b(1.05,.95,.02,0xdddddd,0,.1,.05)}],'Золотой унитаз':[5000,'🚽',b=>{b(.45,.4,.55,0xffc820,0,0,0,{emissive:0x4a3300});b(.4,.5,.2,0xffc820,0,.4,-.3,{emissive:0x4a3300});b(.5,.05,.55,0xfff0a0,0,.4,.03)}]};
Object.keys(FUR).forEach(k=>FE[k]=FUR[k][1]);
const mkF=n=>{const g=new T.Group();FUR[n][2]((w,h,d,c,x,y,z,o)=>pp(g,BX(w,h,d),c,x,y+h/2,z,30,o));return g};
function buyF(n){const p=FUR[n][0];if(money<p)return msg('Не хватает денег: '+n+' — '+p+' грн');money-=p;inv.push(n);hud();msg('Куплено: '+n+'. Неси домой, бери молоток и ставь')}
function placeAt(n,x,z,A,st,q){const g=mkF(n);g.rotation.y=A;g.position.set(x,300,z);g.updateMatrixWorld(true);
 const bb=new T.Box3().setFromObject(g),c=bb.getCenter(new T.Vector3()),s=bb.getSize(new T.Vector3()),rg=n=='Ковёр'?0:[bb.min.x,bb.max.x,bb.min.z,bb.max.z];
 if(!q){if(rg&&P.x>rg[0]-.8&&P.x<rg[1]+.8&&P.z>rg[2]-.8&&P.z<rg[3]+.8)return msg('Слишком близко: отойди на шаг и бей снова'),0;if(rg&&rg[1]>98.4&&rg[0]<101.6&&rg[3]>2.4)return msg('Не загораживай дверь из квартиры'),0}
 sc.add(g);g.traverse(o=>o.castShadow=o.receiveShadow=true);if(rg)Z.ap.R.push(rg);const rec={n,x,z,a:A,st:st||[]};PL.push(rec);if(LOADIMG){rec.img=LOADIMG;setImg(g,LOADIMG)}
 const ht=new T.Mesh(new T.BoxGeometry(s.x,Math.max(s.y,.3),s.z),MB({}));ht.visible=false;ht.position.copy(c);sc.add(ht);
 ac(ht,n=='Верстак'?'Верстак (крафт; убрать: молоток + присесть)':n=='Холодильник'?'Холодильник (открыть; убрать: молоток + присесть)':(SEATS[n]?n+' (сесть/лечь; убрать молотком)':n=='Картина'?'Картина (тапни: загрузить .png/.jpg)':n+' (убрать молотком)'),()=>{if(n=='Верстак'&&!(hn=='Молоток'&&crouch))return craft();if(n=='Холодильник'&&!(hn=='Молоток'&&crouch))return fridge(rec.st);if(n=='Картина'&&hn!='Молоток')return pickImg(g,rec);if(SEATS[n]&&hn!='Молоток')return sitOn(ht,n);if(hn!='Молоток')return msg('Чтобы убрать, возьми молоток в руку');if(rec.st.length)return msg('Сначала вынь всё из холодильника');sc.remove(g,ht);acts.splice(acts.indexOf(ht),1);if(rg)Z.ap.R.splice(Z.ap.R.indexOf(rg),1);PL.splice(PL.indexOf(rec),1);inv.push(n);hud();msg('Убрано в рюкзак: '+n)});return 1}
function put(n){if(cond('Молоток')>2)return msg('Молоток сломан: почини в БТА');const A=Math.round(yaw/(Math.PI/2))*Math.PI/2;
 if(!placeAt(n,Math.max(71.6,Math.min(104.4,P.x-Math.sin(yaw)*2.2)),Math.max(-12.6,Math.min(3.6,P.z-Math.cos(yaw)*2.2)),A))return;inv.splice(inv.indexOf(n),1);wear('Молоток',.06);hand.rotation.x=-1.3;setTimeout(()=>hand.rotation.x=-.3,170);hud();msg('Бам-бам! Поставлено: '+n)}
function hamm(){if(zn!='ap')return msg('Мебель ставят молотком в своей квартире');const L=[...new Set(inv.filter(x=>FUR[x]))];if(!L.length)return msg('Нет мебели. Купи в магазине «Мебель» на улице');if(L.length==1)return put(L[0]);panel('Что поставить?',()=>[...new Set(inv.filter(x=>FUR[x]))].map(nm),x=>{put(x.n);$('px').click()})}
{const e=document.createElement('div');e.id='cp';e.innerHTML='<i id="ca" style="display:inline-block">⬆️</i> <b id="cd"></b>';document.body.append(e)}
function cmp(){const c=$('cp'),on=has('Компас ГО')&&zn=='out'&&!busy;c.style.display=on?'block':'none';if(!on)return;let b=1e9,s;for(const S of SH){const q=Math.hypot(S.x-P.x,S.z+4.2-P.z);if(q<b){b=q;s=S}}$('ca').style.transform='rotate('+(yaw-Math.atan2(P.x-s.x,P.z-s.z-4.2))+'rad)';$('cd').textContent=Math.round(b)+' м'}

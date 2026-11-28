/* ===== мини-сюжет «Позывной деда»: пролог → 3 записки в убежищах → эпилог с наградой ===== */
(()=>{
const N=3,REW=500,
 ST=window.STORY=Object.assign({intro:0,n:0,at:null,sh:[],done:0},(SV&&SV.story)||{}),
 ov=$('st'),kk=$('st-k'),bd=$('st-b'),bt=$('st-x'),SQ=$('sq');
if(!Array.isArray(ST.sh))ST.sh=[];

const PRO=[
 {k:'Пролог',p:['Наверху — автобус в 17:25, дождь и бабушки на лавках. Под городом — убежища: тёмные, заброшенные, забытые всеми.']},
 {k:'Пролог',p:['Твой дед Тимофей полжизни проработал радистом гражданской обороны. Три года назад он спустился в люк и не вернулся. Полиция только развела руками.']},
 {k:'Пролог',p:['Сегодня утром в почтовый ящик упал конверт без марки. Внутри — клочок бумаги и несколько слов дедовым почерком: «Внучок, ищи в люках. Т.»'],b:'Начать поиски'}
],
NOTES=[
 ['Внучок, если читаешь это — значит, всё-таки полез. Я так и знал.',
  'Нас было пятеро радистов гражданской обороны. У каждого — своё убежище и своя рация. Нам велели молчать, и мы молчали.',
  'Вторую записку ищи в другом люке. Вниз ходи с фонарём и держи фильтр под рукой.'],
 ['Три года назад Чопы заварили мой люк снаружи, пока я был внизу. Это не случайность.',
  'Кому-то выгодно, чтобы убежища стояли «закрытыми». Внизу склады: фильтры, аптечки, генераторы. И кто-то давно торгует ими втихаря.',
  'Я выбрался на технический этаж и жду. Последняя записка деда ждёт в новом убежище.'],
 ['Я жив, внучок. Живу в нижних галереях и каждую пятницу выхожу в эфир — тихо, чтобы Чопы не засекли.',
  'Бабушка с лавки, что вечно просит хлеб, — наша. Она носит мне еду. Помогай ей.',
  'Теперь ты наш радист. Я оставил для тебя тайник — пригодится. И не лезь к Чопам без лома.']
],
EPI=[
 {k:'Эпилог',p:['Ты сложил три записки в карман и поднялся к свету. Город шумел как прежде — но теперь ты знал: глубоко внизу кто-то ждёт, когда ты выйдешь в эфир.']},
 {k:'Эпилог',p:['Дед оставил тебе тайник — ты забрал его по пути домой.'],rw:['💰 +'+REW+' грн','🎒 Рюкзак диггера'],end:'Продолжение следует…',b:'Играть дальше'}
],
OBJ=['Спустись в убежище и найди записку деда','Найди следующую записку деда в другом убежище','Последняя записка деда ждёт в новом убежище'];

/* ---------- окно сюжета ---------- */
let sl=[],i=0,cb=null,opened=0,kd=0;
function render(){
 const s=sl[i],last=i==sl.length-1;let d=.1;
 kk.textContent=s.k;bd.textContent='';
 const add=(t,c)=>{const p=document.createElement('p');if(c)p.className=c;p.textContent=t;p.style.animationDelay=d+'s';d+=.7;bd.append(p)};
 (s.p||[]).forEach(t=>add(t));
 if(s.sig)add(s.sig,'sg');
 if(s.rw){const r=document.createElement('div');r.className='rw';r.style.animationDelay=d+'s';d+=.7;s.rw.forEach(t=>{const e=document.createElement('span');e.textContent=t;r.append(e)});bd.append(r)}
 if(s.end)add(s.end,'en');
 bt.textContent=s.b||(last?'Закрыть':'Далее');
 ov.scrollTop=0;const c=ov.firstElementChild;if(c)c.scrollTop=0}
function openOv(slides,mode,done){
 sl=slides;i=0;cb=done||null;opened=1;kd=0;busy=1;
 ov.className='ov'+(mode?' '+mode:'');ov.hidden=false;render();
 requestAnimationFrame(()=>requestAnimationFrame(()=>{if(opened)ov.classList.add('on')}))}
function next(){
 if(!opened)return;
 if(i<sl.length-1){i++;render();return}
 opened=0;ov.classList.remove('on');
 setTimeout(()=>{if(!opened)ov.hidden=true},520);
 if(!dead)busy=0;
 const f=cb;cb=null;if(f)f()}
bt.addEventListener('click',next);
const KS=['Enter',' ','e','E','Escape','p','P'];
addEventListener('keydown',e=>{if(!opened||!KS.includes(e.key))return;e.preventDefault();e.stopImmediatePropagation();kd=1},true);
addEventListener('keyup',e=>{if(!opened||!kd||!['Enter',' ','e','E','Escape'].includes(e.key))return;kd=0;next()});

/* ---------- цель на экране ---------- */
function objective(){
 SQ.textContent='';
 if(!started||!ST.intro||ST.done||ST.n>=N)return;
 const b=document.createElement('b'),s=document.createElement('span');
 b.textContent='Сюжет · дед';s.textContent=OBJ[ST.n]+' · '+ST.n+'/'+N;SQ.append(b,s);place()}
function place(){
 if(!SQ.firstChild)return;
 const q=$('q');SQ.style.top=q&&q.offsetHeight?'calc(var(--st) + '+(136+q.offsetHeight+8)+'px)':''}

/* ---------- записка в убежище ---------- */
function drop(S){
 if(!S.stn)return;
 S.stn.forEach(m=>{sc.remove(m);const a=acts.indexOf(m);if(a>=0)acts.splice(a,1);const j=S.objs.indexOf(m);if(j>=0)S.objs.splice(j,1)});
 S.stn=null}
function spawn(S){
 if(S.stn)return;
 const x=S.x+.45,z=S.z+.75,y=UY,
  base=bx(.56,.5,.46,0x4a3a2c,x,y+.25,z),
  paper=bx(.36,.03,.26,0,x,y+.52,z,MB({color:0xffe9b0})),
  halo=new T.Mesh(new T.PlaneGeometry(1.5,1.5),MB({color:0xffc860,transparent:true,opacity:.2,depthWrite:false})),
  hit=bx(.9,.8,.8,0,x,y+.4,z,MB({visible:false}));
 paper.rotation.y=.45;halo.rotation.x=-Math.PI/2;halo.position.set(x,y+.03,z);sc.add(halo);
 ac(hit,'Записка деда',()=>take(S));
 S.stn=[base,paper,halo,hit];S.objs.push(base,paper,halo,hit)}
function enter(S){
 if(!started||ST.done||ST.n>=N||ST.sh.includes(S.n))return;
 if(ST.at!==S.n){SH.forEach(drop);ST.at=S.n;save()}
 spawn(S);
 setTimeout(()=>{if(zn==S.n&&!busy&&S.stn)msg('Внизу, на ящике у лестницы, белеет листок. Загляни под ноги',5500)},3400)}
function take(S){
 if(busy||!S.stn)return;
 drop(S);
 const k=ST.n;ST.n++;ST.sh.push(S.n);ST.at=null;
 objective();save();
 openOv([{k:'Записка деда · '+(k+1)+'/'+N,p:NOTES[k],sig:'— Дед Тимофей',b:'Закрыть'}],'note',()=>{
  if(ST.n>=N)epilogue();
  else msg('Записка спрятана в карман. Ищи следующую в другом убежище',5000)})}
function epilogue(){
 if(ST.done)return;
 ST.done=1;money+=REW;bag={l:3,c:0};hud();save();objective();
 openOv(EPI,'',null)}

const _ar=arrive;
arrive=function(d){const r=_ar.apply(this,arguments);try{if(d>0&&cur)enter(cur)}catch(e){console.warn('story',e)}return r};

/* ---------- запуск (вызывается из begin() или сразу, если игра уже стартовала) ---------- */
let ran=0;
window.STORYGO=function(){
 if(ran)return;ran=1;
 if(!ST.intro||(ST.n>=N&&!ST.done))busy=1;
 const go=()=>{
  if(!ST.intro){ST.intro=1;save();openOv(PRO,'',()=>{objective();msg('Задание: найди записки деда в убежищах',5500)})}
  else if(ST.n>=N&&!ST.done)epilogue();
  objective()};
 const w=()=>$('ld')?setTimeout(w,250):go();
 w();setInterval(place,500)};
if(started)STORYGO();
})();

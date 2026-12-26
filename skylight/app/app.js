'use strict';
const $=id=>document.getElementById(id), all=q=>[...document.querySelectorAll(q)];
const txt=(id,t)=>$(id).textContent=t, show=(id,yes)=>$(id).hidden=!yes;
const labels=['Keine Angabe','Refresh','Energize','Focus','Relax','Rest','Tagesplan fortsetzen'];
const sceneKeys=[0,5,4,1,2,3,2,1,4,5,0];
const stages=['Pause','Rest ↑','Relax','Refresh','Energize','Focus','Energize','Refresh','Relax','Rest ↓','Licht aus'];
const descriptions=['','Aufdimmen','Relax','Refresh','Energize','Focus','Energize','Refresh','Relax','Abdimmen','Licht aus'];
const total=q=>q.reduce((a,b)=>a+b,0);
function offsets(q){
 const [a,b,c,d]=q.map(x=>x*15),list=[0];
 for(const span of [30,a,b,c,2*d,c,b,a,30])list.push(list.at(-1)+span);
 return list;
}
function spanText(m){
 return !m?'0 min':m<60?m+' min':m%60?Math.floor(m/60)+' h '+m%60: m/60+' h';
}
// Keep the two halves identical. See day::Profile::adjust on the touchscreen.
function adjust(profile,index,delta){
 const q=profile.slice();
 if(index<0){
  if(total(q)+delta<4||total(q)+delta>44)return null;
  let j=3;
  if(delta<0&&q[j]===1)for(let i=2;i>=0;i--)if(q[i]>q[j])j=i;
  q[j]+=delta;return q;
 }
 if(q[index]+delta<1)return null;
 const first=(q[index]-(delta<0))%2?1:-1;
 for(let d=1;d<=3;d++)for(const side of [first,-first]){
  const j=index+d*side;
  if(j>=0&&j<4&&q[j]-delta>=1){q[index]+=delta;q[j]-=delta;return q}
 }
 return null;
}
const tones=['#a3b1c7','#00a2af','#347ff1','#eaa123','#e87a48','#8c73d8','#466baf'];
const icons={
 pen:'M13.5 6.5l4 4M4 20l4.5-1L20 7.5a2.83 2.83 0 0 0-4-4L4.5 15Z',
 power:'M12 2v10M6.5 5.5a9 9 0 1 0 11 0',
 refresh:'M2 18h20M6 22h12M6 14a6 6 0 0 1 12 0M12 2v2M4 5l1.5 1.5M20 5l-1.5 1.5M1 13h1.5M21.5 13H23',
 bolt:'M13.6 2 4 14h7l-.6 8L20 9.8h-7Z',
 focus:'M12 1v5M12 18v5M1 12h5M18 12h5M21 12a9 9 0 1 1-18 0 9 9 0 1 1 18 0M13.8 12a1.8 1.8 0 1 1-3.6 0 1.8 1.8 0 1 1 3.6 0',
 sofa:'M4.5 10V8Q4.5 5 8 5h8q3.5 0 3.5 3v2M5 18v2M19 18v2M2 12a2.3 2.3 0 0 1 4.6 0v2h10.8v-2a2.3 2.3 0 0 1 4.6 0v4q0 2-2 2H4q-2 0-2-2Z',
 moon:'M21 14a9.5 9.5 0 1 1-11-11 9.4 9.4 0 0 0 11 11ZM15 3h4l-4 5h4',
 resume:'M6 4v5H1M5.5 8a8 8 0 1 1-.8 7M12 7v5l3 2',
 house:'M3 10.4 12 3l9 7.4V20a1 1 0 0 1-1 1h-5v-7H9v7H4a1 1 0 0 1-1-1Z',
 minus:'M5 12h14',plus:'M5 12h14M12 5v14',
 sun:'M17 12a5 5 0 1 1-10 0 5 5 0 1 1 10 0M12 1v2M12 21v2M1 12h2M21 12h2M4 4l1.6 1.6M18.4 18.4 20 20M4 20l1.6-1.6M18.4 5.6 20 4',
 dawn:'M2 18h20M4 22h16M6 15a6 6 0 0 1 12 0M12 2v4M9 5l3-3 3 3M4 8l1 1M20 8l-1 1M2 14h1M21 14h1',
 night:'M21 14a9.5 9.5 0 1 1-11-11 9.4 9.4 0 0 0 11 11ZM17 2v6M14 5h6M21 9v2M20 10h2',
 bulb:'M9 17c0-3-4-4-4-9a7 7 0 0 1 14 0c0 5-4 6-4 9ZM9 20h6M11 23h2M12 16v-5l-2-2M12 11l2-2',
 calendar:'M5 4h14q2 0 2 2v13q0 2-2 2H5q-2 0-2-2V6q0-2 2-2ZM7 2v5M17 2v5M3 10h18M7 14h1M12 14h1M16 14h1M7 17h1M12 17h1',
 settings:'M19.73 14.44L19.18 15.74L20.32 18.16L18.16 20.32L15.74 19.18L14.44 19.73L13.53 22.24L10.47 22.24L9.56 19.73L8.26 19.18L5.84 20.32L3.68 18.16L4.82 15.74L4.27 14.44L1.76 13.53L1.76 10.47L4.27 9.56L4.82 8.26L3.68 5.84L5.84 3.68L8.26 4.82L9.56 4.27L10.47 1.76L13.53 1.76L14.44 4.27L15.74 4.82L18.16 3.68L20.32 5.84L19.18 8.26L19.73 9.56L22.24 10.47L22.24 13.53ZM15.25 12a3.25 3.25 0 1 1-6.5 0 3.25 3.25 0 1 1 6.5 0Z',
 chevron:'m9 5 7 7-7 7'
};
function icon(name){return '<svg class="ic" viewBox="0 0 24 24" aria-hidden="true"><path d="'+icons[name]+'"/></svg>'}
all('[data-icon]').forEach(n=>n.innerHTML=icon(n.dataset.icon));
['refresh','bolt','focus','sofa','moon','resume'].forEach((name,i)=>{
 const k=i+1;
 $('scenes').insertAdjacentHTML('beforeend','<button class="cell" data-key="'+k+'" style="--tone:'+tones[k]+'"><span class="swatch">'+icon(name)+'</span>'+(k===6?'<span>Tagesplan<br>fortsetzen</span>':labels[k])+'</button>');
});
const fmt=m=>m<0?'–:–':[Math.floor(m/60)%24,m%60].map(v=>String(v).padStart(2,'0')).join(':');
const settings=s=>({start:s.start,enabled:s.enabled,profile:s.profile.slice()});
const pack=s=>String(s.start).padStart(4,'0')+' '+s.enabled+s.profile.map(v=>String(v).padStart(2,'0')).join('');
const memory={read(k){try{return localStorage.getItem('sky.'+k)}catch{return null}},write(k,v){try{if(v)localStorage.setItem('sky.'+k,v);else localStorage.removeItem('sky.'+k);return true}catch{return false}}};
const system=matchMedia('(prefers-color-scheme: dark)');
function theme(choice){
 const dark=choice==='dark'||(choice==='auto'&&system.matches);
 document.documentElement.classList.toggle('dark',dark);
 document.querySelector('meta[name="theme-color"]').content=dark?'#0c1321':'#f4f6fa';
 all('[data-theme]').forEach(b=>b.setAttribute('aria-pressed',b.dataset.theme===choice));
}
theme(memory.read('theme')||'auto');
system.onchange=()=>theme(memory.read('theme')||'auto');
all('[data-theme]').forEach(b=>b.onclick=()=>{memory.write('theme',b.dataset.theme);theme(b.dataset.theme)});
/*DEMO*/
let seed=179;
function random(){seed=(seed*16807)%2147483647;return seed/2147483647}
function landscape(){
 let stars='',rays='',forest='',pines='';
 for(let i=0;i<65;i++)stars+='<circle cx="'+(random()*720|0)+'" cy="'+(random()*195|0)+'" r="'+(1+random()).toFixed(1)+'" opacity="'+random().toFixed(1)+'"/>';
 for(let i=0;i<60;i++){
  const w=4+random()*(46-i*.41);
  rays+='<rect x="'+(483-w/2+(random()-.5)*(40+i)|0)+'" y="'+(287+i*1.97|0)+'" width="'+(w|0)+'" height="2" rx="1" opacity="'+(.17+random()*.63).toFixed(2)+'"/>';
 }
 for(let i=0;i<155;i++){
  const x=560+random()*168;
  forest+='<use href="#tree" transform="translate('+Math.round(x)+' '+Math.round(294-(x-562)*.38)+') scale('+(.06+random()*.2).toFixed(2)+')"/>';
 }
 for(let i=0;i<105;i++){
  const x=486+random()*260;
  pines+='<use href="#tree" transform="translate('+Math.round(x)+' '+Math.round(399-(x-486)*.46)+') scale('+(.13+random()*(x-460)/235).toFixed(2)+')"/>';
 }
 $('stars').innerHTML=stars;$('reflection').innerHTML=rays;$('forest').innerHTML=forest;$('pines').innerHTML=pines;
}
landscape();
const palettes=[
 ['#12203b','#455688','#8f89af','#686b9a','#495d8a','#26395c',109],
 ['#449cde','#90d6f5','#fff1c1','#9aafce','#678dad','#325580',125],
 ['#2364c5','#52bcf1','#dff5ff','#87b9df','#457fb6','#1c4779',96],
 ['#4b90d3','#a4d6f6','#ffeba6','#92abc5','#6886aa','#28486c',109],
 ['#8893ce','#ffad88','#ffe4a6','#dc9a97','#986e8f','#554b7b',158],
 ['#3b397a','#a168ab','#ffb18e','#b7799f','#8364a2','#3a3b70',202],
 ['#6183d4','#b9d9ee','#ffd590','#ab98bc','#7083ba','#374c84',119]
];
let palette=-1;
function paint(k){
 if(k===palette)return;
 palette=k;
 ['top','mid','horizon','far','peak','near'].forEach((name,i)=>$('hero').style.setProperty('--'+name,palettes[k][i]));
 $('sun').setAttribute('transform','translate(483 '+palettes[k][6]+')'+(k===0?' scale(.54)':''));
 $('stars').style.opacity=k===0?1:k===5?.55:0;
 $('reflection').style.opacity=k===0?.28:.89;
}
let current=null, draft, baseline, dirty=false, good=false, busy=false, tab='light', wait=0;
let generation=0,pending=null,toastTimer;
function toast(text,ms=3000){
 clearTimeout(toastTimer);txt('toast',text);show('toast',true);toastTimer=setTimeout(()=>show('toast',false),ms);
}
function navigate(name){
 if(!$('app').hidden){
  tab=name;
  all('.page').forEach(n=>n.hidden=n.id!==tab);
  all('[data-tab]').forEach(b=>b.dataset.tab===tab?b.setAttribute('aria-current','page'):b.removeAttribute('aria-current'));
  window.scrollTo(0,0);
 }
}
all('[data-tab]').forEach(b=>b.onclick=()=>navigate(b.dataset.tab));
$('connection').onclick=()=>navigate('device');
$('mini').onclick=()=>navigate('plan');
function connection(ok){
 good=ok;
 txt('network',demo?'Demo':ok?'Verbunden':'Offline');
 $('connection').className='badge '+(demo?'sim':ok?'live':'');
 show('offline',!ok);
 if(!ok){txt('clock','');show('nowLine',false);txt('source','Letzter Stand');txt('next','Verbindung prüfen');txt('powerStatus','Offline')}
 controls();
}
/*STATUS_TEST*/
function controls(){
 const locked=!good||busy||!current?.linked;
 all('[data-key],[data-routine]').forEach(b=>b.disabled=locked);
 for(const id of ['readTest','againTest','clearTest'])$(id).disabled=locked||!current?.test||current.test.index>=0||!!current.bed||!!current.pending;
 document.querySelector('[data-key="6"]').disabled=locked||!current?.resume;
 $('power').disabled=locked||current?.power<0||!!wait;
 $('curveSave').disabled=$('save').disabled=locked||!dirty||!current?.storage||pack(baseline)!==pack(current);
}
function bands(id,ends,s){
 const list=offsets(s.profile);
 $(id).innerHTML=list.slice(1).map((off,i)=>'<span style="flex:'+(off-list[i])+';background:'+tones[sceneKeys[i+1]]+'"></span>').join('');
 $(ends).innerHTML=[0,list[9]/2,list[9]].map(d=>'<span>'+fmt(s.start+d)+'</span>').join('');
}
function timeline(s){
 // The active elapsed time keeps the pointer consistent across a clock change.
 const running=s.kind&&s.stage>0&&s.stage<10;
 const position=running?s.age/60:(s.clock-s.start+1440)%1440;
 const start=running&&s.clock>=0?(s.clock-Math.floor(position)+1440)%1440:s.start;
 const list=offsets(running?s.active:s.profile);
 const length=s.clock>=0&&position>list[9]?1440:list[9];
 if(length===1440)list.push(length);
 $('miniStrip').innerHTML=list.slice(1).map((d,i)=>'<span style="flex:'+(d-list[i])+';background:'+(i===9?'#54617b':tones[sceneKeys[i+1]])+'"></span>').join('');
 show('nowLine',s.clock>=0);
 $('nowLine').style.left=Math.min(100,Math.max(0,position/length*100))+'%';
 txt('trackStart',fmt(start));txt('trackEnd',fmt(start+length));
 $('mini').setAttribute('aria-label','Tagesplan öffnen. '+(s.clock>=0?'Jetzt '+fmt(s.clock)+' Uhr. ':'Uhrzeit fehlt. ')+change(s));
}
function repeatStatus(s){
 if(!s.enabled)return 'Täglicher Start aus';
 if(s.clock<0)return 'Wartet auf die Uhrzeit';
 if(s.next>=0)return 'Start '+(s.tomorrow?'morgen':'heute')+' um '+fmt(s.next);
 return 'Täglich um '+fmt(s.start);
}
function change(s){
 if(s.bed)return 'Prüft, ob das Licht an ist …';
 if(s.stage===10)return 'Licht wird ausgeschaltet';
 if(s.stage>0){
  const following=s.stage+1;
  const name=following===9?'Rest · Abdimmen':descriptions[following];
  const left=Math.ceil((offsets(s.active)[s.stage]*60-s.age)/60);
  return (s.change>=0?fmt(s.change)+' Uhr':'In '+Math.max(1,left)+' min')+' · '+name;
 }
 if(s.kind)return s.clock<0?'Wartet auf die Uhrzeit':'Wartet auf den Start';
 return repeatStatus(s);
}
function planState(s){
 return s.bed?'Lichtstatus prüfen':s.stage===10?'Ausschalten':s.kind===3?'Zu Bett gehen':s.kind===2?'Aufstehen':s.kind===1?'Tagesplan aktiv':s.enabled?'Tagesplan wartet':'Tagesplan aus';
}
function render(s){
 const first=!current;
 current=s;
 if(!dirty){draft=settings(s);baseline=settings(s);if(!$('editor').hidden)savedCurve=draft.profile.slice()}
 if(first){show('retry',false);show('app',true);document.querySelector('nav').hidden=false;navigate(tab)}
 if(wait&&(s.power===wait.value||Date.now()>wait.until))wait=0;
 connection(true);
 txt('clock',s.clock>=0?fmt(s.clock):'–:–');
 const warning=!s.linked?'Keine Funkverbindung eingerichtet.':!s.storage?'Speicherfehler auf dem ESP32. Einstellungen prüfen.':s.clock<0?'Die Uhrzeit fehlt. Der tägliche Start wartet auf die Zeitsynchronisation.':'';
 txt('warning',warning);show('warning',!!warning);
 const power=s.power===1,off=s.power===0;
 paint(off&&!s.kind?0:s.mode||sceneKeys[s.stage]||6);
 txt('powerStatus',wait?'Schaltet …':power?'Licht an':off?'Licht aus':'Status offen');
 $('power').classList.toggle('on',power);
 $('power').setAttribute('aria-label',power?'Licht ausschalten':'Licht einschalten');
 $('power').setAttribute('aria-pressed',String(power));
 document.querySelector('.powerLabel').classList.toggle('on',power);
 show('unknown',s.power===-1);
 const running=s.stage>0&&s.stage<10, held=!!s.hold&&running,manual=!!s.mode&&!s.kind&&!off;
 const source=held?'Manuell · Plan pausiert':s.bed?'Zu Bett gehen':running?planState(s):manual?'Zuletzt gesendet':planState(s);
 const heroTitle=held?(s.mode?labels[s.mode]:'Manuell'):running?labels[sceneKeys[s.stage]]:s.stage===10?'Licht aus':off?'Licht aus':s.mode?labels[s.mode]:power?'Licht an':'Skylight';
 $('source').innerHTML=icon(running&&!held?'calendar':held||manual?'bulb':'calendar')+source;
 txt('scene',heroTitle);$('scene').classList.toggle('long',heroTitle.length>9);
 txt('next',change(s));
 txt('selected',s.mode?'Zuletzt · '+labels[s.mode]:'');
 all('.cell').forEach(b=>b.setAttribute('aria-pressed',!off&&+b.dataset.key===s.mode));
 timeline(s);
 txt('hint',held?'Manuell geändert. Mit «Tagesplan fortsetzen» kehrst du sofort zu '+stages[s.stage]+' zurück. Sonst läuft der Plan beim nächsten Wechsel weiter.':s.bed?'Zum Abdimmen muss das Licht eingeschaltet sein.':running?'Manuelle Änderungen gelten bis zum nächsten Wechsel. Ausschalten beendet den aktuellen Durchlauf.':s.resume?'Mit «Tagesplan fortsetzen» kannst du jetzt in die aktuelle Phase einsteigen.':s.enabled?repeatStatus(s)+'.':'Unter «Tagesplan» kannst du eine Automation starten.');
 renderPlan();
 renderTest(s.test);
 const facts=[['Firmware','0.5'],['WLAN',s.signal?s.signal+' dBm':'Verbunden'],['Bluetooth',!s.linked?'Nicht gekoppelt':s.power<0?'Keine Antwort':'Leuchte antwortet'],['Letzte Antwort',s.last<0?'Noch keine':s.last<60?'Vor '+s.last+' s':'Vor '+Math.floor(s.last/60)+' min'],['Zeitquelle',['Warte auf Uhrzeit','USB','Netzwerk (NTP)'][s.sync]],['Uhrzeit am ESP32',s.clock<0?'Fehlt':fmt(s.clock)+' · Schweiz'],['Apple Home',['Nicht eingerichtet','Verbindet …','Kopplung offen','Gekoppelt'][s.home]],['Lichtstatus',power?'An':off?'Aus':'Keine Rückmeldung'],['Letzte Szene',s.mode?labels[s.mode]:'–'],['Tagesablauf',planState(s)],['Planphase',s.stage?stages[s.stage]:'Keine'],['Manuell geändert',s.hold?'Ja':'Nein'],['Als Nächstes',change(s)]];
 $('facts').innerHTML=facts.map(([l,v])=>'<div class="fact"><dt>'+l+'</dt><dd>'+v+'</dd></div>').join('');
}
function renderPlan(){
 const s=draft;
 dirty=pack(s)!==pack(baseline);
 const conflict=pack(baseline)!==pack(current);
 const matches=!dirty&&current.kind===1&&String(s.profile)===String(current.active)&&(current.clock<0||fmt(current.start+Math.floor(current.age/60))===fmt(current.clock)||fmt(current.start+Math.ceil(current.age/60))===fmt(current.clock));
 show('reset',dirty||conflict);
 $('daily').setAttribute('aria-checked',!!s.enabled);
 const [hh,mm]=fmt(s.start).split(':');
 $('time').innerHTML='<span>'+hh+'</span><span>:</span><span>'+mm+'</span>';
 const list=offsets(s.profile);
 txt('duration',spanText(list[9]-60)+' hell');
 txt('wakeDuration',spanText(total(current.profile)*30+60));
 all('[data-part]').forEach(row=>{
  const i=+row.dataset.part;
  row.querySelector('output').textContent=spanText(i<0?list[9]-60:s.profile[i]*(i===3?30:15));
  row.querySelectorAll('button').forEach(b=>b.disabled=!adjust(s.profile,i,+b.dataset.adjust));
 });
 txt('saveNote',conflict?'Am Gerät geändert. Tippe auf «Zurücksetzen», um den neuen Plan zu laden.':dirty?'Noch nicht gespeichert':repeatStatus(current));
 txt('save',dirty?'Tagesplan speichern':'Gespeichert');
 txt('curveNote',conflict?$('saveNote').textContent:current.kind?'Änderungen gelten ab dem nächsten Start.':$('saveNote').textContent);
 const planText='Hell von '+fmt(s.start+30)+' bis '+fmt(s.start+list[8])+' Uhr. Aus um '+fmt(s.start+list[9])+' Uhr.';
 txt('planHint',planText+' '+(!s.enabled&&current.enabled?'Ausschalten der Wiederholung stoppt den aktuellen Ablauf.':current.kind?'Eine neue Aufteilung gilt ab dem nächsten Start. '+change(current)+'.':'Eine bereits vergangene Startzeit gilt ab morgen.'));
 bands('strip','fullTimes',s);
 $('rows').innerHTML=list.map((d,i)=>{
  const duration=list[i+1]-d,on=matches&&i+1===current.stage;
  const label=i===0?'Rest · Morgen':i===8?'Rest · Abend':stages[i+1];
  return '<li'+(on?' class="current"':'')+'><time>'+fmt(s.start+d)+'</time><i style="background:'+tones[sceneKeys[i+1]]+'"></i><b>'+label+'</b><small>'+(on?'Jetzt':i===9?'Ende':spanText(duration))+'</small></li>';
 }).join('');
 controls();
}
$('daily').onclick=()=>{if(busy)return;draft.enabled=1-draft.enabled;renderPlan()};
all('[data-step]').forEach(b=>b.onclick=()=>{if(busy)return;draft.start=(draft.start+Number(b.dataset.step)+1440)%1440;renderPlan()});
let savedCurve;
function editCurve(open){
 show('editor',open);
 $('editCurve').setAttribute('aria-expanded',String(open));
 if(open)savedCurve=draft.profile.slice();
}
$('editCurve').onclick=()=>{if(!busy)editCurve($('editor').hidden)};
$('undoCurve').onclick=()=>{if(busy)return;draft.profile=savedCurve;editCurve(false);renderPlan()};
$('curveSave').onclick=()=>$('save').click();
all('[data-adjust]').forEach(b=>b.onclick=()=>{
 if(busy)return;
 const updated=adjust(draft.profile,+b.closest('[data-part]').dataset.part,+b.dataset.adjust);
 if(updated){draft.profile=updated;renderPlan()}
});
$('reset').onclick=()=>{editCurve(false);draft=settings(current);baseline=settings(current);renderPlan()};
function ask(title,text,confirm,callback){
 txt('confirmTitle',title);txt('explain',text);txt('accept',confirm);
 const dialog=$('confirm');
 if(!dialog.showModal){if(window.confirm(text))callback();return}
 $('accept').onclick=()=>{dialog.close();callback()};
 $('cancel').onclick=()=>dialog.close();
 dialog.showModal();
}
async function api(path,body,controller){
 const t=setTimeout(()=>controller.abort(),5400);
 try{
   const r=await fetch('/api/'+path,{method:path==='status'?'GET':'POST',cache:'no-store',redirect:'error',
     signal:controller.signal,credentials:'omit',headers:{'X-Skylight':'web'},body});
   if(!r.ok)throw {status:r.status};
   return await r.json();
 }finally{clearTimeout(t)}
}
let timer;
function refreshSoon(ms=5000){
 clearTimeout(timer);
 if(!demo&&!document.hidden)timer=setTimeout(()=>sync(),ms);
}
async function sync(command='',success=''){
 if(busy)return;
 if(command&&(!good||!current))return;
 clearTimeout(timer);
 const turn=++generation;
 if(pending)pending.abort();
 const controller=pending=new AbortController();
 if(command){busy=true;controls()}
 let fast=!!command;
 try{
  const s=demo?demo.action(command):await api(command?'control':'status',command||undefined,controller);
  if(turn!==generation)return;
  if(command.startsWith('D ')){dirty=false;editCurve(false)}
  if(command==='K 10'||command==='K 9')wait={value:command==='K 10'?1:0,until:Date.now()+8500};
  render(s);
  if(success)toast(success);
  if(wait||s.bed||s.pending||s.test?.index>=0)fast=true;
 }catch(e){
  if(turn!==generation)return;
  if(e.status===409){toast(command==='K 6'?'Gerade ist keine Planphase verfügbar.':'Tagesplan am Gerät geändert. Bitte neu laden.');fast=true}
  else if(e.status===429)toast('Warte einen Moment. Der ESP32 sendet noch.');
  else if(e.status===507)toast('Fehler beim Speichern. Bitte am ESP32 prüfen.',5500);
  else{
    if(current){connection(false);if(command)toast('Keine Bestätigung. Prüfe zuerst den Gerätestatus.')}
    else{show('retry',true);txt('network','Offline')}
  }
 }finally{
  if(turn===generation){pending=null;busy=false;controls();refreshSoon(fast?950:good?5000:7000)}
 }
}
function key(k){
 if(k===6){sync('K 6','Tagesplan wird fortgesetzt');return}
 sync('K '+k,k===7?'Dunkler angefordert':k===8?'Heller angefordert':k===9?'Ausschalten angefordert':k===10?'Einschalten angefordert':labels[k]+' angefordert');
}
all('[data-key]').forEach(b=>b.onclick=()=>key(Number(b.dataset.key)));
$('power').onclick=()=>key(current.power?9:10);
all('[data-routine]').forEach(b=>b.onclick=()=>{
 const rise=b.dataset.routine==='11';
 ask(rise?'Jetzt aufstehen?':'Jetzt zu Bett gehen?',(rise?'Der gespeicherte Ablauf beginnt jetzt mit Rest. Dauer '+spanText(total(current.profile)*30+60)+'.':'Bei eingeschaltetem Licht beginnt ein 30-minütiges Abdimmen bis zum Ausschalten.')+' Ein laufender Tagesablauf wird ersetzt. Die tägliche Startzeit bleibt erhalten.','Jetzt starten',()=>sync('K '+b.dataset.routine,rise?'Aufstehen gestartet':'Abendautomation angefordert'));
});
$('save').onclick=()=>{
 const send=()=>sync('D '+pack(draft)+' '+pack(baseline),demo?'Im Beispiel gespeichert':'Auf dem ESP32 gespeichert');
 if(!draft.enabled&&current.enabled&&current.kind)ask('Tagesablauf stoppen?','Der aktuelle Ablauf endet. Die tägliche Wiederholung wird ausgeschaltet.','Speichern',send);
 else send();
};
$('reload').onclick=()=>sync('','Status aktualisiert');
$('offline').onclick=()=>sync();
$('retry').onclick=()=>sync();
if(demo){
 show('demoBox',true);show('privacy',false);
 txt('location','Vorschau · ohne Verbindung');txt('installTitle','Nach dem Firmware-Update');
 $('startOver').onclick=()=>{demo.reset();dirty=false;sync();navigate('light')};
 $('jump').onclick=()=>{demo.jump();sync();navigate('light')};
 $('waitExample').onclick=()=>{demo.wait();dirty=false;sync();navigate('light')};
 sync();
}else{
 txt('location',location.host);
 sync();
 document.addEventListener('visibilitychange',()=>{if(document.hidden)clearTimeout(timer);else sync()});
 window.addEventListener('pageshow',e=>{if(e.persisted)sync()});
 window.addEventListener('online',()=>sync());
}

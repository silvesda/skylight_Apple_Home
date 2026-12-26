// The three headings are prompts for the person operating the remote.
// Never promote an unverified field to an actual scene or a brightness slider.
const prompts=[
 'Wähle «Refresh» auf der Philips-Fernbedienung. Warte 5 Sekunden, bis das Licht stabil ist. Tippe dann auf «Jetzt abfragen».',
 'Drücke einmal «dim down» auf der Fernbedienung. Warte 5 Sekunden und frage dann erneut ab.',
 'Wähle «Rest» auf der Fernbedienung. Warte 5 Sekunden und frage ein letztes Mal ab.'
];
function finding(rows){
 const last=rows.at(-1);
 if(!last)return '';
 const notes=[];
 if(last.slice(1,7).every(x=>x<0))return 'Keine Antwort. Prüfe, ob die Leuchte Strom hat, und wiederhole den letzten Schritt mit unverändertem Licht.';
 if(last[1]===0)notes.push('Die Leuchte meldet «Aus». Prüfe das Licht und wiederhole den Schritt.');
 if(last[7])notes.push('Ein Übergang wurde gemeldet. Falls sich das Licht noch änderte, wiederhole die Abfrage bei stabilem Licht.');
 if(rows.length===3){
   const [a,b,c]=rows;
   if(rows.some(r=>r[1]!==1))notes.push('Bei mindestens einer Abfrage fehlte ein bestätigtes «An».');
   else{
     if(a[6]>=0&&a[6]===c[6])notes.push('Refresh und Rest melden die gleiche Szenennummer.');
     if(a[6]>=0&&c[6]>=0&&a[6]!==c[6])notes.push('Die Szenennummer wechselt. Die Zuordnung zu Philips-Szenen ist noch offen.');
     if(a[4]>0&&c[4]>0)notes.push(a[4]===c[4]?'Der CTL-Farbwert bleibt gleich.':'Der CTL-Farbwert verändert sich.');
     if(a[2]>=0&&b[2]>=0&&c[2]>=0){
       if(a[2]!==b[2]&&c[2]===b[2])notes.push('Der Dimmwert bleibt nach dem Wechsel auf Rest stehen. Das passt zu einem Zähler.');
       else if(a[2]===b[2])notes.push('Der Helligkeitswert reagiert nicht auf den Dimmschritt.');
       else notes.push('Der Dimmwert hat sich verändert. Daraus lässt sich noch keine zuverlässige Prozentangabe ableiten.');
     }
   }
   if(rows.some(r=>r.slice(2,7).includes(-1)))notes.push('Einige Antworten fehlen. Das kann auch am Funkempfang liegen.');
 }
 return notes.join(' ');
}
function renderTest(t){
 show('test',!!t&&!demo);
 if(!t||demo)return;
 const rows=t.rows,n=rows.length,active=t.index>=0,i=active?t.index:n;
 const names=['Refresh','Dim −','Rest'];
 txt('testStep',active?'Abfrage '+t.step+' von 5':n===3?'Abgeschlossen':'Schritt '+(n+1)+' von 3');
 all('.trialSteps span').forEach((b,k)=>b.className=k===i?'here':k<i?'done':'');
 const guide=active?'Der ESP32 fragt die Leuchte ab. Lass das Licht bis zu 27 Sekunden unverändert.':
   n===3?'Vergleiche die drei Momentaufnahmen. Die Spalten zeigen deine Tastenwahl. Die Leuchte hat die Szenennamen nicht bestätigt.':prompts[n];
 txt('testGuide',(t.interrupted?'Abfrage unterbrochen. Bisherige Ergebnisse bleiben erhalten. ':'')+guide);
 show('readTest',active||n<3);
 txt('readTest',active?'Lese Antworten …':'Jetzt abfragen');
 show('testData',n>0);
 if(!n)return;
 txt('againTest',names[n-1]+' neu lesen');
 const keys=['Uhrzeit','Licht','Helligkeit','CTL-Helligkeit','CTL-Farbe · K','Farbe · K','Szene'];
 const format=(k,v)=>v<0?'–':k===0?fmt(v):k===1?(v?'An':'Aus'):String(v);
 $('testRows').innerHTML=keys.map((name,k)=>'<tr><th scope="row">'+name+'</th>'+names.map((_,j)=>{
   const v=rows[j]?.[k],old=rows[j-1]?.[k];
   const diff=k>0&&old>=0&&v>=0&&old!==v;
   return '<td'+(diff?' class="diff"':'')+'>'+(j<n?format(k,v):'')+'</td>';
 }).join('')+'</tr>').join('');
 txt('testFinding',finding(rows));
}
$('readTest').onclick=()=>sync('READ '+current.test.rows.length);
$('againTest').onclick=()=>sync('READ '+(current.test.rows.length-1));
$('clearTest').onclick=()=>ask('Test neu beginnen?','Die drei Spalten werden geleert. Der Tagesplan und das Licht bleiben unverändert.','Leeren',()=>sync('CLEAR TEST'));

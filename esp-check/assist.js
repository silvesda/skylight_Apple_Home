import {ESPLoader,Transport} from 'esptool-js/bundle.js';
const $=id=>document.getElementById(id), show=(id,on=true)=>$(id).hidden=!on;
const size=8388608, chunk=131072, base=65536;
const sleep=n=>new Promise(r=>setTimeout(r,n));
const hash=async bytes=>Array.from(new Uint8Array(await crypto.subtle.digest('SHA-256',bytes)),b=>b.toString(16).padStart(2,'0')).join('');
let current=null,running=false,downloadURL,closing=false;
function status(title,message,progress){
 $('title').textContent=title;$('message').textContent=message;
 show('progress',progress!==undefined);
 if(progress!==undefined)$('progress').value=progress;
}
function report(id,title,message,warning=true){

 status(title+' · '+id,message);
 $('panel').classList.toggle('warn',warning);
}
class Stop extends Error{constructor(id,title,message){super(message);this.id=id;this.title=title}}
function check(ok,...reason){if(!ok)throw new Stop(...reason)}
function releaseUI(){
 if(downloadURL){URL.revokeObjectURL(downloadURL);downloadURL=null}
 $('download').removeAttribute('href');$('file').value='';
 show('write',false);show('fallback',false);
}
async function closeLink(link,reset){
 if(!link)return;
 try{if(reset&&link.t.baudrate)await link.loader.after('hard_reset',false)}catch{}
 try{await link.t.disconnect()}catch{}
}
async function finish(){
 closing=true;releaseUI();
 const link=current;current=null;
 if(link){link.copy?.fill(0);await closeLink(link,true)}
 closing=false;running=false;
}
function retry(){
 $('connect').textContent='Erneut prüfen';$('connect').disabled=false;show('connect');
}
window.addEventListener('beforeunload',e=>{if(running||current||closing){e.preventDefault();e.returnValue=true}});
// Keep one link from the first valid chip response to final verification.
// A device already in download mode needs no reset. Some Windows drivers
// deliver the first sync packets late, so allow extra time for that opcode.
class WindowsLoader extends ESPLoader{
 async readPacket(op,timeout){
  return super.readPacket(op,op===8&&timeout===100?300:timeout);
 }
}
async function connect(port){
 const info=port.getInfo();
 check(info.usbVendorId===0x303a&&info.usbProductId===0x1001,'U05','Kein Espressif-Anschluss','Wähle den USB-Serial/JTAG-Anschluss des ESP32-C6.');
 let opened=false,gotSync=false;
 for(const [mode,pause,message] of [
  ['no_reset',0,'Prüfe den bereits gestarteten Bootloader.'],
  ['default_reset',450,'Versuche den automatischen Start über USB.'],
  ['no_reset',1200,'Warte auf die erneute Anmeldung unter Windows.']]){
   status('1 · Anschluss prüfen',message);
   if(pause)await sleep(pause);
   const t=new Transport(port,false);
   const loader=new WindowsLoader({transport:t,baudrate:115200,romBaudrate:115200,enableTracing:false,debugLogging:false,
     serialOptions:{bufferSize:16384,flowControl:'none'},terminal:{write(){},writeLine(){},clean(){}}});
   loader.FLASH_READ_TIMEOUT=15000;
   const link={t,loader};
   const sync=loader.sync.bind(loader);
   loader.sync=async()=>{const v=await sync();gotSync=true;return v};
   try{
    await loader.detectChip(mode,1);
    return link;
   }catch(e){
    opened=opened||!!t.baudrate;
    await closeLink(link,false);
    if(gotSync)throw new Stop('U04','Chip nicht erkannt','Der Bootloader meldet sich. Die Chipprüfung ist fehlgeschlagen. Trenne das Board, prüfe das Kabel und wähle den ESP32-C6 erneut.');
   }
 }
 if(!opened)throw new Stop('U01','Anschluss blockiert','Windows konnte den Port nicht öffnen. Schliesse alle USB-Tabs und seriellen Monitore. Stecke das Kabel neu ein und wähle den aktuellen COM-Anschluss in Edge oder Chrome.');
 if(port.connected===false)throw new Stop('U02','USB-Verbindung verloren','Der Anschluss wurde getrennt. Warte, bis Windows das Board wieder erkennt, und wähle den neuen Port.');
 throw new Stop('U03','Bootloader antwortet nicht','Ziehe das Kabel kurz ab. Halte beim Einstecken BOOT zwei Sekunden gedrückt. Lass BOOT los und wähle erneut den ESP32. Das Display darf dunkel bleiben.');
}
async function identify(loader){
 check(loader.chip?.CHIP_NAME==='ESP32-C6','B01','Anderer Chip','Abgebrochen. Wähle deinen ESP32-C6.');
 const s=await loader.getSecurityInfo();
 check(s.chipId===13&&!loader.secureDownloadMode&&s.parsedFlags?.SECURE_DOWNLOAD_ENABLE===false&&s.parsedFlags?.SECURE_BOOT_EN===false&&s.flashCryptCnt===0&&!loader.syncStubDetected,
  'B02','Keine Freigabe','Schutz aktiv oder kein eindeutiger ROM-Start. Lass die Schutzfunktionen unverändert.');
 await loader.chip.postConnect?.(loader);await loader.runStub();
 check(loader.IS_STUB&&await loader.detectFlashSize()==='8MB','B03','Speichergrösse nicht bestätigt','Dieses Update ist für das Waveshare Touch mit 8 MB vorgesehen.');
}
async function version(loader){
 const matches=async(at,n,sum)=>await loader.flashMd5sum(at,n)===sum;
 check(await matches(0,32768,'9acd89bccee00937d419a8dbd8d27959')&&
       await matches(0x8000,4096,'353b346745c30c4f880d95ad6a3d7e19')&&
       await matches(0xe000,8192,'e6327541e2dc394ca2c3b3280ac0f39f'),
       'B04','Speicheraufteilung abweichend','Die Startbereiche passen nicht zu diesem Update.');
 if(await matches(base,APP_LEN,APP_MD5))return TO_VER;
 if(await matches(base,FROM_LEN,FROM_MD5))return BACK?'0.5-DE':'0.4-DE';
 if(!BACK&&await matches(base,PREV_EN_LEN,PREV_EN_MD5))return '0.4-EN';
 if(!BACK&&await matches(base,STABLE_LEN,STABLE_MD5))return '0.3';
 if(await matches(base,ALT_LEN,ALT_MD5))return ALT_VER;
 if(!BACK&&await matches(base,TEST_LEN,TEST_MD5))return '0.3-Test';
 throw new Stop('B05','Andere Firmware','Für diesen Schritt muss der ursprüngliche Build '+FROM_VER+' installiert sein. Keine Erstinstallation durchführen.');
}
async function backup(link){
 const image=new Uint8Array(size);
 for(let at=0;at<size;at+=chunk){
  status('2 · Sicherung lesen','Firmware '+link.version+' erkannt. Prüfe Block '+(1+at/chunk)+' von 64.',at*100/size);
  const block=await link.loader.readFlash(at,chunk,(_,n)=>$('progress').value=(at+n)*100/size);
  check(block.length===chunk,'S01','Sicherung unvollständig','Abbruch vor dem Update. Die Daten wurden verworfen.');
  image.set(block,at);
 }
 check(image[0]===233&&image[12]===13&&image[32768]===170&&image[32769]===80&&image[base]===233&&image[base+12]===13,
   'S02','Sicherung ungültig','Das Startprogramm oder die Anwendung konnte nicht geprüft werden.');
 link.copy=image;link.digest=await hash(image);
 link.filename='Skylight-C6-'+link.version+'-'+new Date().toISOString().slice(0,19).replace(/[T:]/g,'-')+'.bin';
}
function fallback(){
 show('save',false);show('fallback');
 if(!downloadURL)downloadURL=URL.createObjectURL(new Blob([current.copy],{type:'application/octet-stream'}));
 $('download').href=downloadURL;$('download').download=current.filename;
}
function buttons(disabled){
 for(const k of ['save','abort','file'])$(k).disabled=disabled;
}
$('connect').onclick=async()=>{
 if(running||current||closing)return;
 running=true;show('connect',false);
 $('panel').classList.remove('warn');
 let stage='port';
 try{
  const port=await navigator.serial.requestPort({filters:[{usbVendorId:0x303a,usbProductId:0x1001}]});
  const fw=Uint8Array.from(atob(FIRMWARE_DATA),c=>c.charCodeAt(0));
  check(fw.length===base+APP_LEN&&fw[base]===233&&fw[base+12]===13&&await hash(fw)===FIRMWARE_SHA,'B06','Ungültiges Paket','Bitte lade den Assistenten neu.');
  stage='board';current=await connect(port);
  status('1 · ESP32 prüfen','Prüfe Chip, Schutzfunktionen und Speicheraufteilung.');
  await identify(current.loader);
  current.version=await version(current.loader);
  if(current.version===TO_VER){
    await finish();
    report('OK3','Version '+TO_VER+' bereits installiert','Der ESP32 startet wieder. Tippe auf dem Display auf «App». Es wurde nichts neu geschrieben.',false);return;
  }
  stage='read';current.image=fw.subarray(base);
  await backup(current);
  status('3 · Sicherung bereit','8 MiB gelesen und geprüft. Wähle einen neuen Dateinamen. Nach dem Vergleich beginnt das Update. Das USB-Kabel eingesteckt lassen.',100);
  buttons(false);show('write');show('save');if(!window.showSaveFilePicker)fallback();running=false;
 }catch(e){
   await finish();retry();
   if(e instanceof Stop)report(e.id,e.title,e.message+' Keine Firmware geschrieben.');
   else if(stage==='port'&&e.name==='NotFoundError')report('U00','Kein Port gewählt','Ist die Liste leer, prüfe das USB-Datenkabel und den Windows-Geräte-Manager.');
   else if(stage==='port')report('U06','USB nicht verfügbar','Öffne die Seite direkt in einem eigenen Fenster in Microsoft Edge oder Chrome unter Windows.');
   else if(stage==='read')report('S03','Lesen unterbrochen','Keine Firmware geschrieben. Stecke das Board erneut ein und prüfe das USB-Kabel.');
   else report('B07','Verbindung beim Prüfen verloren','Keine Firmware geschrieben. Verbinde das Board direkt mit einem anderen USB-Anschluss.');
 }
};
async function update(file){
 let writing=false;
 try{
  check(file.size===size&&await hash(await file.arrayBuffer())===current.digest,'S04','Die Kopie stimmt nicht überein','Abbruch ohne Update. Die Sicherung konnte nicht bestätigt werden.');
  status('4 · Board erneut prüfen','Sicherung bestätigt. Vergleiche die Startbereiche und die bisherige Anwendung.');
  const loader=current.loader;
  check(await version(loader)===current.version,'B08','Gerät gewechselt','Versionsprüfung fehlgeschlagen. Kein Schreibzugriff.');
  status('4 · Update auf '+TO_VER,'Bitte nichts trennen. Das Programm wird geschrieben und auf dem Board geprüft.',0);
  writing=true;
  await loader.writeFlash({fileArray:[{address:base,data:current.image}],flashSize:'keep',flashMode:'keep',flashFreq:'keep',eraseAll:false,compress:true,
   reportProgress:(_n,total,length)=>$('progress').value=100*total/length});
  check(await loader.flashMd5sum(base,current.image.length)===APP_MD5,'W01','Update nicht bestätigt','Bitte bewahre die Sicherung auf und teile nur den Statuscode.');
  await finish();report('OK4','Firmware '+TO_VER+' geprüft','Der ESP32 startet neu. Falls das Display dunkel bleibt, drücke kurz RESET. '+(BACK?'Version 0.4 ist aktiv. Bitte prüfe den Tagesplan.':'Öffne am iPhone im Heim-WLAN http://skylight.local:8080/ in Safari und füge die Seite neu zum Home-Bildschirm hinzu. Alternativ unter «App» am ESP32 den QR-Code scannen.'),false);
 }catch(e){
  await finish();
  if(e instanceof Stop)report(e.id,e.title,e.message);
  else if(writing)report('W02','Schreiben unterbrochen','Das Update könnte unvollständig sein. Bewahre die geprüfte Sicherung auf. Verwende keine Erstinstallation.');
  else report('S05','Prüfung fehlgeschlagen','Keine Firmware geschrieben. Bitte verbinde das Board erneut.');
  if(!writing)retry();
 }
}
$('save').onclick=async()=>{
 if(!current||running)return;
 running=true;buttons(true);let stream,file;
 try{
  const handle=await window.showSaveFilePicker({suggestedName:current.filename,types:[{description:'Skylight-Sicherung',accept:{'application/octet-stream':['.bin']}}]});
  if((await handle.getFile()).size!==0){status('Neuer Dateiname nötig','Wähle einen anderen Dateinamen, damit die vorige Sicherung erhalten bleibt.');return}
  stream=await handle.createWritable();await stream.write(current.copy);await stream.close();stream=null;
  file=await handle.getFile();
 }catch(e){
  if(stream)try{await stream.abort()}catch{}
  if(e.name!=='AbortError')fallback();
 }finally{if(!file){running=false;buttons(false)}}
 if(file)await update(file);
};
$('file').onchange=async e=>{
 const f=e.target.files[0];if(!current||running||!f)return;
 running=true;buttons(true);await update(f);
};
$('abort').onclick=async()=>{
 if(!current||running)return;
 buttons(true);await finish();status('Beendet','Es wurde keine Firmware geschrieben.');retry();
};
if(!navigator.serial||!isSecureContext||!crypto.subtle){
 show('connect',false);report('U06','USB nicht verfügbar','Öffne diese Seite direkt in Edge oder Chrome auf deinem Windows-Laptop.');
}

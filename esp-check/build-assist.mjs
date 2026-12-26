import {build} from 'esbuild';
import {createHash} from 'node:crypto';
import {readFileSync as load,writeFileSync,readdirSync} from 'node:fs';
const read=file=>load(file,'utf8');
const words=JSON.parse(read('english.json'));
const tr=key=>words[key]??key;
const fw=lang=>load('../skylight/Skylight-'+lang+'.bin');
const stable=fw('0.3'),trial=fw('Status'),prev=fw('0.4'),prevEN=fw('0.4-EN'),de=fw('0.5-DE'),en=fw('0.5-EN');
const digest=(bytes,alg='sha256')=>createHash(alg).update(bytes).digest('hex');
if(digest(stable)!=='f076cdf230b4af7eb3a3767b4988bda059ca4a3a7230dd5d0e9c77cbbca5bbfc')throw Error('Unexpected 0.3 firmware');
if(digest(trial)!=='c5c79b64ec0b0b99822d7db657aab1ad16a3ff66a538e0b5a0dcceda409c531e')throw Error('Unexpected test firmware');
for(const image of [de,en,stable,trial,prev,prevEN]){
 if(!image.subarray(0,65536).equals(stable.subarray(0,65536))||image[65536]!==233||image.length>0x340000||
    !image.subarray(0x9000,0xe000).every(v=>v===255))throw Error('Unexpected application layout');
}
const licenses=['esptool-js/LICENSE','esp-flasher-stub/LICENSE-MIT','atob-lite/LICENSE.md','pako/LICENSE'].map(f=>'node_modules/'+f);
const dir='../skylight/licenses/';
for(const f of readdirSync(dir).sort())licenses.push(dir+f);
const text=licenses.map(f=>f.split('/').slice(-2).join('/')+'\n'+read(f)).join('\n\n').replaceAll('&','&amp;').replaceAll('<','&lt;');
const quote=JSON.stringify;
function identify(key,image){
 const app=image.subarray(65536);
 return {[key+'_LEN']:String(app.length),[key+'_MD5']:quote(digest(app,'md5'))};
}
for(const english of [false,true])for(const back of [false,true]){
 const file='../downloads/'+(back?'Restore-0.4-':'Update-')+(english?'EN':'DE')+'.html';
 const image=back?prev:english?en:de, previous=back?de:prev, alt=back||!english?en:de;
 const target=back?'0.4-DE':english?'0.5-EN':'0.5-DE',before=back?'0.5 (DE / EN)':english?'0.3 / 0.3-Test / 0.4 / 0.5-DE':'0.3 / 0.3-Test / 0.4 / 0.5-EN';
 const title=english?(back?'Restore version 0.4 (German)':'Install Skylight 0.5'):(back?'Zurück zu Version 0.4':'Skylight 0.5 installieren');
 const note=english?(back?'Version 0.4 (German) uses a fixed 12-hour window. Check the old schedule immediately after restoring.':'The web app has no login. Anyone who can reach the ESP32 on your network can control the light and schedule. Use trusted home Wi-Fi only. Apple Home stays paired.'):(back?'Version 0.4 verwendet wieder das feste 12-Stunden-Fenster. Bitte prüfe nach dem Wechsel den früheren Tagesplan.':'Die Web-App läuft ohne Anmeldung. Wer den ESP32 im Heimnetz erreicht, kann das Licht und den Tagesplan steuern. Nur im privaten WLAN verwenden. Apple Home bleibt gekoppelt.');
 let contents=read('assist.js'),html=read('assist.html.in');
 if(english){
  contents=contents.replace(/'([^'\n]*)'/g,(_,key)=>quote(tr(key)));
  html=html.replace('lang="de"','lang="en"').replace(/>([^<>]+)</g,(_,key)=>'>'+tr(key)+'<');
 }
 const bundle=await build({stdin:{contents,resolveDir:process.cwd()},bundle:true,platform:'browser',minify:true,write:false,target:'chrome105',
   define:{FIRMWARE_DATA:quote(image.toString('base64')),FIRMWARE_SHA:quote(digest(image)),
     ...identify('PREV_EN',prevEN),...identify('STABLE',stable),...identify('TEST',trial),...identify('FROM',previous),...identify('ALT',alt),...identify('APP',image),
     ALT_VER:quote(alt===en?'0.5-EN':'0.5-DE'),FROM_VER:quote(before),TO_VER:quote(target),BACK:String(back)}});
 const js=bundle.outputFiles[0].text;
 if(/<\/script/i.test(js))throw Error('Unsafe inline text');
 writeFileSync(file,html.replaceAll('__TITLE__',title).replace('__INTRO__',note)
  .replaceAll('__TO__',target).replaceAll('__FROM__',before).replace('__CODE__',()=>js).replace('__LICENSES__',()=>text));
 console.log(file,digest(image));
}

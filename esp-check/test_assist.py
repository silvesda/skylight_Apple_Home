from pathlib import Path
import os,sys,threading,json,hashlib,base64,zlib,subprocess
from playwright.sync_api import sync_playwright
import server
here=Path(__file__).resolve().parent
back=os.environ.get('ROLLBACK')=='1'
stable=(here.parent/'skylight/Skylight-0.4.bin').read_bytes()
trial=(here.parent/'skylight/Skylight-Status.bin').read_bytes()
new=(here.parent/'skylight/Skylight-0.5-DE.bin').read_bytes()
en=(here.parent/'skylight/Skylight-0.5-EN.bin').read_bytes()
alt=en if back or server.lang=='DE' else new
if server.lang=='EN' and not back:new=en
fw=stable if back else new
original=new if back else stable
assert len(set(map(len,[new,trial,stable])))==3

known={'65536:1975312':'8c246bd6b3b08564517a1fd670a515b1','0:32768':'9acd89bccee00937d419a8dbd8d27959','32768:4096':'353b346745c30c4f880d95ad6a3d7e19','57344:8192':'e6327541e2dc394ca2c3b3280ac0f39f','65536:1953776':'2052288c9744125ce1c5c7252439ef78','65536:2207184':'0169556b71e52e5dc8de4997ca5db97b'}
known['65536:'+str(len(trial)-65536)]=hashlib.md5(trial[65536:]).hexdigest()
known['65536:'+str(len(new)-65536)]=hashlib.md5(new[65536:]).hexdigest()
known['65536:'+str(len(stable)-65536)]=hashlib.md5(stable[65536:]).hexdigest()
known['65536:'+str(len(alt)-65536)]=hashlib.md5(alt[65536:]).hexdigest()
for name in ['0.3','0.4-EN']:
 image=(here.parent/f'skylight/Skylight-{name}.bin').read_bytes()
 known['65536:'+str(len(image)-65536)]=hashlib.md5(image[65536:]).hexdigest()
expected={a:list(bytes.fromhex(v)) for a,v in known.items()}
segment=bytearray(131072)
segment[0]=segment[65536]=233;segment[12]=segment[65548]=13;segment[32768:32770]=b'\xaaP'
digest=list(hashlib.md5(segment).digest())
js=(here/'fake_port.js').read_text()
js=js.replace('MOCK_DIGEST',json.dumps(digest)).replace('const dataChunk=Uint8Array.from({length:4096},(_,i)=>i%256);',"""const dataChunk=new Uint8Array(4096);
 const block=new Uint8Array(131072);block[0]=block[65536]=233;block[12]=block[65548]=13;block[32768]=170;block[32769]=80;
 const expected="""+json.dumps(expected)+""";
 window.packages=[];window.opens=0;window.signals=[];""")
js=js.replace('else raw(dataChunk);return;', 'else raw(block.slice(view.getUint32(0,true),view.getUint32(0,true)+4096));return;')
js=js.replace('cmd(op);raw(dataChunk);break;', 'cmd(op);raw(block.slice(0,4096));break;')
js=js.replace('case 8: for','case 8: if(sim==="silent" || sim==="auto"&&opens===1)return;for')
js=js.replace(' async open(){',' async open(){opens++;if(sim==="busy")throw new DOMException("busy","NetworkError");')
js=js.replace('async setSignals(){}','async setSignals(d){signals.push(d)}')
js=js.replace(' default:window.errors', '''
 case 16:window.size=view.getUint32(8,true);window.addr=view.getUint32(20,true);cmd(op);break;
 case 17:packages.push(btoa(String.fromCharCode(...bytes.slice(24))));cmd(op);break;
 case 18:cmd(op);break;
 case 19:{
  const addr=view.getUint32(8,true),n=view.getUint32(12,true);
  const pass=addr!==65536||n===EARLIER_LENGTH&&sim==="earlier"||n===ALT_LENGTH&&sim==="alternate"||n===TEST_LENGTH&&sim==="testver"||n===ORIGIN_LENGTH&&['normal','badDigest','auto','filebad','verify','stop'].includes(sim)||n===1953776&&sim==='old'||n===TARGET_LENGTH&&(sim==='installed'||(packages.length>0&&sim!=='verify'));
  cmd(op,0,pass?expected[addr+':'+n]:new Uint8Array(16));break;
 }
 default:window.errors''')
js=js.replace('async()=>out','async()=>sim==="filebad"?new Blob():out')
js=js.replace('EARLIER_LENGTH',str((here.parent/'skylight/Skylight-0.3.bin').stat().st_size-65536)).replace('ALT_LENGTH',str(len(alt)-65536)).replace('TEST_LENGTH',str(len(trial)-65536)).replace('ORIGIN_LENGTH',str(len(original)-65536)).replace('TARGET_LENGTH',str(len(fw)-65536))
subprocess.run(['node','--check','-'],input=js,text=True,check=True)
srv=server.Server(('127.0.0.1',0),server.Page)
threading.Thread(target=srv.serve_forever,daemon=True).start()
url='http://127.0.0.1:%d/'%srv.server_port+('v04-zurueck' if back else 'v04')
errors=[]
with sync_playwright() as p:
 b=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox','--disable-dev-shm-usage','--disable-background-timer-throttling'])
 page=b.new_page(locale='de-CH',viewport={'width':980,'height':850})
 page.on('pageerror',lambda e:errors.append(str(e)))
 page.set_default_timeout(100000)
 page.add_init_script(js)
 expected={'earlier':'B05' if back else 'OK4','alternate':'OK4','normal':'OK4','testver':'B05' if back else 'OK4','auto':'OK4','old':'B05','busy':'U01','silent':'U03','installed':'OK3','foreign':'B05','wrong':'B01','small':'B03','secure':'B02','filebad':'S04','badDigest':'S03','verify':'W02','stop':'Beendet' if server.lang=='DE' else 'Stopped'}
 for key in sys.argv[1:] or list(expected):
  page.goto(url);page.evaluate('arg=>window.sim=arg',key)
  if key=='normal':page.screenshot(path='back.png' if back else 'assist.png')
  page.click('#connect')
  page.wait_for_function("()=>!document.querySelector('#write').hidden||!document.querySelector('#connect').hidden||document.querySelector('#title').textContent.includes('OK3')")
  if page.is_visible('#write'):
   assert not page.evaluate('ops.includes(16)')
   page.click('#abort' if key=='stop' else '#save')
   page.wait_for_selector('#write',state='hidden')
  page.wait_for_function("()=>document.querySelector('#title').textContent.includes(' · U0')||document.querySelector('#title').textContent.includes(' · OK')||/ · [WSB][0-9]/.test(document.querySelector('#title').textContent)||['Beendet','Stopped'].includes(document.querySelector('#title').textContent)")
  msg=page.inner_text('#title')
  print(key,msg,page.evaluate('[opens,nBlocks,packages.length,closedCount,errors]'),flush=True)
  assert expected[key] in msg and not errors,(errors,msg)
  if key in ['alternate','normal','auto','verify'] or (key in ['testver','earlier'] and not back):
   data=zlib.decompress(b''.join(base64.b64decode(x) for x in page.evaluate('packages')))
   assert data==fw[65536:] and page.evaluate('addr===65536 && nBlocks===64')
  else:assert not page.evaluate('ops.includes(16)')
 b.close()
srv.shutdown()

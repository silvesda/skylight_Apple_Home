"""Simulate first-time pairing, reboot and temporary code display. No physical port."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import server, threading
srv=server.Server(('127.0.0.1',0),server.Page)
threading.Thread(target=srv.serve_forever,daemon=True).start()
with sync_playwright() as p:
    browser=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox'])
    page=browser.new_page(viewport={'width':360,'height':760})
    page.set_default_timeout(5000)
    errors=[]
    page.on("pageerror",lambda e:errors.append(str(e)))
    page.on("request",lambda r:errors.append(r.url) if r.url!=f'http://127.0.0.1:{srv.server_port}/setup' else None)
    page.add_init_script("""let phaseTest=1, wifiTest=0;
    Object.defineProperty(navigator,'serial',{value:{requestPort:async()=>{
      let c;
      const reply=s=>c.enqueue(new TextEncoder().encode(s+'\\r\\n'));
      return {open:async()=>{},close:async()=>{},
        readable:new ReadableStream({start(ctrl){c=ctrl}}),
        writable:new WritableStream({write(a){
          let cmd=new TextDecoder().decode(a).trim();
          if(cmd==='SKY1 PAIR')phaseTest=2;
          if(cmd==='SKY1 BLINK')phaseTest=5;
          if(cmd==='SKY1 WIFI 74657374 3030303030303030'){wifiTest=2;reply('SKY1 RESTART');return}
          if(cmd==='SKY1 CODE'&&wifiTest===2)reply('SKY1 CODE '+'0'.repeat(8));
          reply('SKY1 S '+phaseTest+' -1 0 2 '+wifiTest+' 250 3');
        }})
      }
    }}})""")
    page.goto(f'http://127.0.0.1:{srv.server_port}/setup')
    page.click('#connect')
    page.wait_for_selector('#lamp')
    assert page.is_disabled('#pair')
    page.check('#own')
    page.click('#pair')
    page.click('#blink')
    page.wait_for_selector('#wifi')
    assert page.is_disabled('#code')
    page.fill('#ssid','test')
    page.fill('#pass','0'*8)
    page.click('#join')
    page.wait_for_selector('#wifi',state='hidden')
    assert page.input_value('#pass')==''
    page.select_option('#lang','de')
    page.click('#connect')
    page.click('#code')
    page.wait_for_function("document.getElementById('pin').textContent==='000-00-000'")
    assert page.inner_text('#status')=='Leuchte gekoppelt'
    assert page.evaluate("document.documentElement.scrollWidth<=innerWidth")
    page.click('#close')
    assert page.text_content('#pin')==''
    assert not errors, errors
    print('USB setup, consent, mock Wi-Fi, temporary code, German and English passed.')
    browser.close()
srv.shutdown()

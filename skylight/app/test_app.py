"""Local-only functional test of the device page against the C++ dispatch logic."""
from pathlib import Path
from http.server import ThreadingHTTPServer,BaseHTTPRequestHandler
import gzip,threading,subprocess,tempfile,os
from playwright.sync_api import sync_playwright
import build
here=Path(__file__).resolve().parent
lock=threading.Lock()
def call(line):
    with lock:
        process.stdin.write(line+'\n');process.stdin.flush()
        return process.stdout.readline().rstrip()
class Handler(BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def reply(self,data,status=200,mime='application/json',compress=False,demo=False):
        self.send_response(status)
        self.send_header('Content-Type',mime)
        if compress:
            self.send_header('Content-Encoding','gzip')
            data=gzip.compress(data)
        if mime.startswith('text/html'):
            rule="'none'" if demo else "'self'"
            self.send_header('Content-Security-Policy',f"default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; img-src 'self' data:; connect-src {rule}; manifest-src 'self'; form-action 'none'; frame-ancestors 'none'; base-uri 'none'")
        self.send_header('Cache-Control','no-store')
        self.send_header('Referrer-Policy','no-referrer')
        self.send_header('Content-Length',str(len(data)))
        self.end_headers()
        self.wfile.write(data)
    def do_GET(self):
        u=self.path
        if u in ['/','/demo']:
            demo=u=='/demo'
            return self.reply(build.page(demo),mime='text/html; charset=utf-8',compress=not demo,demo=demo)
        if u in ['/favicon.ico','/apple-touch-icon.png','/icon-512.png']:
            return self.reply((here/('icon-512.png' if u=='/icon-512.png' else 'icon.png')).read_bytes(),mime='image/png')
        if u=='/manifest.webmanifest':
            return self.reply((here/'manifest.webmanifest').read_bytes(),mime='application/manifest+json')
        if u=='/api/status':return self.bridge('S')
        self.reply(b'{}',404)
    def do_POST(self):
        if self.path=='/api/control':return self.bridge('C')
        self.reply(b'{}',404)
    def bridge(self,op):
        if self.headers.get('X-Skylight')!='web':return self.reply(b'{}',403)
        if op=='C':
            origin=self.headers.get('Origin','')
            if origin and origin!='http://'+self.headers['Host']:
                print('Unexpected browser origin',origin,flush=True)
                return self.reply(b'{}',403)
        n=int(self.headers.get('Content-Length',0))
        assert n<32 and (not n or op=='C')
        request=self.rfile.read(n).decode()
        result=call(op+'|'+request)
        code,data=result.split(' ',1)
        self.reply(data.encode(),int(code))
with tempfile.TemporaryDirectory() as folder:
    exe=Path(folder)/'sim'
    src=here.parent
    subprocess.run(['g++','-std=c++17','-I'+str(src/'tests/mock'),'-I'+str(src/'Skylight'),str(src/'tests/mobile.cpp'),'-o',str(exe)],check=True)
    process=subprocess.Popen([exe,'--sim'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    srv=ThreadingHTTPServer(('127.0.0.1',0),Handler)
    threading.Thread(target=srv.serve_forever,daemon=True).start()
    url='http://127.0.0.1:%d/'%srv.server_port
    with sync_playwright() as p:
        b=p.chromium.launch(executable_path='/usr/bin/chromium',args=['--no-sandbox','--disable-dev-shm-usage','--disable-background-timer-throttling'])
        pg=b.new_page(viewport={'width':390,'height':844},is_mobile=True,has_touch=True,locale='de-CH')
        pg.set_default_timeout(18000)
        errors=[];requests=[]
        pg.on('pageerror',lambda e:errors.append(str(e)))
        pg.on('request',lambda r:requests.append(r.url))
        def shot(filename):
            if os.environ.get('SCREEN_DIR'):
                pg.screenshot(path=str(Path(os.environ['SCREEN_DIR'])/(filename+'.png')))
        def tab(t):pg.locator('[data-tab='+t+']').click()
        def width():assert pg.evaluate('document.documentElement.scrollWidth<=innerWidth')
        def expect(sel,txt):
            pg.wait_for_function("([s,t])=>document.querySelector(s).textContent.includes(t)",arg=[sel,txt])
        pg.goto(url)
        pg.wait_for_selector('#power:visible')
        assert pg.locator('#pin,#pair,#login').count()==0
        assert pg.inner_text('nav [data-tab=light]')=='Home'
        assert pg.is_visible('nav [data-tab=light] svg') and pg.is_visible('#nowLine')
        assert abs(float(pg.evaluate("parseFloat(document.querySelector('#nowLine').style.left)"))-69500/780)<0.01
        assert not pg.is_visible('[data-routine="11"]')
        assert pg.inner_text('nav [data-tab=device]')=='Einstellungen'
        assert pg.is_visible('nav [data-icon=settings] svg')
        shot('home')
        pg.evaluate("timeline({...current,kind:0,start:390,clock:15})")
        assert abs(float(pg.evaluate("parseFloat(document.querySelector('#nowLine').style.left)"))-106500/1440)<0.01
        pg.evaluate("timeline({...current,kind:0,start:1200,clock:120})")
        assert abs(float(pg.evaluate("parseFloat(document.querySelector('#nowLine').style.left)"))-36000/780)<0.01
        pg.evaluate("timeline({...current,clock:-1})")
        assert pg.is_hidden('#nowLine')
        pg.evaluate("timeline(current)")
        pg.click('#mini')
        expect('#plan','Automationen')
        assert pg.is_visible('[data-routine="11"]')
        shot('plan');tab('light')
        expect('#scene','Relax');expect('#next','19:00')
        assert pg.inner_text('#clock')=='18:05'
        assert pg.evaluate("localStorage.getItem('sky.token')===null")
        pg.reload();pg.wait_for_selector('#power:visible')
        tab('device');expect('#device h1','Einstellungen');shot('device');pg.click('#test summary')
        expect('#testGuide','Refresh')
        for idx,word in enumerate(['dim down','Rest','Momentaufnahmen']):
            pg.click('#readTest')
            pg.wait_for_function("()=>document.querySelector('#readTest').disabled")
            expect('#testGuide',word)
        expect('#testFinding','Zähler')
        expect('#testRows','53083')
        assert pg.is_hidden('#readTest')
        pg.click('#againTest')
        expect('#testGuide','Momentaufnahmen')
        pg.reload();pg.wait_for_selector('#power:visible');tab('device');pg.click('#test summary')
        expect('#testFinding','Zähler')
        for w in [320,375,390,834]:
            pg.set_viewport_size({'width':w,'height':844})
            width()
            pg.locator('#test').scroll_into_view_if_needed()
            pg.evaluate('window.scrollTo(0,document.querySelector("#test").offsetTop-12)')
            shot('results'+str(w))
        pg.set_viewport_size({'width':390,'height':844})
        pg.click('#clearTest');pg.click('#accept');expect('#testGuide','Refresh')
        assert pg.is_hidden('#testData')
        tab('light');expect('#scene','Relax')
        pg.click('[data-key="3"]');expect('#scene','Focus');expect('#source','Manuell')
        pg.click('[data-key="6"]');expect('#source','Tagesplan aktiv');expect('#scene','Relax')
        expect('#next','19:00')
        tab('plan')
        pg.click('[data-step="60"]');pg.click('[data-step="-5"]')
        pg.click('#editCurve')
        assert pg.is_visible('#editor')
        def change(part,delta):
            pg.click(f'[data-part="{part}"] [data-adjust="{delta}"]')
        change(2,-1);pg.click('#undoCurve')
        assert pg.evaluate("draft.profile")==[4,4,8,8]
        pg.click('#editCurve')
        for _ in range(4):change(2,-1)
        assert pg.evaluate("draft.profile")==[4,6,4,10]
        expect('#time','07:25');expect('#planHint','20:25')
        expect('[data-part="2"] output','1 h')
        expect('[data-part="3"] output','5 h')
        change(-1,-1);change(-1,-1)
        expect('#duration','11 h');expect('#planHint','19:25')
        for w in [320,390]:
            pg.set_viewport_size({'width':w,'height':844});width()
            pg.evaluate("window.scrollTo(0,document.querySelector('.curveTitle').getBoundingClientRect().top+scrollY-72)")
            shot('editor'+str(w))
        pg.click('#curveSave');expect('#saveNote','Täglich um 07:25')
        assert not pg.is_visible('#editor')
        assert pg.evaluate("current.active")==[4,4,8,8]
        assert pg.evaluate("current.profile")==[4,6,4,8]
        pg.reload();pg.wait_for_selector('#power:visible')
        tab('plan');expect('#time','07:25')
        expect('#duration','11 h')
        assert pg.evaluate('draft.profile')==[4,6,4,8]
        pg.click('[data-step="5"]')
        call('override')
        tab('device');pg.click('#reload')
        expect('#saveNote','Am Gerät geändert')
        tab('plan');pg.click('#reset');expect('#time','07:30')
        tab('light')
        pg.click('#power');expect('#powerStatus','Licht aus');expect('#next','morgen um 07:30')
        pg.click('#power');expect('#powerStatus','Licht an')
        tab('plan');pg.click('[data-routine="11"]');pg.click('#cancel');expect('#next','morgen')
        pg.click('[data-routine="11"]');pg.click('#accept');expect('#source','Aufstehen')
        pg.click('[data-routine="12"]');pg.click('#accept');expect('#source','Zu Bett gehen')
        tab('device')
        pg.context.set_offline(True);pg.click('#reload');pg.wait_for_selector('#offline:visible')
        assert pg.is_disabled('#power')
        pg.context.set_offline(False);pg.wait_for_selector('#offline',state='hidden');expect('#network','Verbunden')
        assert pg.evaluate("localStorage.getItem('sky.token')===null")
        assert not [r for r in requests if '/api/pair' in r]
        print('No login, resume, status test, lights, automations, schedule, conflicts and reconnect passed.',flush=True)
        assert all(x.startswith(url) for x in requests)
        requests.clear()
        pg.goto(url+'demo')
        expect('#scene','Relax')
        pg.click('[data-key="3"]');expect('#scene','Focus')
        pg.click('[data-key="6"]');expect('#scene','Relax')
        tab('device');pg.click('#jump');expect('#scene','Rest')
        tab('device');pg.click('#jump');expect('#powerStatus','Licht aus')
        tab('device');pg.click('#waitExample');expect('#next','morgen')
        pg.click('[data-key="4"]');expect('#scene','Relax');expect('#next','morgen')
        tab('plan');pg.click('[data-step="-5"]');pg.click('#daily');pg.click('#save');expect('#saveNote','Start aus')
        for w,h in [(320,640),(360,740),(375,812),(393,852),(430,932),(834,1100),(1180,768)]:
            pg.set_viewport_size({'width':w,'height':h})
            for item in ['light','plan','device']:
                tab(item);width()
                assert pg.evaluate("Array.from(document.querySelectorAll('nav button')).every(b=>b.scrollWidth<=b.clientWidth+1 && b.getBoundingClientRect().right<=innerWidth+1)")
                if w in [320,1180]:shot(item+str(w))
        assert not errors,errors
        assert not [r for r in requests if '/api/' in r]
        print('Demo, next phase, manual override, schedule and 7 widths passed. No device API calls from demo.',flush=True)
        b.close()
    srv.shutdown()
    process.stdin.close();process.wait(timeout=4)

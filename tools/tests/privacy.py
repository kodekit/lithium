"""The stricter defaults work, and new tabs open what the user chose.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/privacy.py"""
import http.server,json,shutil,sys,threading,time,urllib.parse
import drive as d
SEEN={}; HOME=[]; COOKIES=[]; HEADERS={}
PAGE='''<!doctype html><title>page</title><iframe src="http://127.0.0.1:%d/third"></iframe><script>
(async()=>{const r={dnt:navigator.doNotTrack,gpc:navigator.globalPrivacyControl,ice:[]};
const c=new RTCPeerConnection({iceServers:[{urls:'stun:127.0.0.1:%d'}]});c.createDataChannel('x');
c.onicecandidate=e=>{if(e.candidate&&e.candidate.candidate)r.ice.push(e.candidate.candidate)};
await c.setLocalDescription(await c.createOffer());await new Promise(f=>setTimeout(f,2500));
if(window.PaymentRequest){try{const p=new PaymentRequest([{supportedMethods:location.origin+'/pay'}],{total:{label:'x',amount:{currency:'USD',value:'1'}}});r.pay=await p.canMakePayment();}catch(e){r.pay=String(e)}}
await fetch('/report?r='+encodeURIComponent(JSON.stringify(r)));})()</script>'''
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self,*a): pass
    def do_GET(self):
        u=urllib.parse.urlparse(self.path); body=b'<title>home</title>home'; self.send_response(200)
        if u.path=='/page': HEADERS.update(self.headers); body=(PAGE%(P,P)).encode()
        elif u.path=='/report': SEEN.update(json.loads(dict(urllib.parse.parse_qsl(u.query))['r']))
        elif u.path=='/third':
            COOKIES.append(self.headers.get('Cookie')); self.send_header('Set-Cookie','t=1; Path=/')
            if len(COOKIES)==1: body=b'<script>setTimeout(()=>location.reload(),300)</script>'
        elif u.path=='/' and self.headers['Host'].startswith('home.'): HOME.append(self.headers.get('Cookie')); self.send_header('Set-Cookie','h=1')
        self.send_header('Content-Type','text/html'); self.end_headers(); self.wfile.write(body)
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); P=srv.server_port
threading.Thread(target=srv.serve_forever,daemon=True).start()
fails=0
def check(what,ok,info=''):
    global fails; fails+=not ok; print('ok  ' if ok else 'FAIL',what,info)
def quit(p): p.terminate(); p.wait(30)
prof=d.S+'/profiles/t_privacy'; shutil.rmtree(prof,ignore_errors=True)
p=d.start('t_privacy',f'http://site.localhost:{P}/page')
for _ in range(60):
    if SEEN and len(COOKIES)>1: break
    time.sleep(.25)
check('Do Not Track is sent',HEADERS.get('DNT')=='1' and SEEN['dnt']=='1')
check('Global Privacy Control is sent',HEADERS.get('Sec-GPC')=='1' and SEEN.get('gpc') is True,(HEADERS.get('Sec-GPC'),SEEN.get('gpc')))
check('cookies of other websites are blocked',len(COOKIES)>1 and not any(COOKIES),COOKIES)
check('WebRTC reveals no address',not SEEN['ice'],SEEN['ice'])
check('the same answer about payment methods for everyone',SEEN.get('pay') is True,SEEN.get('pay'))
d.key('ctrl+l'); d.typ('google.com'); d.key('Tab'); d.typ('hello world'); d.key('Return'); time.sleep(3)
g=[t['url'] for t in d.tabs() if 'google' in t['url']]
check('a Google search has no other parameters',any(urllib.parse.unquote(u.split('continue=')[-1].split('&')[0]).endswith('google.com/search?q=hello+world') for u in g),g)  # Google itself adds sei, or asks for a CAPTCHA first
quit(p)
def prefs(**kw):
    f=prof+'/Default/Preferences'; s=json.load(open(f)); s.update(homepage=f'http://home.localhost:{P}/',**kw); json.dump(s,open(f,'w'))
NAMES={0:'new tab page',1:'homepage',2:'blank page'}
for choice in (0,1,2):
    prefs(lithium={'new_tab_page':choice}); p=d.start('t_privacy',f'http://site.localhost:{P}/')
    d.key('ctrl+t'); time.sleep(1.5); urls=[t['url'] for t in d.tabs()]; d.shot(f'newtab-{choice}')
    want=('chrome://new',f'http://home.localhost:{P}/','chrome://newtab/')[choice]
    title={0:'New Tab',1:'home',2:'New Tab'}[choice]
    check(f'new tabs open the {NAMES[choice]}',any(t['url'].startswith(want) and t['title']==title for t in d.tabs()),[(t['url'],t['title']) for t in d.tabs()])
    # Typing right after opening a tab has to go to the address bar.
    d.typ(f'site.localhost:{P}/typed{choice}'); d.key('Return'); time.sleep(1.5)
    check('  and typing goes to the address bar',any(f'/typed{choice}' in t['url'] for t in d.tabs()),[t['url'] for t in d.tabs()])
    if choice==1:
        HOME.clear(); d.key('ctrl+t'); time.sleep(1); d.key('alt+f'); d.click(930,132); d.shot('container-menu'); d.click(727,199); time.sleep(2); d.shot('container-home')
        check('  also in a container, with its own cookies',len(HOME)==2 and bool(HOME[0]) and not HOME[1],HOME)
    if choice:
        d.key('ctrl+shift+n'); time.sleep(2); check('  but not in Incognito',any(t['url'].startswith('chrome://newtab') for t in d.tabs()),[t['url'] for t in d.tabs()])
    quit(p)
print(fails,'failures'); sys.exit(fails>0)

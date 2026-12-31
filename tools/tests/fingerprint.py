"""Websites get different answers to fingerprinting questions, and no Google sign-in prompt.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/fingerprint.py [chrome binary]"""
import http.server,json,shutil,subprocess,sys,threading,time,urllib.parse
import drive
BIN=sys.argv[1] if len(sys.argv)>1 else drive.OUT+'/chrome'
SEEN={}; EMBED='<iframe src="http://two.localhost:%d/probe?who=%s"></iframe>'
PAGE='''<!doctype html><title>probe</title><script>
const who=%s;
function draw(c){const x=c.getContext('2d');const g=x.createLinearGradient(0,0,200,0);g.addColorStop(0,'#123');g.addColorStop(1,'#fc8');
x.fillStyle=g;x.fillRect(0,0,200,60);x.fillStyle='#06c';x.font='18px sans-serif';x.fillText('Lithium probe 123',4,30);return x;}
function hash(d){let h=0;for(const b of d)h=(Math.imul(h,31)+b)|0;return h;}
function hs(s){return hash(new TextEncoder().encode(s));}
(async()=>{const r={};const mk=(d=document)=>{const c=d.createElement('canvas');c.width=200;c.height=60;return c;};
const c=mk(),x=draw(c);r.url=hs(c.toDataURL());r.urlAgain=hs(c.toDataURL());
const a=x.getImageData(0,0,200,60).data,b=x.getImageData(0,0,200,60).data;r.data=hash(a);r.dataAgain=hash(b);
r.blob=await new Promise(f=>c.toBlob(async v=>f(hash(new Uint8Array(await v.arrayBuffer())))));
const e=mk().getContext('2d').getImageData(0,0,200,60).data;r.empty=e.every(v=>v===0);
const flat=mk(),fx=flat.getContext('2d');fx.fillStyle='rgb(100,100,100)';fx.fillRect(0,0,200,60);
r.off=Math.max(...[...fx.getImageData(0,0,200,60).data].map((v,i)=>i%%4===3?Math.abs(v-255):Math.abs(v-100)));
const o=document.implementation.createHTMLDocument('');const oc=mk(o);draw(oc);r.detached=hs(oc.toDataURL());
r.cores=navigator.hardwareConcurrency;r.memory=navigator.deviceMemory;
const w=new Worker(URL.createObjectURL(new Blob([`const c=new OffscreenCanvas(200,60);const x=c.getContext('2d');x.fillStyle='rgb(9,99,199)';x.fillRect(0,0,200,60);
const d=x.getImageData(0,0,200,60).data;let h=0;for(const b of d)h=(Math.imul(h,31)+b)|0;postMessage([navigator.hardwareConcurrency,h]);`])));
[r.workerCores,r.workerData]=await new Promise(f=>w.onmessage=m=>f(m.data));
{const c=mk(),x=c.getContext('2d');x.fillStyle='rgb(9,99,199)';x.fillRect(0,0,200,60);r.sameAsWorker=hash(x.getImageData(0,0,200,60).data);}
const ac=new OfflineAudioContext(1,4000,44100),osc=ac.createOscillator();osc.connect(ac.destination);osc.start();
const ch=(await ac.startRendering()).getChannelData(0);r.audio=ch.reduce((s,v)=>s+Math.abs(v),0);
const gl=document.createElement('canvas').getContext('webgl');if(gl){gl.getExtension('WEBGL_debug_renderer_info');r.gpu=gl.getParameter(0x9245)+'/'+gl.getParameter(0x9246);}
r.fedcm='IdentityCredential' in window;
if(who.startsWith('google')){const t=u=>fetch(u,{mode:'no-cors'}).then(()=>'open',()=>'blocked');
r.status=await t('https://accounts.google.com/gsi/status');r.iframe=await t('https://accounts.google.com/gsi/iframe/select');r.client=await t('https://accounts.google.com/gsi/client');}
await fetch('/report?'+new URLSearchParams({who,r:JSON.stringify(r)}));})();</script>%s'''
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self,*a): pass
    def do_GET(self):
        u=urllib.parse.urlparse(self.path); q=dict(urllib.parse.parse_qsl(u.query)); body=b''
        if u.path=='/report': SEEN[q['who']]=json.loads(q['r'])
        elif u.path=='/probe':
            w=q['who']; body=(PAGE%(json.dumps(w),EMBED%(P,w+'-frame') if 'embed' in q else '')).encode()
        self.send_response(200); self.send_header('Content-Type','text/html'); self.end_headers(); self.wfile.write(body)
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); P=srv.server_port
threading.Thread(target=srv.serve_forever,daemon=True).start(); drive.display()
prof=drive.S+'/profiles/t_fingerprint'; shutil.rmtree(prof,ignore_errors=True)
def run(pages,*extra):
    log=open(drive.S+'/lithium-run.log','ab')
    urls=[f'http://{h}.localhost:{P}/probe?who={w}'+('&embed=1' if e else '') for h,w,e in pages]
    p=subprocess.Popen([BIN,f'--user-data-dir={prof}','--no-first-run','--no-default-browser-check','--no-sandbox','--password-store=basic','--use-mock-keychain','--window-size=1200,760','--use-angle=swiftshader','--enable-unsafe-swiftshader',*extra,*urls],env=drive.ENV,stdout=log,stderr=log,start_new_session=True)
    want=[w for _,w,_ in pages]+[w+'-frame' for _,w,e in pages if e]
    for _ in range(240):
        if all(w in SEEN for w in want): break
        time.sleep(.25)
    p.terminate(); p.wait(30)
    if missing:=[w for w in want if w not in SEEN]: sys.exit(f'no answer from {missing}')
run([('one','a',True),('one','b',False),('two','c',False),('two','google',False)])
run([('one','box',False)],'--container=Work'); run([('one','later',False)]); run([('one','off',False)],'--disable-features=FingerprintProtection')
S=SEEN; fails=0
def check(what,ok):
    global fails; fails+=not ok; print('ok  ' if ok else 'FAIL',what)
K=('url','data','blob','audio','workerData','detached')
check('two tabs of a site get the same',all(S['a'][k]==S['b'][k] for k in S['a']))
check('another site gets others',all(S['a'][k]!=S['c'][k] for k in K))
check('a frame gets those of the page around it',all(S['a'][k]==S['a-frame'][k] for k in K))
check('the next run gets others',all(S['a'][k]!=S['later'][k] for k in K))
check('containers get others',all(S['a'][k]!=S['box'][k] for k in K))
check('all differ from the true values',all(S[w][k]!=S['off'][k] for w in 'ac' for k in K))
check('asking again changes nothing',all(r['url']==r['urlAgain'] and r['data']==r['dataAgain'] for r in S.values()))
check('workers agree with the page',all(r['cores']==r['workerCores'] and r['workerData']==r['sameAsWorker'] for r in S.values()))
check('empty canvases stay empty',all(r['empty'] for r in S.values()))
check('colors change by one step at most',S['a']['off']<=1 and S['off']['off']==0)
check('processors and memory are plausible',all(min(4,S['off'][k])<=r[k]<=S['off'][k] for r in S.values() for k in('cores','memory')))
check('the graphics card is hidden',all(r.get('gpu')=='WebKit/WebKit WebGL' for w,r in S.items() if w!='off'))
check('no Google sign-in prompt',not S['google']['fedcm'] and S['google']['status']==S['google']['iframe']=='blocked')
print({w:(r['cores'],r['memory'],r.get('gpu'),r['audio']) for w,r in S.items()}); print('button script:',S['google']['client']); print(fails,'failures'); sys.exit(fails>0)

"""Containers keep their data apart. A local server records what each tab sends.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/containers.py [chrome binary]"""
import http.server,json,os,shutil,signal,subprocess,sys,threading,time,urllib.parse
import drive
if len(sys.argv)>1: BIN=sys.argv[1]
else: BIN=drive.OUT+'/chrome'
SEEN={}
PAGE='''<!doctype html><title>%s</title><h1>%s</h1><script>
const who=%s, old=localStorage.getItem('v'), cookie=document.cookie;
if(%s){localStorage.setItem('v',who);document.cookie='v='+who+';max-age=99999;path=/';}
(async()=>{const c=await caches.open('c');const m=await c.match('/k');const cached=m?await m.text():null;
if(%s)await c.put('/k',new Response(who));
await fetch('/report?'+new URLSearchParams({who,local:old,cookie,cached}));})();</script>'''
class H(http.server.BaseHTTPRequestHandler):
    def log_message(self,*a): pass
    def do_GET(self):
        u=urllib.parse.urlparse(self.path); q=dict(urllib.parse.parse_qsl(u.query)); body=b''
        if u.path=='/report': SEEN[q['who']]=q
        elif u.path in('/set','/look'):
            w=q['who']; s='true' if u.path=='/set' else 'false'; body=(PAGE%(w,w,json.dumps(w),s,s)).encode()
        self.send_response(200); self.send_header('Content-Type','text/html'); self.end_headers(); self.wfile.write(body)
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); P=srv.server_port
threading.Thread(target=srv.serve_forever,daemon=True).start()
prof=drive.S+'/profiles/t_containers'; shutil.rmtree(prof,ignore_errors=True)
ARGS=[BIN,f'--user-data-dir={prof}','--no-first-run','--no-default-browser-check','--no-sandbox','--password-store=basic','--use-mock-keychain','--disable-gpu','--window-size=1200,760','--window-position=20,20']
def go(path,who,*extra):
    log=open(drive.S+'/lithium-run.log','ab'); SEEN.pop(who,None)
    p=subprocess.Popen([*ARGS,*extra,f'http://127.0.0.1:{P}/{path}?who={who}'],env=drive.ENV,stdout=log,stderr=log,start_new_session=True)
    for _ in range(400):
        if who in SEEN: return p
        time.sleep(.1)
    print('NO REPORT from',who); return p
bad=0
def check(name,ok,got=''):
    global bad; bad+=not ok; print('ok  ' if ok else 'FAIL',name,got if not ok else '')
def empty(w): r=SEEN.get(w,{'local':'?'}); return r.get('local')=='null' and not r.get('cookie') and r.get('cached')=='null'
def has(w,v): r=SEEN.get(w,{}); return r.get('local')==v and r.get('cookie')=='v='+v and r.get('cached')==v
drive.display()
main=go('set','normal')
go('set','work','--container=Work'); check('Work does not see data of a normal tab',empty('work'),SEEN.get('work'))
go('set','personal','--container=Personal'); check('Personal does not see data of others',empty('personal'),SEEN.get('personal'))
go('look','work2','--container=Work'); check('second Work tab has the data of Work',has('work2','work'),SEEN.get('work2'))
go('look','normal2'); check('normal tab still has its own data',has('normal2','normal'),SEEN.get('normal2'))
go('look','temp','--temporary-container'); check('temporary container starts empty',empty('temp'),SEEN.get('temp'))
drive.shot('containers-tabs')
main.send_signal(signal.SIGTERM); main.wait(30); time.sleep(1)
main=go('look','work3','--container=Work'); check('Work keeps its data after a restart',has('work3','work'),SEEN.get('work3'))
main.send_signal(signal.SIGTERM); main.wait(30)
print('FAILURES:',bad); sys.exit(bool(bad))

"""Tab groups, windows without an opener and about:blank stay in their container.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/container_groups.py"""
import drive as d,http.server,threading,urllib.parse,json,shutil,os,signal,sys
d.D=':78'; d.ENV['DISPLAY']=d.D; d.PORT=9478
SEEN={}; bad=0
class H(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a): pass
    def do_GET(s):
        u=urllib.parse.urlparse(s.path); w=dict(urllib.parse.parse_qsl(u.query)).get('who')
        s.send_response(200); s.send_header('Content-Type','text/html'); s.send_header('Cache-Control','no-store')
        if u.path=='/set' and not s.headers.get('Cookie'): s.send_header('Set-Cookie',f'v={w}; Max-Age=99999')
        s.end_headers()
        if w: SEEN[w]=s.headers.get('Cookie')
        s.wfile.write(f'''<title>{w}</title><a href="/look?who=noopener" target=_blank rel=noopener style="position:fixed;inset:0 0 50% 0;font-size:60px">noopener</a><a href="#" onclick="let w=window.open('about:blank');w.document.write('<img src=/look?who=blank>');return false" style="position:fixed;inset:50% 0 0 0;font-size:60px">blank</a>'''.encode())
srv=http.server.ThreadingHTTPServer(('127.0.0.1',0),H); P=srv.server_port; threading.Thread(target=srv.serve_forever,daemon=True).start()
U=lambda p,w:f'http://localhost:{P}/{p}?who={w}'
def ok(n,c,got=''):
    global bad; bad+=not c; print('ok  ' if c else 'FAIL',n,'' if c else got,flush=True)
prof=d.S+'/profiles/t_container_groups'; shutil.rmtree(prof,ignore_errors=True); os.makedirs(prof+'/Default')
json.dump({'session':{'restore_on_startup':1}},open(prof+'/Default/Preferences','w'))
def stop(p): p.send_signal(signal.SIGTERM); r=p.wait(30); d.time.sleep(.5); ok('quits normally',r==0,r)
def again(*keys):
    SEEN.clear(); [d.key(k) for k in keys]; d.time.sleep(2); return dict(SEEN)
p=d.start('t_container_groups','--container=Work',U('set','work'))
d.click(400,250); d.time.sleep(1); ok('noopener window stays in the container',SEEN.get('noopener')=='v=work',SEEN)
d.key('ctrl+1'); d.click(400,600); d.time.sleep(1); ok('about:blank window stays in the container',SEEN.get('blank')=='v=work',SEEN)
d.key('ctrl+w'); d.key('ctrl+1')
d.sh('xdotool mousemove 240 35 click 3 sleep 0.6 key --delay 80 Down Down Down Return'); d.time.sleep(1.5); d.typ('Shop'); d.key('Return'); d.time.sleep(1)
pref=lambda:json.load(open(prof+'/Default/Preferences')).get('lithium',{}).get('containers',{}).get('saved_tabs')
d.new(U('look','keep')); d.time.sleep(1); d.key('ctrl+1')
d.key('alt+shift+w'); d.time.sleep(1.5); left=[t['title'] for t in d.tabs()]; ok('the group closes','work' not in left,left)
g=again('ctrl+shift+t'); ok('a closed group reopens in its container',g.get('work')=='v=work',g)
d.time.sleep(12); ok('the container of a saved tab is stored',bool(pref()),pref())
stop(p); SEEN.clear()
p=d.start('t_container_groups'); d.key('ctrl+1'); d.key('ctrl+2'); d.time.sleep(1); ok('the group is in its container after a restart',SEEN.get('work')=='v=work',SEEN)
stop(p); print('FAILURES',bad); sys.exit(bool(bad))

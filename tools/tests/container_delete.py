"""Deleting a container erases its data at the next start, once no tab uses it.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/container_delete.py"""
import json,drive as d,glob,shutil,http.server,threading
d.D=':81'; d.ENV['DISPLAY']=d.D; d.PORT=9481; prof=d.S+'/profiles/t_container_delete'; shutil.rmtree(prof,ignore_errors=True)
dirs=lambda:len(glob.glob(prof+'/Default/Storage/ext/*/*'))
class H(http.server.BaseHTTPRequestHandler):
    def log_message(s,*a): pass
    def do_GET(s): s.send_response(200); s.send_header('Set-Cookie','v=1; Max-Age=9999'); s.end_headers(); s.wfile.write(b'x')
srv=http.server.HTTPServer(('127.0.0.1',0),H); threading.Thread(target=srv.serve_forever,daemon=True).start()
p=d.start('t_container_delete','--container=Work',f'http://localhost:{srv.server_port}/'); d.time.sleep(2); p.terminate(); p.wait(20); print('before',dirs())
p=d.start('t_container_delete','about:blank'); d.click(600,300); d.click(1198,68); d.time.sleep(.6); d.click(930,132); d.time.sleep(.8); d.click(727,303); d.time.sleep(1.2); d.click(808,237); d.time.sleep(1); d.key('Return'); d.time.sleep(1.5); p.terminate(); p.wait(20)
names=[c['name'] for c in json.load(open(prof+'/Default/Preferences'))['lithium']['containers']['list']]
print('ok' if 'Work' not in names else 'FAIL','the container is deleted in the dialog',names)
# A recently closed tab keeps the data, so that it can be reopened. Whether the
# Work tab is in that list depends on how the browser quit; forget the list.
shutil.rmtree(prof+'/Default/Sessions')
p=d.start('t_container_delete','about:blank'); end=d.time.time()+15
while dirs() and d.time.time()<end: d.time.sleep(.3)
n=dirs(); p.terminate(); p.wait(20); print('ok' if n==0 else 'FAIL','its data is gone after a restart, once no recently closed tab uses it'); raise SystemExit(n)

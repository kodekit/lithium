"""An extension reaches an app that is registered for Chromium or Chrome only,
which is how KeePassXC and its extension find each other.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/native_messaging.py"""
import hashlib,json,os,shutil,time,drive as d
home=d.S+'/native'; shutil.rmtree(home,ignore_errors=True); ext=home+'/extension'; os.makedirs(ext)
d.ENV.update(HOME=home,XDG_CONFIG_HOME=home+'/.config')
host=home+'/host.py'
open(host,'w').write('#!/usr/bin/python3\nimport sys,struct\nn=sys.stdin.buffer.read(4); m=sys.stdin.buffer.read(struct.unpack("<I",n)[0]); sys.stdout.buffer.write(n+m); sys.stdout.flush()\n'); os.chmod(host,0o755)
ident=''.join(chr(97+int(c,16)) for c in hashlib.sha256(ext.encode()).hexdigest()[:32])
json.dump({'manifest_version':3,'name':'t','version':'1','permissions':['nativeMessaging']},open(ext+'/manifest.json','w'))
open(ext+'/t.html','w').write('<title>wait</title><script src=t.js></script>')
open(ext+'/t.js','w').write('chrome.runtime.sendNativeMessage("org.lithium.test",{a:1},r=>{document.title=r&&r.a==1?"answer":"none: "+chrome.runtime.lastError.message})')
failures=0
for place,origin,want in (('chromium',ident,True),('google-chrome',ident,True),('chromium','a'*32,False),(None,ident,False)):
    shutil.rmtree(home+'/.config',ignore_errors=True); shutil.rmtree(d.S+'/profiles/t_native',ignore_errors=True)
    if place:
        p=f'{home}/.config/{place}/NativeMessagingHosts'; os.makedirs(p)
        json.dump({'name':'org.lithium.test','description':'t','path':host,'type':'stdio','allowed_origins':[f'chrome-extension://{origin}/']},open(p+'/org.lithium.test.json','w'))
    b=d.start('t_native','--load-extension='+ext,'about:blank'); d.new(f'chrome-extension://{ident}/t.html'); time.sleep(2)
    title=[t['title'] for t in d.tabs() if 't.html' in t['url']][0]; b.terminate(); b.wait(20)
    ok=(title=='answer')==want; failures+=not ok
    print('ok  ' if ok else 'FAIL',f'registered for {place}, '+('for this extension' if origin==ident else 'for another extension'),'->',title)
print(failures,'failures'); raise SystemExit(failures)

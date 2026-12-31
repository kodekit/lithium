"""Runs a Linux build of Lithium in a virtual display and drives it like a person.

LITHIUM_OUT is the output directory of the build. LITHIUM_DISPLAY is the virtual
display, so that tests can run side by side. Needs Xvfb, openbox, xdotool and
ImageMagick.
"""
import json,os,subprocess,sys,tempfile,time,urllib.request,urllib.parse
S=os.environ.get('LITHIUM_TEST_DIR') or tempfile.mkdtemp(prefix='lithium-test-')
OUT=os.environ.get('LITHIUM_OUT','out/L')
D=os.environ.get('LITHIUM_DISPLAY',':77'); ENV={**os.environ,'DISPLAY':D,'NO_AT_BRIDGE':'1'}; ENV.pop('DBUS_SESSION_BUS_ADDRESS',None)
PORT=9367+int(D[1:])
def sh(c): return subprocess.run(c,shell=True,env=ENV,capture_output=True,text=True).stdout.strip()
def display():
    if sys.platform=='darwin': return
    if subprocess.run('xdotool getmouselocation',shell=True,env=ENV,capture_output=True).returncode:
        subprocess.Popen(['Xvfb',D,'-screen','0','1400x900x24'],stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,start_new_session=True); time.sleep(1)
        subprocess.Popen(['openbox'],env=ENV,stdout=subprocess.DEVNULL,stderr=subprocess.DEVNULL,start_new_session=True); time.sleep(1)
def start(profile,*args):
    display(); log=open(f'{S}/lithium-run.log','ab')
    p=subprocess.Popen([OUT+'/chrome',f'--user-data-dir={S}/profiles/{profile}','--no-first-run','--no-default-browser-check','--no-sandbox','--password-store=basic',f'--remote-debugging-port={PORT}','--disable-gpu','--window-size=1200,760','--window-position=20,20',*args],env=ENV,stdout=log,stderr=log,start_new_session=True)
    for _ in range(120):
        try: get('/json/version'); break
        except OSError:
            if p.poll() is not None: sys.exit(f'exited with {p.returncode}')
            time.sleep(.5)
    time.sleep(3); return p
def get(path,method='GET'): return json.load(urllib.request.urlopen(urllib.request.Request(f'http://127.0.0.1:{PORT}{path}',method=method),timeout=5))
def tabs(): return [t for t in get('/json/list') if t['type']=='page']
def new(url): return get('/json/new?'+urllib.parse.quote(url,safe=''),'PUT')
def shot(name):
    if sys.platform!='darwin': sh(f'import -window root {S}/shots/{name}.png')  # see launch_test.sh
def click(x,y,b=1): sh(f'xdotool mousemove {x} {y} sleep 0.15 click {b}'); time.sleep(.8)
def key(*k): sh('xdotool key --delay 60 '+' '.join(k)); time.sleep(.7)
def typ(t): sh(f"xdotool type --delay 25 '{t}'"); time.sleep(.5)
os.makedirs(S+'/shots',exist_ok=True); os.makedirs(S+'/profiles',exist_ok=True)

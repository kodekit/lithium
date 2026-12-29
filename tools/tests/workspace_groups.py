"""Deleting a workspace that holds a tab group must not close the browser.
Usage: LITHIUM_OUT=<source>/out/L tools/tests/workspace_groups.py"""
import drive as d,sys,shutil
d.D=':79'; d.ENV['DISPLAY']=d.D; d.PORT=9479; n='t_workspace_groups'
shutil.rmtree(f'{d.S}/profiles/{n}',ignore_errors=True); p=d.start(n,'data:text/html,<title>one</title>1')
def st(w): print(w,'running' if p.poll() is None else f'GONE {p.returncode}',flush=True); p.poll() is None or sys.exit(1)
d.click(35,35); d.key('Up','Return'); d.time.sleep(1); d.typ('Shop'); d.key('Return'); d.time.sleep(1.5); st('workspace')
d.key('alt+shift+p'); d.time.sleep(1); d.typ('grp'); d.key('Return'); d.time.sleep(1); d.key('ctrl+l'); d.typ('data:text/html,plain page'); d.key('Return'); d.time.sleep(1.5); st('group')
d.click(35,35); st('menu2'); d.key('Up','Return'); d.time.sleep(1.2); st('dialog'); d.key('Return'); d.time.sleep(2); st('deleted')
p.terminate(); print('quit',p.wait(20))

"""Prints what macOS stored about the local network access of some apps.
Usage: sudo python3 local_network_entries.py <part of the bundle identifier>..."""
import plistlib,sys
d=plistlib.load(open('/Library/Preferences/com.apple.networkextension.plist','rb')); o=d['$objects']
def v(x,n=0):
    if isinstance(x,plistlib.UID): x=o[x.data]
    if n>4: return '…'
    if isinstance(x,dict):
        if 'NS.objects' in x and 'NS.keys' in x: return {v(k,n+1):v(e,n+1) for k,e in zip(x['NS.keys'],x['NS.objects'])}
        if 'NS.objects' in x: return [v(e,n+1) for e in x['NS.objects']]
        if 'NS.data' in x: return 'data'
        return {k:v(e,n+1) for k,e in x.items() if k!='$class' and e!=plistlib.UID(0)}
    return f'<{len(x)} bytes>' if isinstance(x,bytes) else x
for x in o:
    if isinstance(x,dict):
        m=x.get('SigningIdentifier') or x.get('matchSigningIdentifier')
        if m is not None and any(a.lower() in str(v(m)).lower() for a in sys.argv[1:]): print(v(x))

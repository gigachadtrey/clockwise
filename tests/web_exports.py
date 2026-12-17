# Every Module.cw.<name>() the C side calls must be in the object web/cw_host.js returns.
import re, sys
c = open('web/main_web.c', encoding='utf-8').read()
js = open('web/cw_host.js', encoding='utf-8').read()
called = set(re.findall(r'Module\.cw\.([A-Za-z_]\w*)', c))
given = set(re.findall(r'(\w+)\s*:', js[js.rindex('return {'):]))
missing = sorted(called - given)
print('web host: %d calls, missing: %s' % (len(called), ', '.join(missing) or 'none'))
sys.exit(1 if missing else 0)

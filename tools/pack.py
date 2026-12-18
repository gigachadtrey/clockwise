#!/usr/bin/env python3
"""The character renderers (tools/*_render.m) write their pixels into src/<name>_data.h as a big text array. This moves that
array into res/art/<name>.bin (raw deflate of little-endian 32-bit words) and leaves only the small tables in the header.
Run from the project root after re-rendering a character:  python3 tools/pack.py"""
import glob, os, re, struct, zlib

for path in sorted(glob.glob('src/*_data.h')):
    text = open(path).read()
    m = re.search(r'static const uint32_t (\w+)_W\[(\d+)\] = \{(.*?)\};\n', text, re.S)
    if not m:
        continue
    name, count = m.group(1), int(m.group(2))
    words = [int(x.rstrip('uU'), 0) for x in m.group(3).replace('\n', ' ').split(',') if x.strip()]
    words += [0] * (count - len(words))
    co = zlib.compressobj(9, zlib.DEFLATED, -15)
    packed = co.compress(struct.pack('<%dI' % count, *words)) + co.flush()
    os.makedirs('res/art', exist_ok=True)
    open('res/art/%s.bin' % name.lower(), 'wb').write(packed)
    text = text[:m.start()] + '#define %s_WORDS %du     /* the pixels: res/art/%s.bin */\n#define %s_ZLEN %du\n' % (
        name, count, name.lower(), name, len(packed)) + text[m.end():]
    open(path, 'w').write(text)
    print('%-8s %8d words -> %7d bytes' % (name, count, len(packed)))

NAMES = ['trey', 'circuit', 'pierre', 'rock', 'kai', 'playerz', 'dew', 'maxi', 'aaden']      # the order set_words() in src/core.h uses
h = '/* the character pixel files, in the order cw_blob() numbers them, with their lengths (written by tools/pack.py) */\n'
h += '#pragma once\n#define CW_DAT_LEN %d\n' % os.path.getsize('res/Clockwise.dat')
h += '#define ART_LIST(X) \\\n' + ' \\\n'.join('    X(%d, %s, "res/art/%s.bin", %d)' % (i, n.upper(), n, os.path.getsize('res/art/%s.bin' % n)) for i, n in enumerate(NAMES)) + '\n'
open('src/art_list.h', 'w').write(h)

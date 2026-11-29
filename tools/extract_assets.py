#!/usr/bin/env python3
"""Extract music (mp3), item icons (png) and i18n dictionaries from reference/original_game.html."""
import base64, io, json, os, re, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
html = open(os.path.join(root, 'reference', 'original_game.html'), encoding='utf-8').read()
out = os.path.join(root, 'assets')

def script(id_):
    m = re.search(r'<script[^>]*id="%s"[^>]*>(.*?)</script>' % re.escape(id_), html, re.S)
    return m.group(1) if m else None

for sid, name in [('aud-menu', 'menu.mp3'), ('aud-run', 'run.mp3'), ('aud-bunny', 'bunny.mp3')]:
    t = script(sid).strip()
    if t.startswith('data:'):
        t = t.split(',', 1)[1]
    data = base64.b64decode(t)
    open(os.path.join(out, 'music', name), 'wb').write(data)
    print(name, len(data))

g0 = script('g0')
icons = {'ГП-5': 'gp5', 'ПДФ-6': 'pdf6', 'ГП-7': 'gp7', 'ДП-6М': 'dp6m', 'ap': 'apartment'}
for key, fn in icons.items():
    m = re.search(r'"%s":\s*"data:image/(\w+);base64,([^"]+)"' % re.escape(key), g0)
    raw = base64.b64decode(m.group(2))
    try:
        from PIL import Image
        im = Image.open(io.BytesIO(raw)).convert('RGBA')
        im.save(os.path.join(out, 'icons', fn + '.png'))
        print(fn, im.size)
    except ImportError:
        open(os.path.join(out, 'icons', fn + '.' + m.group(1)), 'wb').write(raw)

src = script('i18n-js')
def obj(name):
    i = src.find('const %s=' % name) + len('const %s=' % name)
    dec = json.JSONDecoder()
    o, _ = dec.raw_decode(src[i:])
    return o
for name, lang in [('DU', 'uk'), ('DE', 'en')]:
    d = obj(name)
    with open(os.path.join(out, 'i18n', lang + '.tsv'), 'w', encoding='utf-8') as f:
        for k, v in d.items():
            k = k.replace('\t', ' ').replace('\n', '\\n'); v = v.replace('\t', ' ').replace('\n', '\\n')
            f.write(k + '\t' + v + '\n')
    print(lang, len(d))

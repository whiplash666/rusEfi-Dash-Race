#!/usr/bin/env python3
"""Compares the frames decoded by tools/test_gif.cpp with PIL (transparent = black). Usage: check_gif.py gif raw_dir"""
import sys
from PIL import Image, ImageSequence

gif, raw = sys.argv[1], sys.argv[2]
bad = 0
for k, f in enumerate(ImageSequence.Iterator(Image.open(gif))):
    rgba = f.convert('RGBA')
    exp = bytearray()
    for r, g, b, a in rgba.getdata():
        v = 0 if a == 0 else ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        exp += v.to_bytes(2, 'little')
    got = open('%s/frame_%02d.raw' % (raw, k), 'rb').read()
    diff = sum(1 for i in range(0, len(exp), 2) if exp[i:i + 2] != got[i:i + 2])
    if diff:
        bad += 1
        print('frame', k, 'differs in', diff, 'pixels')
print('all frames identical' if not bad else '%d frames differ' % bad)
sys.exit(1 if bad else 0)

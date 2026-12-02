#!/usr/bin/env python3
"""Download the frames of a Pixellab character animation into a folder as w0.png, w1.png, ...

usage: fetch_frames.py <character_id> <animation_id> <direction> <out_dir> [count]

The animation id is the uuid in the frame URLs that get_character prints
(.../animations/<animation_id>/<direction>/<n>.png), NOT the animation group id.
Without [count] it downloads frames until the first missing one.
Needs the Pixellab account (owner) id in the environment variable PIXELLAB_OWNER.
"""
import os
import sys
import urllib.request

OWNER = os.environ.get('PIXELLAB_OWNER', '')
URL = 'https://backblaze.pixellab.ai/file/pixellab-characters/{o}/{c}/animations/{a}/{d}/{n}.png'


def main():
    if len(sys.argv) < 5:
        sys.exit(__doc__)
    if not OWNER:
        sys.exit('set PIXELLAB_OWNER to your Pixellab account (owner) id')
    char, anim, direction, out = sys.argv[1:5]
    count = int(sys.argv[5]) if len(sys.argv) > 5 else 64
    os.makedirs(out, exist_ok=True)
    n = 0
    while n < count:
        url = URL.format(o=OWNER, c=char, a=anim, d=direction, n=n)
        try:
            req = urllib.request.Request(url, headers={'User-Agent': 'curl/8.5.0'})   # default python UA gets 403
            data = urllib.request.urlopen(req, timeout=30).read()
        except Exception:
            if len(sys.argv) > 5:
                sys.exit(f'frame {n} missing: {url}')
            break
        with open(os.path.join(out, f'w{n}.png'), 'wb') as f:
            f.write(data)
        n += 1
    print(f'{n} frames -> {out}')


if __name__ == '__main__':
    main()

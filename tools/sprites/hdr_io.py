import re,sys,glob
from PIL import Image
ROOT='src/'
def path(name):
    # headers live in subdirectories of src/ (sprites/dog, games/<game>, ...): find the one with this name
    hits=glob.glob(ROOT+'**/'+name+'.h',recursive=True)
    if len(hits)!=1: raise SystemExit(f'{name}.h: expected exactly one match under {ROOT}, found {hits}')
    return hits[0]
def load(name):
    t=open(path(name)).read()
    pre=re.search(r'constexpr int (\w+)_W',t).group(1)
    g=lambda k:int(re.search(pre+'_'+k+r' = (\d+)',t).group(1))
    w,h,n=g('W'),g('H'),g('FRAMES')
    vals=[int(x,16) for x in re.findall(r'0x([0-9a-fA-F]{2})',t[t.index('PROGMEM'):])]
    rb=(w+7)//8
    fr=[[[ (vals[(f*h+y)*rb+(x>>3)]>>(x&7))&1 for x in range(w)] for y in range(h)] for f in range(n)]
    return pre,w,h,fr,t
def save(name,pre,fr,comment):
    n=len(fr);h=len(fr[0]);w=len(fr[0][0]);rb=(w+7)//8
    o=f'#pragma once\n// {pre}: {n} frames, 1-bit XBM (lit = body), {comment}\n#include <Arduino.h>\n\n'
    o+=f'constexpr int {pre}_W = {w};\nconstexpr int {pre}_H = {h};\nconstexpr int {pre}_FRAMES = {n};\nconst unsigned char {pre}_bits[] PROGMEM = {{\n'
    for f in fr:
        b=[sum(1<<k for k in range(8) if bx*8+k<w and f[y][bx*8+k]) for y in range(h) for bx in range(rb)]
        for i in range(0,len(b),16): o+='  '+', '.join(f'0x{v:02x}' for v in b[i:i+16])+',\n'
    o+='};\n'
    open(path(name),'w').write(o)
def sheet(fr,path,scale=5,cols=None):
    n=len(fr);h=len(fr[0]);w=len(fr[0][0]);cols=cols or n;rows=(n+cols-1)//cols
    im=Image.new('L',(cols*(w*scale+4),rows*(h*scale+4)),90)
    for i,f in enumerate(fr):
        ox,oy=(i%cols)*(w*scale+4),(i//cols)*(h*scale+4)
        for y in range(h):
            for x in range(w):
                v=255 if f[y][x] else 0
                for dy in range(scale):
                    for dx in range(scale): im.putpixel((ox+x*scale+dx,oy+y*scale+dy),v)
    im.save(path)

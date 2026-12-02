from PIL import Image
def conv(paths, lit=170, mid=(140,170), low=(115,140)):
    fr=[]
    for p in paths:
        im=Image.open(p).convert('RGBA'); W,H=im.size; px=im.load(); f=[]
        for y in range(H):
            r=[]
            for x in range(W):
                c=px[x,y]
                if c[3]<128: r.append(0); continue
                v=sum(c[:3])/3
                if v>=lit: r.append(1)
                elif mid[0]<=v<mid[1]: r.append(1 if (x+y)%2==0 else 0)
                elif low[0]<=v<low[1]: r.append(1 if (x%2==0 and y%2==0) else 0)
                else: r.append(0)
            f.append(r)
        fr.append(f)
    pts=[(x,y) for f in fr for y,r in enumerate(f) for x,v in enumerate(r) if v]
    x0=max(min(p[0] for p in pts)-1,0); x1=max(p[0] for p in pts)+2; y0=max(min(p[1] for p in pts)-1,0); y1=max(p[1] for p in pts)+2
    return [[r[x0:x1] for r in f[y0:y1]] for f in fr]

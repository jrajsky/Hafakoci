import sys
from PIL import Image
A='assets/animations/'
def sil(im):
    p=im.load(); return {(x,y) for y in range(im.height) for x in range(im.width) if p[x,y][3]>127}
def best_shift(ref, mov, size):
    best=(-1,0,0)
    for dy in range(-8,9):
        for dx in range(-8,9):
            m={(x+dx,y+dy) for x,y in mov}
            i=len(m&ref); u=len(m|ref); s=i/max(u,1)
            if s>best[0]: best=(s,dy,dx)
    return best
def reg(name,a,b):
    ra=Image.open(A+f'cat_yarn_play/frames_raw/w{a}.png').convert('RGBA'); rb=Image.open(A+f'cat_yarn_play/frames_raw/w{b}.png').convert('RGBA')
    sa,sb=sil(ra),sil(rb); out=[ra]; info=[]
    for i in range(4):
        im=Image.open(A+f'{name}/frames_raw/w{i}.png').convert('RGBA')
        # center crop/pad to 88x88 first
        can=Image.new('RGBA',(88,88),(0,0,0,0)); can.paste(im,(0,(88-im.height)//2)); im=can
        s,dy,dx=best_shift(sa if i<2 else sb, sil(im), 88)
        can=Image.new('RGBA',(88,88),(0,0,0,0)); can.paste(im,(dx,dy)); out.append(can); info.append((round(s,2),dy,dx))
    out.append(rb)
    return out,info
if __name__=='__main__':
    name,a,b=sys.argv[1],int(sys.argv[2]),int(sys.argv[3])
    out,info=reg(name,a,b)
    W=H=88
    sheet=Image.new('RGBA',(len(out)*(W*3+4),H*3),(200,200,200,255))
    for k,o in enumerate(out):
        bg=Image.new('RGBA',(W,H),(255,255,255,255)); bg.alpha_composite(o)
        sheet.paste(bg.resize((W*3,H*3),Image.NEAREST),(k*(W*3+4),0))
    sheet.convert('RGB').save(A+f'{name}/aligned_sheet.png'); print(name,info)

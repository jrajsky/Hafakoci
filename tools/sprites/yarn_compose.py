import sys, os, shutil
sys.path.insert(0, 'tools/sprites')
from PIL import Image
import yarn_reg as R
A='assets/animations/'
def raw(i): return Image.open(A+f'cat_yarn_play/frames_raw/w{i}.png').convert('RGBA')
def inbetween(name,a,b,idx,n):
    sa,sb=R.sil(raw(a)),R.sil(raw(b)); out=[]; info=[]
    for i in idx:
        im=Image.open(A+f'{name}/frames_raw/w{i}.png').convert('RGBA')
        can=Image.new('RGBA',(88,88),(0,0,0,0)); can.paste(im,(0,max(0,(88-im.height)//2))); im=can
        ref=sa if i<n/2 else sb; ms=R.sil(im)
        dy0=max(y for x,y in ref)-max(y for x,y in ms)          # feet / ball on the same floor
        best=(-1,0)
        for dx in range(-10,11):
            m={(x+dx,y+dy0) for x,y in ms}; sc=len(m&ref)/max(1,len(m|ref))
            if sc>best[0]: best=(sc,dx)
        s,dx=best; dy=dy0
        can=Image.new('RGBA',(88,88),(0,0,0,0)); can.paste(im,(dx,dy)); out.append(can); info.append((i,round(s,2),dy,dx))
    print(name,info); return out
SPEC={3:('yarn_t3_4',[0,1],4),7:('yarn_t7_8',[0,1],4),8:('yarn_t8_9',[0,1],4),9:('yarn_t9_10',[0,1],4),13:('yarn_t13_14',[1,2],4),14:('yarn_t14_15_b',[1,3,5],8)}
seq=[]; labels=[]
for r in range(3,17):
    seq.append(raw(r)); labels.append(f'raw{r}')
    if r in SPEC:
        nm,idx,n=SPEC[r]; nxt=r+1
        for k,im in zip(idx,inbetween(nm,r,nxt,idx,n)): seq.append(im); labels.append(f'{nm}.{k}')
for k,im in zip([0,1],inbetween('yarn_t16_3',16,3,[0,1],4)): seq.append(im); labels.append(f'yarn_t16_3.{k}')
d=A+'cat_yarn_v2/frames_raw'; shutil.rmtree(A+'cat_yarn_v2',ignore_errors=True); os.makedirs(d)
for i,im in enumerate(seq): im.save(f'{d}/w{i}.png')
open(A+'cat_yarn_v2/sequence.txt','w').write('\n'.join(f'w{i} = {l}' for i,l in enumerate(labels))+'\n')
print(len(seq),'frames'); print(labels)

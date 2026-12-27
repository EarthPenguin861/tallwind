"""Compare two folders of playtest pictures: compare.py A B. Run with python3 -I."""
import sys,glob,os,numpy as np
from PIL import Image
a,b=sys.argv[1:3]; bad=0
for f in sorted(glob.glob(a+'/pt-*.ppm')):
    n=os.path.basename(f); g=b+'/'+n
    if not os.path.exists(g): print(n,'missing'); bad+=1; continue
    x,y=(Image.open(p).convert('RGB') for p in (f,g))
    if x.size!=y.size: y=y.resize(x.size,Image.LANCZOS)
    x,y=(np.asarray(i,float) for i in (x,y)); d=np.abs(x-y).mean(2); c=np.corrcoef(x.mean(2).ravel(),y.mean(2).ravel())[0,1]; ok=c>.985; bad+=not ok
    print(f"{n[3:-4]:9s} {'ok  ' if ok else 'FAIL'} alike {c:.4f}  mean diff {d.mean():5.2f}/255  off by >24: {100*(d>24).mean():5.2f}%  brightness {x.mean():.1f} {y.mean():.1f}")
print('all alike' if not bad else '%d differ'%bad)

import re
from tables import *
s=open('src.jsfx').read()
s=s.replace('//@TYPES@','\n'.join(' '.join(f'm_tn[{i}]="{types[i][0]}";' for i in range(a,min(24,a+6))) for a in range(0,24,6)))
src=open('../gfxlib/src/glcdfont.c').read()
b=[int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]{2})',src[src.index('font[] PROGMEM'):])]
g=[]
for c in range(32,127):
  v=0
  for j in range(5): v+= (b[c*5+j]&127)<<(7*j)
  g.append(v)
s=s.replace('//@FONT@','\n'.join('f5('+', '.join(map(str,g[i:i+5]))+');' for i in range(0,95,5)))
F=lambda f:', '.join('NO' if v==X else str(v) for v in f)
out=[]
for k,n in enumerate(("fondamentale sur la corde de Mi grave","fondamentale sur la corde de La","fondamentale sur la corde de Re")):
  out.append(f"// --- {n}")
  for t in range(24): out.append(f"shp({k},{t:2d}, {F(forms[k][t])});  // {types[t][0]}")
s=s.replace('//@SHAPES@','\n'.join(out))
s=s.replace('//@OPEN@','// accords ouverts\n'+'\n'.join(f'  vt_add({r}, {t}, {F(f)});  // {N[r]}{tn[t] if t else ""}' for r,t,f in EX))
B=[[13,19,25,31,37,43,49],[0,20,26,32,38,44,50],[1,7,27,33,39,45,51],[2,8,14,34,40,46,52],[3,9,15,21,41,47,53],[4,10,16,22,28,48,54],[5,11,17,23,29,35,55],[6,12,18,24,30,36,42]]
s=s.replace('//@BITS@','m_bit = 16500;\n'+'\n'.join(' '.join(f'm_bit[{r*7+c}]={v};' for c,v in enumerate(row)) for r,row in enumerate(B)))
s=s.replace('//@GFX@',open('gfx.txt').read())
s=s.replace('//@LOGO@',__import__('logo').code())
open('FretChord.jsfx','w').write(s)

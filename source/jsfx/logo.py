# Logo DAFONK : image officielle reduite a 160 px, 40 couleurs, compressee par plages
from PIL import Image
import numpy as np
S=160; BG=(169,207,191)
def code():
    im=Image.open('/home/claude/fc/dafonk.png').convert('RGBA')
    bg=Image.new('RGBA',im.size,BG+(255,)); im=Image.alpha_composite(bg,im).convert('RGB').resize((S,S),Image.BOX if im.size[0]%S==0 else Image.LANCZOS)
    a=np.asarray(im).astype(int)
    q=im.quantize(39,method=Image.MEDIANCUT,dither=Image.NONE); p=np.array(q.getpalette()[:39*3]).reshape(-1,3)
    # couleurs exactes de l'original d'abord, puis nuances de bord
    base=np.array([BG]+[tuple(map(int,c)) for c in {tuple(x) for x in a[S//2]} if (a==np.array(c)).all(-1).sum()>300])
    pal=np.unique(np.vstack([base,p]),axis=0); k=np.where((pal==BG).all(1))[0][0]; pal[[0,k]]=pal[[k,0]]
    idx=((a[:,:,None,:]-pal[None,None])**2).sum(-1).argmin(-1).ravel()
    A='0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz'  # rien que Reaper puisse interpreter
    out='';i=0
    while i<len(idx):
        n=1
        while i+n<len(idx) and idx[i+n]==idx[i] and n<61: n+=1
        out+=A[idx[i]]+A[n]; i+=n
    global last; last=(idx,pal,out,A)
    L=["// ---------------------------------------------------------------- logo DAFONK (160 x 160, couleurs indexees)",
       "function lg_col(i r g b) ( i *= 3; m_lp[i] = r; m_lp[i+1] = g; m_lp[i+2] = b; );",
       "function lg_sym(c) ( c < 58 ? c - 48 : c < 91 ? c - 55 : c - 61; );   // 0-9 A-Z a-z",
       "function lg_row(s) local(k c n)\n(\n  k = 0;\n  loop(strlen(s)/2,\n    c = lg_sym(str_getchar(s, k, 'cu')); n = lg_sym(str_getchar(s, k+1, 'cu'));\n    loop(n, m_lg[lg_n] = c; lg_n += 1; );\n    k += 2;\n  );\n);",
       "function lg_load()\n(\n  m_lp = 21000; m_lg = 22000; lg_n = 0;"]
    for i in range(0,len(pal),6): L.append('  '+' '.join(f'lg_col({j},{pal[j][0]},{pal[j][1]},{pal[j][2]});' for j in range(i,min(i+6,len(pal)))))
    for i in range(0,len(out),200): L.append(f'  lg_row("{out[i:i+200]}");')
    L.append(");")
    L.append('''// reduction par moyenne, refaite seulement quand la taille change
function lg_scale(d) local(x y sx sy x1 y1 x2 y2 r g b n p)
(
  gfx_dest = 1; gfx_setimgdim(1, d, d); gfx_a = 1; gfx_mode = 0;
  y = 0;
  loop(d,
    y1 = floor(y*160/d); y2 = max(y1+1, floor((y+1)*160/d)); x = 0;
    loop(d,
      x1 = floor(x*160/d); x2 = max(x1+1, floor((x+1)*160/d));
      r = 0; g = 0; b = 0; n = 0; sy = y1;
      loop(y2-y1, sx = x1; loop(x2-x1, p = m_lp + m_lg[sy*160+sx]*3; r += p[0]; g += p[1]; b += p[2]; n += 255; sx += 1; ); sy += 1; );
      gfx_x = x; gfx_y = y; gfx_setpixel(r/n, g/n, b/n);
      x += 1;
    );
    y += 1;
  );
  gfx_dest = -1;
);
function logo(x y w) local(d iw ih)
(
  !lg_n ? lg_load();
  d = max(8, floor(w*sc+0.5));
  gfx_getimgdim(1, iw, ih);
  iw != d ? lg_scale(d);
  gfx_a = 1; gfx_mode = 0;
  gfx_blit(1, 1, 0, 0, 0, d, d, cx_(x), cy_(y), d, d);
);''')
    return '\n'.join(L)
if __name__=='__main__':
    c=code(); idx,pal,out,A=last; print(len(pal),len(out))
    Image.fromarray(pal[idx].reshape(S,S,3).astype('uint8')).save('logo160.png')

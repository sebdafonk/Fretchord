X=-99
types=[("M","0 4 7"),("M7","0 4 7 11"),("6","0 4 7 9"),("add9","0 2 4 7"),("M7(9)","0 2 4 7 11"),("6(9)","0 2 4 7 9"),
("m","0 3 7"),("m7","0 3 7 10"),("m6","0 3 7 9"),("m7(9)","0 2 3 7 10"),("m6(9)","0 2 3 7 9"),("m7-5","0 3 6 10"),
("7","0 4 7 10"),("9","0 2 4 7 10"),("sus4","0 5 7"),("7sus4","0 5 7 10"),("aug","0 4 8"),("dim","0 3 6 9"),
("5","0 7"),("m(add9)","0 2 3 7"),("mM7","0 3 7 11"),("7(b9)","0 1 4 7 10"),("7(#9)","0 3 4 7 10"),("7(13)","0 4 7 9 10")]
E="""0 2 2 1 0 0|0 x 1 1 0 x|0 x -1 1 0 x|0 2 2 1 0 2|0 -1 1 -1 0 x|0 -1 -1 -1 0 0
0 2 2 0 0 0|0 2 0 0 0 0|0 x -1 0 0 x|0 2 0 0 0 2|0 x -1 0 0 2|0 x 0 0 -1 x
0 2 0 1 0 0|0 2 0 1 0 2|0 2 2 2 0 0|0 2 0 2 0 0|0 x 2 1 1 0|0 x -1 0 -1 x
0 2 2 x x x|0 2 2 0 0 2|0 2 1 0 0 0|0 2 0 1 0 1|0 2 0 1 0 3|0 x 0 1 2 0"""
A="""x 0 2 2 2 0|x 0 2 1 2 0|x 0 2 2 2 2|x 0 2 4 2 0|x 0 -1 1 0 0|x 0 -1 -1 0 0
x 0 2 2 1 0|x 0 2 0 1 0|x 0 2 2 1 2|x 0 -2 0 0 x|x 0 -2 -1 0 0|x 0 1 0 1 x
x 0 2 0 2 0|x 0 -1 0 0 0|x 0 2 2 3 0|x 0 2 0 3 0|x 0 3 2 2 1|x 0 1 -1 1 x
x 0 2 2 x x|x 0 2 4 1 0|x 0 2 1 1 0|x 0 -1 0 -1 x|x 0 -1 0 1 x|x 0 2 0 2 2"""
D="""x x 0 2 3 2|x x 0 2 2 2|x x 0 2 0 2|x x 0 -1 3 0|x x 0 -1 2 0|x x 0 -1 0 0
x x 0 2 3 1|x x 0 2 1 1|x x 0 2 0 1|x x 0 -2 1 0|x x 0 -2 0 0|x x 0 1 1 1
x x 0 2 1 2|x x 0 -1 1 0|x x 0 2 3 3|x x 0 2 1 3|x x 0 3 3 2|x x 0 1 0 1
x x 0 2 3 x|x x 0 -2 x 0|x x 0 2 2 1|x x 0 -1 1 -1|x x 0 -1 1 1|x x x x x x"""
def P(s): return [[X if v=='x' else int(v) for v in c.split()] for l in s.split('\n') for c in l.split('|')]
forms=[P(E),P(A),P(D)]
N="C C# D D# E F F# G G# A A# B".split()
exc="""C M x 3 2 0 1 0|C add9 x 3 2 0 3 0|C 7 x 3 2 3 1 0|C M7 x 3 2 0 0 0|C 6 x 3 2 2 1 0|C 9 x 3 2 3 3 0|C M7(9) x 3 0 0 0 0|C sus4 x 3 3 0 1 1
G M 3 2 0 0 0 3|G 7 3 2 0 0 0 1|G M7 3 2 0 0 0 2|G 6 3 2 0 0 0 0|G add9 3 2 0 2 0 3|G sus4 3 x 0 0 1 3
F M7 x x 3 2 1 0|B 7 x 2 1 2 0 2|B m7 x 2 0 2 0 2"""
tn=[t[0] for t in types]
EX=[]
for l in exc.split('\n'):
  for c in l.split('|'):
    p=c.split(); EX.append((N.index(p[0]),tn.index(p[1]),[X if v=='x' else int(v) for v in p[2:]]))
OP=[40,45,50,55,59,64]
bad=0
# essential tones = tierce/quarte + 7e/6te/9e colour ; the 5th may be omitted if perfect
def check(lbl,fr,root,t):
  global bad
  iv={int(v) for v in types[t][1].split()}
  got={(OP[i]+f-root)%12 for i,f in enumerate(fr) if f!=X}
  bass=[(OP[i]+f-root)%12 for i,f in enumerate(fr) if f!=X][0]
  miss=(iv-got)-{7}
  fr2=[f for f in fr if f!=X and f!=0]
  span=max(fr2)-min(fr2) if fr2 else 0
  if got-iv or miss or bass!=0 or len([f for f in fr if f!=X])<3: bad+=1;print("ERR",lbl,types[t],fr,got-iv,miss,bass)
if __name__=="__main__":
  for k,base in enumerate((4,9,2)):
    assert len(forms[k])==24
    for t in range(24):
      f=forms[k][t]
      if all(v==X for v in f): print("absent",k,tn[t]);continue
      check("EAD"[k],f,base,t)
      r=[v for v in f if v!=X]
      if max(r)-min(r)>4: print("ecart",k,tn[t],f)
  for r,t,f in EX: check("ouvert "+N[r],f,r,t)
  print("erreurs",bad)

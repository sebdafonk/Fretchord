# Fabrique les images de FretChord a partir des pieces HEXADECA (1x et 2x).
# Il faut Playwright, et le dossier HEXADECA-IHM-assets a cote, sous le nom assets.
from playwright.sync_api import sync_playwright as P
import base64,os
JS=r'''async K=>{
 window.n9=(im,x,y,w,h,s,k=1)=>{const u=U/k,[pl,pt,pr,pb,il,it,ir,ib]=s,R=Math.round,WW=R(w*u)+pl+pr,HH=R(h*u)+pt+pb,c=document.createElement('canvas');c.width=WW;c.height=HH;const q=c.getContext('2d');
  const X=[0,il,WW-ir,WW],Y=[0,it,HH-ib,HH],SX=[0,il,im.width-ir,im.width],SY=[0,it,im.height-ib,im.height];
  for(let j=0;j<3;j++)for(let i=0;i<3;i++)q.drawImage(im,SX[i],SY[j],SX[i+1]-SX[i],SY[j+1]-SY[j],X[i],Y[j],X[i+1]-X[i],Y[j+1]-Y[j]);
  g.drawImage(c,x-pl/u,y-pt/u,WW/u,HH/u)};
 const mk=(w,h)=>{const c=document.createElement('canvas');c.width=w*K;c.height=h*K;g=c.getContext('2d');g.imageSmoothingQuality='high';g.scale(K,K);return c};
 const caps=mk(1000,780);
 // manche 836x480 en (10,10)
 g.save();g.translate(10,10);g.save();g.shadowColor='rgba(0,0,0,.6)';g.shadowBlur=7*K;g.shadowOffsetY=2*K;g.fillStyle='#09090a';rr(0,0,836,480,10);g.fill();g.restore();
 g.strokeStyle='#3e4046';g.lineWidth=1;rr(.5,.5,835,479,10);g.stroke();g.beginPath();g.roundRect(1,1,834,478,9);g.clip();
 const G=(x,w,cs)=>{const q=g.createLinearGradient(x,0,x+w,0);cs.forEach((c,i)=>q.addColorStop(i/(cs.length-1),c));g.fillStyle=q;g.fillRect(x,0,w,480)};
 G(118,8,['#77736a','#e9e6de','#a5a198','#5b574f']);for(let j=1;j<5;j++)G(123+j*142,4,['#3a3b40','#8f9198','#2a2b2f']);
 for(let i=0;i<6;i++){const t=1+i*.7,y=38+i*80,q=g.createLinearGradient(0,y-t/2,0,y+t/2);q.addColorStop(0,'#d8d5cd');q.addColorStop(1,'#6b6860');g.fillStyle=q;g.fillRect(0,y-t/2,836,t)}g.restore();
 n9(IM.key,20,520,60,44,KEY);n9(IM.keyd,130,520,60,44,KEY);n9(IM.pad,240,520,104,60,KEY);n9(IM.bez,410,530,160,160,BEZ,1.35);
 g.drawImage(IM.scr,640,510,34,34);g.drawImage(IM.logo,690,510,44,44);led(760,530,0,'#ffffff',5);
 for(let i=0;i<=10;i++){const a=(135+27*i)*Math.PI/180,d=58;g.strokeStyle='#80828a';g.lineWidth=2.2;g.beginPath();g.moveTo(860+Math.cos(a)*d*.68,570+Math.sin(a)*d*.68);g.lineTo(860+Math.cos(a)*d*.82,570+Math.sin(a)*d*.82);g.stroke()}
 // coeur (Donate) : 28 x 26 en (700,600)
 g.fillStyle='#ff5f6b';g.beginPath();g.moveTo(714,624);g.bezierCurveTo(706,617,701.5,612.5,701.5,607.5);g.bezierCurveTo(701.5,603.5,704.5,601,708,601);g.bezierCurveTo(710.6,601,712.8,602.4,714,604.6);g.bezierCurveTo(715.2,602.4,717.4,601,720,601);g.bezierCurveTo(723.5,601,726.5,603.5,726.5,607.5);g.bezierCurveTo(726.5,612.5,722,617,714,624);g.fill();
 const mask=mk(520,240);
 const glow=(x,y,w,h)=>{g.save();g.shadowColor='rgba(255,255,255,.8)';g.shadowBlur=17*K;g.fillStyle='#fff';rr(x-2.5,y-2.5,w+5,h+5,10);g.fill();g.restore()};
 glow(35,35,60,44);glow(165,35,104,60);
 g.fillStyle='rgba(255,255,255,.2)';rr(12,141,56,38,6);g.fill();rr(92,141,100,53,6);g.fill();
 for(let i=3;i;i--){g.fillStyle='rgba(255,255,255,.13)';g.beginPath();g.arc(230,160,5*(1+.45*i),0,7);g.fill()}g.fillStyle='#fff';g.beginPath();g.arc(230,160,5,0,7);g.fill();
 for(let i=0;i<=10;i++){const a=(135+27*i)*Math.PI/180,d=58;for(const[p,w]of[[.28,6],[1,2.4]]){g.strokeStyle=`rgba(255,255,255,${p})`;g.lineWidth=w;g.beginPath();g.moveTo(400+Math.cos(a)*d*.68,120+Math.sin(a)*d*.68);g.lineTo(400+Math.cos(a)*d*.82,120+Math.sin(a)*d*.82);g.stroke()}}
 // faces allumees de l'aluminium clair : plus de couleur
 g.fillStyle='rgba(255,255,255,.5)';rr(12,191,56,38,6);g.fill();rr(212,179,100,53,6);g.fill();
 const keys=mk(1000,130);g.translate(0,-500);n9(IM.keyL,20,520,60,44,KEY);n9(IM.keydL,130,520,60,44,KEY);n9(IM.padL,240,520,104,60,KEY);
 for(let i=0;i<=10;i++){const a=(135+27*i)*Math.PI/180,d=58;g.strokeStyle='#6f7177';g.lineWidth=2.2;g.beginPath();g.moveTo(860+Math.cos(a)*d*.68,570+Math.sin(a)*d*.68);g.lineTo(860+Math.cos(a)*d*.82,570+Math.sin(a)*d*.82);g.stroke()}
 const out={['keys'+K+'l']:keys.toDataURL(),['caps'+K]:caps.toDataURL(),['mask'+K]:mask.toDataURL()};
 if(K==1){const S=196,c=document.createElement('canvas');c.width=c.height=S*8;const q=c.getContext('2d');q.imageSmoothingQuality='high';for(let i=0;i<61;i++)q.drawImage(IM.film,0,256*i,256,256,(i%8)*S,(i>>3)*S,S,S);out.knob=c.toDataURL();
  { // encodeur clair : 61 positions, repere noir (skinKnobCap de HEXADECA)
   const e=document.createElement('canvas');e.width=e.height=S*8;const q=e.getContext('2d'),d=S*52/116;q.imageSmoothingQuality='high';q.strokeStyle='#101114';q.lineWidth=3.2*d/52;
   for(let i=0;i<61;i++){const x=(i%8)*S,y=(i>>3)*S;q.drawImage(IM.knobL,x,y,S,S);const a=(-135+4.5*i)*Math.PI/180,c=d*28/52*.66,X=x+S/2,Y=y+S/2-d*28/52*.17,u=Math.sin(a),v=-Math.cos(a);q.beginPath();q.moveTo(X+u*c*.34,Y+v*c*.34);q.lineTo(X+u*c*.9,Y+v*c*.9);q.stroke()}out.knobl=e.toDataURL()}
  { // aluminium brosse clair (brush de HEXADECA)
   const e=document.createElement('canvas');e.width=2664;e.height=1715;const q=e.getContext('2d');q.fillStyle='#b6b8bb';q.fillRect(0,0,2664,1715);let s=16;const r=()=>(s=(s*48271)%2147483647)/2147483647,t=k=>{const v=r()-.5;q.fillStyle=`rgba(${v>0?'255,255,255':'0,0,0'},${Math.abs(v)*k})`};
   for(let y=0;y<1715;y+=1.6){t(.15);q.fillRect(0,y,2664,1.6);for(let i=0;i<6;i++){const l=80+r()*520,x=-l/2+r()*2664;t(.16);q.fillRect(x,y,l,1.2)}}
   const G=q.createLinearGradient(0,0,0,1372);G.addColorStop(0,'rgba(255,255,255,.09)');G.addColorStop(1,'rgba(255,255,255,0)');q.fillStyle=G;q.fillRect(0,0,2664,1715);
   const f=document.createElement('canvas');f.width=1600;f.height=1030;const h=f.getContext('2d');h.imageSmoothingQuality='high';h.drawImage(e,0,0,1600,1030);out.panell=f.toDataURL()}
  const b=document.createElement('canvas');b.width=1600;b.height=1030;const r=b.getContext('2d');r.imageSmoothingQuality='high';r.drawImage(IM.bg,0,0,2664,1715,0,0,1600,1030);out.panel=b.toDataURL()}
 return out}'''
with P() as p:
 b=p.chromium.launch(args=['--allow-file-access-from-files']);g=b.new_page();g.goto('file://'+os.path.abspath('pieces.html')+'')
 g.evaluate("draw({accent:'#ffab45',glass:'#16100a',view:0})")
 for K in(1,2):
  for k,v in g.evaluate(JS,K).items(): open(f'fretchord_{k}.png','wb').write(base64.b64decode(v.split(',')[1]))
from PIL import Image
for n in('panel','panell'):Image.open(f'fretchord_{n}.png').convert('RGB').save(f'fretchord_{n}.png')

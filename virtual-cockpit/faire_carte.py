# Fabrique virtualcockpit_carte.bin avec les fichiers du jeu de Jeff : relief, immeubles, vue satellite, icônes de la carte.
# Usage : python faire_carte.py <dossier des images sorties par vicerpf> <sortie>
import sys,glob,os,struct,io,numpy as np
from PIL import Image
D,S=sys.argv[1:3];PAS,X0,Y0=12,-13312,11264          # calés sur les tours de map_buildings (écart médian 2 m en hauteur)
def lire(n): return np.asarray(Image.open(glob.glob(f'{D}/gd/{n}/**/heightmap.png',recursive=True)[0])).astype(np.float32)*.010666-296.07
haut,sol=lire('03d53dd9260fd29d'),lire('8aee074c8ae1de08');H,L=sol.shape;assert (H,L)==(1748,1536)
def flou(a,r):                                          # moyenne sur un carré de 2r+1 points
    for x in (0,1):
        c=np.cumsum(np.pad(a.astype(np.float64),[(r+1,r) if k==x else (0,0) for k in (0,1)],'edge'),x);n=c.shape[x];a=(np.take(c,range(2*r+1,n),x)-np.take(c,range(n-2*r-1),x))/(2*r+1)
    return a
bati=np.clip(haut-sol,0,255);bati[(bati<3)|(sol<-1.5)]=0
mer=sol<=0;ville=flou((bati>0)*1.,5);large=flou(mer*1.,4)
gy,gx=np.gradient(sol,PAS);ombre=np.clip(1+(-gx*.75-gy*-.75)*1.6,.62,1.35);pente=np.hypot(gx,gy)
assert abs(flou(np.eye(9),1)[4,4]-1/3)<1e-6 and flou(sol,3).shape==sol.shape
rng=np.random.default_rng(6);bruit=sum(flou(rng.standard_normal((H,L)),r)*r*k for r,k in ((1,.5),(4,.7),(14,1.)))
bruit=np.clip(bruit/bruit.std(),-2,2)/2
def mel(a,b,t): t=np.clip(t,0,1)[...,None];return a*(1-t)+b*t
c=lambda *v:np.array(v,np.float32)
t=mel(np.broadcast_to(c(74,88,52),(H,L,3)),c(48,66,40),.5+bruit*.7);t=mel(t,c(122,116,82),(bruit-.35)*1.6);t=mel(t,c(112,104,92),(pente-.45)*2.5)
t=mel(t,c(126,123,114),ville*2.2);t=mel(t,c(222,206,168),(large*4-.7)*(sol<3.2)*(ville<.35))
t*=ombre[...,None]
p=-sol;m=mel(np.broadcast_to(c(128,190,180),(H,L,3)),c(48,128,146),p/7);m=mel(m,c(20,62,94),(p-5)/30);m=mel(m,c(12,38,66),(p-40)/120)
sat=np.where(mer[...,None],m,t);sat=np.clip(sat+bruit[...,None]*np.where(mer,2,7)[...,None],0,255).astype(np.uint16)
sat=(sat[...,0]>>3<<11)|(sat[...,1]>>2<<5)|(sat[...,2]>>3)
def joaat(s):
    h=0
    for o in s.encode(): h=(h+o)&0xffffffff;h=(h+(h<<10))&0xffffffff;h^=h>>6
    h=(h+(h<<3))&0xffffffff;h^=h>>11;return (h+(h<<15))&0xffffffff
assert joaat('blip_house')==0x9386A142                   # numéro connu par la documentation de VISE
ic={}
for f in glob.glob(f'{D}/tx/blips/**/*.png',recursive=True):
    n=os.path.basename(f)[:-4]
    if n.startswith(('blip_emoji','blip_psi','blip_arcade','blip_payment','blip_picker','blip_app')) and n not in ('blip_app_contacts','blip_app_setting'): continue
    im=Image.open(f).convert('RGBA')
    if max(im.size)>64: im.thumbnail((64,64))
    b=io.BytesIO();im.save(b,'PNG',optimize=True);ic[joaat(n)]=b.getvalue()
# Les portraits des contacts : images rondes de 128 points de l'interface, nommées par leur code. On écarte les pictogrammes : presque vides ou de peu de couleurs.
nb=0
for f in glob.glob(f'{D}/tt/tout/ttdb_ui.ttpf/*.png'):
    im=Image.open(f)
    if im.size!=(128,128): continue
    im=im.convert('RGBA')
    px=np.asarray(im);px=px[px[...,3]>200]
    if len(px)<4000 or (len(px)<9800 and len(np.unique(px[:,:3]>>3,axis=0))<250): continue
    k=int(os.path.basename(f)[:-4],16);h=(k^k>>32)&0xFFFFFFFF;assert h not in ic
    fond=Image.new('RGB',im.size,(9,11,14));fond.paste(im,(0,0),im);b=io.BytesIO();fond.resize((96,96),Image.LANCZOS).save(b,'JPEG',quality=86);ic[h]=b.getvalue();nb+=1
print(nb,'portraits')
with open(S,'wb') as o:
    o.write(struct.pack('<4s2i3f',b'VCC1',L,H,X0,Y0,PAS));o.write(np.clip(sol*10,-32000,32000).astype('<i2').tobytes());o.write(bati.astype(np.uint8).tobytes());o.write(sat.astype('<u2').tobytes())
    o.write(struct.pack('<i',len(ic)))
    for h in sorted(ic): o.write(struct.pack('<2I',h,len(ic[h])));o.write(ic[h])
print(len(ic),'icônes,',os.path.getsize(S)//1024,'Ko')
r=((sat>>11)<<3).astype(np.uint8),((sat>>5&63)<<2).astype(np.uint8),((sat&31)<<3).astype(np.uint8);im=Image.fromarray(np.dstack(r));im.crop((250,60,1450,1700)).resize((900,1230)).save(f'{D}/sat.png');im.crop((900,600,1450,1150)).resize((1100,1100)).save(f'{D}/sat2.png')

# Range les icônes 3D des voitures (modeles/icones.pkl) dans virtualcockpit_carte.bin, à la place des précédentes. À relancer après faire_carte.py ou icones_autos.py.
import pickle,struct
F='virtualcockpit_carte.bin';E='<4s2i3f'
def joaat(s):
    h=0
    for o in s.encode(): h=(h+o)&0xffffffff;h=(h+(h<<10))&0xffffffff;h^=h>>6
    h=(h+(h<<3))&0xffffffff;h^=h>>11;return (h+(h<<15))&0xffffffff
assert joaat('blip_house')==0x9386A142
D=pickle.load(open('modeles/icones.pkl','rb'));b=open(F,'rb').read();_,L,H,*_=struct.unpack_from(E,b);p=struct.calcsize(E)+L*H*5;n,=struct.unpack_from('<i',b,p);tete=b[:p];p+=4;ic={}
for _ in range(n): h,t=struct.unpack_from('<2I',b,p);ic[h]=b[p+8:p+8+t];p+=8+t
assert p==len(b)
neuf={joaat(f'vc_{v}_0x{k}'):q for k,(_,a,c) in D.items() for v,q in(('auto',a),('plan',c))};assert len(neuf)==2*len(D),'deux voitures au même numéro'
# Un numéro déjà pris par une icône du jeu serait une erreur ; pris par une icône de voiture d'avant, il est remplacé.
for h in neuf: assert h not in ic or ic[h][:4]==b'\x89PNG' and struct.unpack('>I',ic[h][16:20])[0]==152,hex(h)
ic.update(neuf);assert len(ic)<5000 and all(len(q)<200000 for q in neuf.values())
with open(F,'wb') as o:
    o.write(tete+struct.pack('<i',len(ic)))
    for h in sorted(ic): o.write(struct.pack('<2I',h,len(ic[h]))+ic[h])
print(len(neuf),'icônes de voitures,',len(ic),'en tout,',p//1024,'->',sum(map(len,ic.values()))//1024+len(tete)//1024,'Ko')

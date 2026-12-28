import json,struct,numpy as np
T={5120:np.int8,5121:np.uint8,5122:np.int16,5123:np.uint16,5125:np.uint32,5126:np.float32};N={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4,'MAT4':16}
class Glb:
    def __init__(s,f):
        b=open(f,'rb').read();n=struct.unpack_from('<I',b,12)[0];s.j=json.loads(b[20:20+n]);s.b=b[28+n:]
    def lire(s,i):
        a=s.j['accessors'][i];v=s.j['bufferViews'][a['bufferView']];t=np.dtype(T[a['componentType']]);k=N[a['type']];o=v.get('byteOffset',0)+a.get('byteOffset',0);p=v.get('byteStride') or t.itemsize*k
        r=np.lib.stride_tricks.as_strided(np.frombuffer(s.b,np.uint8,offset=o)[:(a['count']-1)*p+t.itemsize*k].copy(),(a['count'],t.itemsize*k),(p,1)) if a['count'] else np.zeros((0,t.itemsize*k),np.uint8)
        r=np.ascontiguousarray(r).view(t).reshape(-1,k)
        return r/np.iinfo(t).max if a.get('normalized') else r
    def morceaux(s):
        for m in s.j['meshes']:
            for p in m['primitives']: yield m.get('name',''),s.j['materials'][p['material']] if 'material' in p else {},p
    def monde(s):
        # Matrice de chaque nœud dans le repère du modèle.
        n=s.j['nodes'];R={}
        def loc(k):
            if 'matrix' in k: return np.array(k['matrix'],float).reshape(4,4).T
            x,y,z,w=k.get('rotation',[0,0,0,1]);r=np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])*np.array(k.get('scale',[1,1,1]))
            m=np.eye(4);m[:3,:3]=r;m[:3,3]=k.get('translation',[0,0,0]);return m
        def va(i,m): R[i]=m@loc(n[i]);[va(c,R[i]) for c in n[i].get('children',[])]
        e={c for k in n for c in k.get('children',[])};[va(i,np.eye(4)) for i in range(len(n)) if i not in e];return R
v3=lambda a:np.stack([a[...,0],-a[...,2],a[...,1]],-1)   # vers le repère du jeu : x droite, y avant, z haut
def groupes(x,t):
    # Numéro de morceau de chaque sommet : deux sommets au même endroit sont soudés.
    _,k=np.unique(x.round(4),axis=0,return_inverse=True);k=k.ravel();T=k[t];c=np.arange(k.max()+1)
    while True:
        m=c[T].min(1);o=c.copy()
        for i in range(3): np.minimum.at(c,T[:,i],m)
        c=c[c]
        if (o==c).all(): return c[k]

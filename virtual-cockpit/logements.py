# Les parties du compteur vraiment libres dans chaque voiture : les cercles et barrettes d'origine en relief le coupent en plusieurs écrans.
# Lit le jeu, écrit modeles/logements/<clé>.npz : la hauteur du relief devant l'écran (m), par cases de 1 mm.
import sys;from avances import *
PAS=.001
def relief(f,m,bord,loin=.07):
    x0,y0,z0,l,r,i=m[:6];a=np.radians(i);h=l*r/100;C=np.array([x0,y0,z0]);haut=np.array([0,np.sin(a),np.cos(a)]);vers=np.array([0,-np.cos(a),np.sin(a)])
    gx,gy=np.meshgrid(np.arange(-l/2,l/2,PAS)+PAS/2,h/2-np.arange(0,h,PAS)-PAS/2);D=dedans(np.c_[(bord[:,0]-.5)*l,(.5-bord[:,1])*h],gx,gy);Z=np.full(gx.shape,-1.);g=Glb(f);j=g.j;W=g.monde()
    for k,n in enumerate(j['nodes']):
        if 'mesh' not in n or 'steering' in (n.get('name') or ''): continue
        for p in j['meshes'][n['mesh']]['primitives']:
            if 'indices' not in p or ('material' in p and j['materials'][p['material']].get('alphaMode')=='BLEND'): continue
            x=g.lire(p['attributes']['POSITION']).astype(float);x=v3(x) if 'skin' in n else v3((W[k]@np.c_[x,np.ones(len(x))].T).T[:,:3])
            q=np.stack([x[:,0]-x0,(x-C)@haut,(x-C)@vers],-1);T=q[g.lire(p['indices']).reshape(-1,3).astype(int)];b,c=T.min(1),T.max(1)
            for t in T[(c[:,2]>.001)&(c[:,2]<loin)&(c[:,0]>-l/2)&(b[:,0]<l/2)&(c[:,1]>-h/2)&(b[:,1]<h/2)]:
                A=(t[1,0]-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(t[1,1]-t[0,1])
                if abs(A)<1e-10: continue
                u0,u1=(int(max((t[:,0].min()+l/2)/PAS-1,0)),int((t[:,0].max()+l/2)/PAS)+2);v0,v1=(int(max((h/2-t[:,1].max())/PAS-1,0)),int((h/2-t[:,1].min())/PAS)+2);s=np.s_[v0:v1,u0:u1];X_,Y=gx[s],gy[s]
                w1=((X_-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(Y-t[0,1]))/A;w2=((t[1,0]-t[0,0])*(Y-t[0,1])-(X_-t[0,0])*(t[1,1]-t[0,1]))/A;w0=1-w1-w2;Z[s]=np.where((w0>=0)&(w1>=0)&(w2>=0),np.maximum(Z[s],w0*t[0,2]+w1*t[1,2]+w2*t[2,2]),Z[s])
    return D,Z
def un(k,m,b):
    f=f'modeles/tmp_{k}.glb'
    try:
        subprocess.run([X,'catalog','glb',G,'vehicle',k,'-o',f],capture_output=True,timeout=120);D,Z=relief(f,m,b);np.savez_compressed(f'modeles/logements/{k}.npz',D=D,Z=Z.astype(np.float32));return k,None
    except Exception as e: return k,repr(e)[:90]
    finally:
        if os.path.exists(f): os.remove(f)
if __name__=='__main__':
    os.makedirs('modeles/logements',exist_ok=True);L=[(k,*v) for k,v in table().items() if len(sys.argv)<2 or k in sys.argv[1:]]
    with ThreadPoolExecutor(4) as e: R=list(e.map(lambda t:un(*t),L))
    print(len(R),'voitures',[r for r in R if r[1]])

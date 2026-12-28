# De combien l'écran 3D doit avancer vers le conducteur pour passer devant les cercles d'origine, voiture par voiture. Lit le jeu, écrit modeles/avances.json.
import json,os,re,subprocess,sys,glob,numpy as np
from concurrent.futures import ThreadPoolExecutor
from glb import *
X=os.path.abspath(glob.glob('../vicerpf/cli/*/vicerpf.exe')[0]);G='M:/Games/Grand Theft Auto VI/Game';PARTS=(.9,.94,.96,.97,.98,.99,.995,.998);LOIN=.04   # au-delà de 4 cm c'est le volant ou une manette
def table():
    s=open('modeles/compteurs-bruts.luau',encoding='utf8').read()   # les formes lues dans le jeu, avant la découpe
    return {k.lower():([float(a) for a in m.split(',') if a.strip()],np.array([[float(v) for v in q.split(',')] for q in b.split(';')])) for k,m,b,z in re.findall(r'\["0x(\w+)"\] = \{([^"]*)"([^"]*)"([^}]*)\}',s) if '{' not in z}
def dedans(P,x,y):
    o=np.zeros(x.shape,bool)
    for p,q in zip(P,np.roll(P,1,0)):
        with np.errstate(divide='ignore',invalid='ignore'): o^=((p[1]>y)!=(q[1]>y))&(x<(q[0]-p[0])*(y-p[1])/(q[1]-p[1])+p[0])
    return o
def avance(f,m,bord):
    x0,y0,z0,l,r,i=m[:6];a=np.radians(i);h=l*r/100;C=np.array([x0,y0,z0]);haut=np.array([0,np.sin(a),np.cos(a)]);vers=np.array([0,-np.cos(a),np.sin(a)])
    P=np.c_[(bord[:,0]-.5)*l,(.5-bord[:,1])*h];P=P*(1-.02/np.array([l,h]))   # 1 cm de moins au bord : l'encadrement ne compte pas
    pas=.002;gx,gy=np.meshgrid(np.arange(-l/2,l/2,pas),np.arange(-h/2,h/2,pas));D=dedans(P,gx,gy);Z=np.full(gx.shape,-1.)
    g=Glb(f);j=g.j;W=g.monde()
    for k,n in enumerate(j['nodes']):
        if 'mesh' not in n: continue
        for p in j['meshes'][n['mesh']]['primitives']:
            if 'indices' not in p or ('material' in p and j['materials'][p['material']].get('alphaMode')=='BLEND'): continue
            x=g.lire(p['attributes']['POSITION']).astype(float);x=v3(x) if 'skin' in n else v3((W[k]@np.c_[x,np.ones(len(x))].T).T[:,:3])
            q=np.stack([x[:,0]-x0,(x-C)@haut,(x-C)@vers],-1);T=q[g.lire(p['indices']).reshape(-1,3).astype(int)];b,c=T.min(1),T.max(1)
            for t in T[(c[:,2]>.0005)&(c[:,2]<LOIN)&(c[:,0]>-l/2)&(b[:,0]<l/2)&(c[:,1]>-h/2)&(b[:,1]<h/2)]:
                A=(t[1,0]-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(t[1,1]-t[0,1])
                if abs(A)<1e-9: continue
                u=np.maximum(((t[:,:2].min(0)+[l/2,h/2])/pas).astype(int),0);v=np.ceil((t[:,:2].max(0)+[l/2,h/2])/pas).astype(int)+1;s=np.s_[u[1]:v[1],u[0]:v[0]];X_,Y=gx[s],gy[s]
                w1=((X_-t[0,0])*(t[2,1]-t[0,1])-(t[2,0]-t[0,0])*(Y-t[0,1]))/A;w2=((t[1,0]-t[0,0])*(Y-t[0,1])-(X_-t[0,0])*(t[1,1]-t[0,1]))/A;w0=1-w1-w2
                z=w0*t[0,2]+w1*t[1,2]+w2*t[2,2];Z[s]=np.where((w0>=0)&(w1>=0)&(w2>=0),np.maximum(Z[s],z),Z[s])
    z=np.sort(Z[D]);return [round(float(max(z[min(int(len(z)*p),len(z)-1)],0)),4) for p in PARTS] if len(z) else [0.]*len(PARTS)
def faire(k,m,b):
    f=f'modeles/tmp_{k}.glb'
    try:
        subprocess.run([X,'catalog','glb',G,'vehicle',k,'-o',f],capture_output=True,timeout=120);return k,avance(f,m,b)
    except Exception as e: return k,repr(e)[:90]
    finally:
        if os.path.exists(f): os.remove(f)
if __name__=='__main__':
    T=table();L=[(k,*v) for k,v in T.items() if len(sys.argv)<2 or k in sys.argv[1:]];R={}
    with ThreadPoolExecutor(4) as e:
        for n,(k,a) in enumerate(e.map(lambda t:faire(*t),L)):
            R[k]=a
            if len(L)<9 or not isinstance(a,list): print(k,a)
    if len(sys.argv)<2: json.dump(R,open('modeles/avances.json','w'),indent=0)
    V=[a for a in R.values() if isinstance(a,list)];print(len(R),'voitures,',len(R)-len(V),'échecs, avance en mm :',*('\n  %g %% dégagés : %s'%(p*100,np.percentile(np.array(V)[:,i]*1000,[0,25,50,75,90,100]).round(1)) for i,p in enumerate(PARTS)))

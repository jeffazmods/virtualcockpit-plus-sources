# Taille l'écran 3D de chaque voiture dans l'ouverture vraiment libre (logements.py) : un seul écran, ou trois quand des cercles d'origine le séparent.
import sys,json,numpy as np
from avances import table,dedans
SEUIL=.003;MM=1000
def disque(m,r,dilate):   # érosion ou dilatation par un disque de r mm
    r=max(r,0);k=int(np.ceil(r))+1;p=np.pad(m if dilate else ~m,k,constant_values=not dilate);y,x=np.ogrid[-k:k+1,-k:k+1];d=(x*x+y*y<=r*r).astype(float);s=(p.shape[0]+2*k,p.shape[1]+2*k)
    c=np.fft.irfft2(np.fft.rfft2(p,s)*np.fft.rfft2(d,s),s)[k:k+p.shape[0],k:k+p.shape[1]]>.5;c=c[k:-k,k:-k];return c if dilate else ~c
def morceaux(m):
    m=m.copy();R=[]
    while m.any():
        y,x=np.argwhere(m)[0];z=np.zeros_like(m);z[y,x]=True
        while True:
            n=z.copy();n[1:]|=z[:-1];n[:-1]|=z[1:];n[:,1:]|=z[:,:-1];n[:,:-1]|=z[:,1:];n&=m
            for _ in range(6): n[1:]|=n[:-1];n[:-1]|=n[1:];n[:,1:]|=n[:,:-1];n[:,:-1]|=n[:,1:];n&=m
            if (n==z).all(): break
            z=n
        R.append(z);m&=~z
    return sorted(R,key=lambda a:-a.sum())
def tour(m):   # contour extérieur, en mm depuis le coin haut gauche
    p=np.pad(m,1);E={}
    for y,x in np.argwhere(p):
        if not p[y-1,x]: E.setdefault((x,y),[]).append((x+1,y))
        if not p[y,x+1]: E.setdefault((x+1,y),[]).append((x+1,y+1))
        if not p[y+1,x]: E.setdefault((x+1,y+1),[]).append((x,y+1))
        if not p[y,x-1]: E.setdefault((x,y+1),[]).append((x,y))
    B=[]
    while E:
        a=next(iter(E));b=[a];c=a
        while c in E:
            q=E[c].pop();
            if not E[c]: del E[c]
            c=q
            if c==a: break
            b.append(c)
        B.append(np.array(b,float)-1)
    return max(B,key=len)
def lisse(p,s=4.,e=.45):   # moyenne glissante le long du contour, puis le moins de points possible
    d=np.hypot(*np.diff(np.vstack([p,p[:1]]),axis=0).T);t=np.r_[0,d.cumsum()];n=max(int(t[-1]),40);u=np.arange(n)*t[-1]/n;q=np.c_[[np.interp(u,t,np.r_[p[:,i],p[0,i]]) for i in(0,1)]].T
    k=np.exp(-.5*(np.minimum(np.arange(n),n-np.arange(n))/s)**2);k/=k.sum();q=np.fft.irfft(np.fft.rfft(q,axis=0)*np.fft.rfft(k)[:,None],n,axis=0)
    def simple(p):
        if len(p)<3: return p
        a,b=p[0],p[-1];v=b-a;l=np.hypot(*v);w=np.abs(v[0]*(p[:,1]-a[1])-v[1]*(p[:,0]-a[0]))/l if l>1e-9 else np.hypot(*(p-a).T);i=w.argmax()
        return np.vstack([simple(p[:i+1])[:-1],simple(p[i:])]) if w[i]>e else np.array([a,b])
    j=n//2;return np.vstack([simple(q[:j+1])[:-1],simple(np.vstack([q[j:],q[:1]]))[:-1]])
def inscrit(m,x0,x1):   # le plus grand cercle libre dont le centre est entre ces deux colonnes
    a,b=5.,min(m.shape)/2+2;c=None
    while b-a>.4:
        r=(a+b)/2;z=disque(m,r,False);z[:,:int(x0)]=False;z[:,int(x1):]=False
        if z.any(): a=r;c=np.argwhere(z).mean(0)[::-1]+.5
        else: b=r
    return (c[0],c[1],a) if c is not None else None
def boucher(D,Z):   # le moyeu d'une aiguille ou une vis ne coupe pas un écran : il ne compte pas comme relief
    libre=D&(Z<SEUIL)
    for m in morceaux(D&~libre):
        y,x=np.where(m)
        if m.sum()<.02*D.sum() and max(np.ptp(x),np.ptp(y))<26 and (D|~m).all() and D[max(y.min()-2,0):y.max()+3,max(x.min()-2,0):x.max()+3].all(): libre|=m
    return libre
def rayon(m): z=inscrit(m,0,m.shape[1]);return z[2] if z else 0
def recul(Z,m): return max(.0015,round(float(np.quantile(Z[m],.997))+.0007,4))   # juste devant ce qui reste dans l'ouverture
def trois(D,Z,l):
    libre=boucher(D,Z);H,L=D.shape;g,d=inscrit(libre,0,L*.4),inscrit(libre,L*.6,L)
    if not g or not d or min(g[2],d[2])<.22*H or abs(g[2]-d[2])>.12*g[2] or abs(g[1]-d[1])>.12*H: return None
    Y,X=np.mgrid[0:H,0:L]+.5
    # Un vrai cercle d'origine le borde du côté du milieu : du relief juste au-delà du rayon, sur au moins un tiers de ce côté.
    for x,y,r in(g,d):
        s=1 if x<L/2 else -1;n=0
        for t in np.linspace(-1.1,1.1,45):
            for q in np.arange(r-1,r+14,1.):
                u,v=int(x+s*np.cos(t)*q),int(y+np.sin(t)*q)
                if 0<=u<L and 0<=v<H and Z[v,u]>=SEUIL: n+=1;break
        if n<45*.4: return None
    c=libre.copy()
    for x,y,r in(g,d): c&=np.hypot(X-x,Y-y)>r+5
    c&=(X>g[0])&(X<d[0]);c=disque(disque(c,7,False),7,True)&c
    mi=(g[0]+d[0])/2;c=sorted((m for m in morceaux(c) if m[:,int(mi)-3:int(mi)+3].any()),key=lambda m:-rayon(m))
    if not c or rayon(c[0])<.19*H: return None
    return g,d,c[0]
PLACE=460/530   # largeur sur hauteur de ce que l'écran central montre (dessin.h, en trois écrans)
def boite(P,H,L):   # la plus grande place de ces proportions dans l'écran central, sans toucher son encadrement
    y,x=np.mgrid[0:H,0:L]+.5;m=disque(dedans(P,x,y),30*L/1440,False);I=np.pad(m.cumsum(0).cumsum(1),((1,0),(1,0)));b=(0,0,0,0)
    for w in range(12,L):
        h=int(np.ceil(w/PLACE))
        if h>=H: break
        S=I[h:,w:]-I[:-h,w:]-I[h:,:-w]+I[:-h,:-w];o=np.argwhere(S>=w*h*.996)
        if not len(o): break
        c=o[np.abs(o-o.mean(0)).sum(1).argmin()];b=(int(c[1]),int(c[0]),int(c[1])+w,int(c[0])+h)
    return b
def tailler(k,m,bord):
    f=np.load(f'modeles/logements/{k}.npz');D,Z=f['D'],f['Z'];l,r=m[3],m[5-1]/100;t=trois(D,Z,l);H,L=D.shape
    if t:
        g,d,c=t;Y,X=np.mgrid[0:H,0:L]+.5;P=lisse(tour(disque(c,1,False)));b=boite(P,H,L)
        if (b[2]-b[0])*1440/L>.42*460: return dict(k=k,n=3,g=g,d=d,centre=P,boite=b,H=H,L=L,avance=recul(Z,c|(np.hypot(X-g[0],Y-g[1])<g[2]-1)|(np.hypot(X-d[0],Y-d[1])<d[2]-1)))
    # Un seul : l'ouverture libre si elle garde l'essentiel du compteur, sinon l'écran avance.
    for a in(.0015,.004,.007,.011,.016,.022,.03):
        c=disque(disque(D&(Z<a),6,False),6,True)&D;q=morceaux(c)
        if q and q[0].sum()>.86*D.sum(): return dict(k=k,n=1,bord=lisse(tour(disque(q[0],.8,False))),H=H,L=L,avance=a,part=q[0].sum()/D.sum())
    return dict(k=k,n=1,bord=lisse(tour(disque(D,1,False))),H=H,L=L,avance=.035,part=0)
if __name__=='__main__':
    from multiprocessing import Pool
    T=table();K=sys.argv[1:] or list(T)
    with Pool(6) as p: S=dict(zip(K,p.starmap(tailler,[(k,*T[k]) for k in K],4)))
    for k,s in S.items(): len(sys.argv)>1 and print(k,s['n'],s['avance'],s.get('part'),[tuple(round(float(v),1) for v in s[q]) for q in('g','d') if q in s],len(s.get('centre',s.get('bord'))))
    if len(sys.argv)<2:
        import pickle;pickle.dump(S,open('modeles/decoupe.pkl','wb'));A=np.array([s['avance'] for s in S.values() if s['n']==1])*1000
        print(len(S),'voitures :',sum(s['n']==3 for s in S.values()),'en trois écrans ; avance des autres (mm)',{float(a):int((A==a).sum()) for a in np.unique(A)})

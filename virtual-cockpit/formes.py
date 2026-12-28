# Tire de la récolte la place et le contour exact de l'écran du compteur de chaque voiture.
import pickle,sys,numpy as np
def contour(x,t):
    _,a,k=np.unique(x.round(4),axis=0,return_index=True,return_inverse=True);T=k.ravel()[t];n={}
    for f in T:
        for i in range(3):
            e=(f[i],f[(i+1)%3])
            if e[0]!=e[1]: n[e]=n.get(e,0)+1
    s={}
    for (p,q) in n:
        if (q,p) not in n: s.setdefault(p,[]).append(q)
    B=[]
    while s:
        d=next(iter(s));b=[d];c=d
        while c in s:
            q=s[c].pop()
            if not s[c]: del s[c]
            if q==d: break
            b.append(q);c=q
        B.append(b)
    return [x[a[b]] for b in B]
def simple(p,e):
    if len(p)<3: return p
    a,b=p[0],p[-1];d=b-a;l=np.hypot(*d);v=np.abs(d[0]*(p[:,1]-a[1])-d[1]*(p[:,0]-a[0]))/l if l>1e-9 else np.hypot(*(p-a).T);i=v.argmax()
    return np.vstack([simple(p[:i+1],e)[:-1],simple(p[i:],e)]) if v[i]>e else np.array([a,b])
def ecran(R):
    # La règle du jeu : l'écran du compteur est le tiers haut de l'image, sur toute sa largeur.
    b=None
    for r in R:
        u,v=r['u'][:,0],r['u'][:,1];l=np.ptp(r['x'][:,0])
        if np.ptp(u)>.85 and u.min()>-.1 and u.max()<1.1 and v.min()<.06 and v.min()>-.1 and .2<v.max()<.42 and r['n'][1]<-.75 and l>.12 and len(r['t'])>=2 and (b is None or l>np.ptp(b['x'][:,0])+.004): b=r
    return b
def fiche(r):
    x=r['x'];n=r['n']/np.linalg.norm(r['n']);inc=np.degrees(np.arctan2(n[2],-n[1]));h=np.array([0,n[2],-n[1]])/np.hypot(n[1],n[2]);c=max(contour(x,r['t']),key=lambda q:np.ptp(q[:,0])*np.ptp(q@h))
    P=np.c_[c[:,0],c@h];a,b=P.min(0),P.max(0);m=(a+b)/2;d=b-a
    # Milieu du cadre, sur la surface : le verre est souvent un peu bombé, on prend le point le plus proche du conducteur.
    p=(x@n).max();y=m[0]*np.array([1,0,0])+m[1]*h+(p-m[0]*n[0])*np.array([0,n[1],n[2]])/(n[1]**2+n[2]**2)
    q=np.c_[(P[:,0]-a[0])/d[0],(b[1]-P[:,1])/d[1]];i=q.sum(1).argmin();q=np.roll(q,-i,0);j=len(q)//2;q=np.vstack([simple(q[:j+1],.006)[:-1],simple(np.vstack([q[j:],q[:1]]),.006)[:-1]])
    return dict(x=y[0],y=y[1],z=y[2],l=d[0],r=d[1]/d[0],i=inc,p=q)
import re
def enveloppe(p):
    p=sorted(set(map(tuple,p.round(5))))
    def demi(q):
        h=[]
        for a in q:
            while len(h)>1 and (h[-1][0]-h[-2][0])*(a[1]-h[-2][1])-(h[-1][1]-h[-2][1])*(a[0]-h[-2][0])<=0: h.pop()
            h.append(a)
        return h[:-1]
    return np.array(demi(p)+demi(p[::-1]))
def cadrans(o,R):
    # Cadrans séparés : les morceaux de la même matière, derrière le volant et face au conducteur. Contour : ce qui les entoure tous.
    if 'steeringwheel' not in o: return None
    V=o['steeringwheel'];M={}
    for r in R:
        c=(r['x'].min(0)+r['x'].max(0))/2;l=np.ptp(r['x'],0);u=r['u']
        if re.search(r'_shader\d+$',r['mat']) and abs(c[0]-V[0])<.2 and .08<c[1]-V[1]<.5 and abs(c[2]-V[2])<.2 and .05<l[0]<.45 and l[2]>.02 and r['n'][1]<-.7 and u.min()>-.06 and u.max()<1.06: M.setdefault(r['mat'],[]).append(r)
    b=None
    for m,L in M.items():
        g=[r for r in L if np.ptp(r['x'],0)[0]>.055 and np.ptp(r['x'],0)[2]>.05]
        if not g: continue
        x=np.vstack([r['x'] for r in L]);l=np.ptp(x[:,0]);k=(len(g)>1)+l
        if .12<l<.5 and np.ptp(x[:,2])<.25 and (b is None or k>b[0]+.004): b=(k,x,sum(r['n'] for r in g))
    if b is None: return None
    x=b[1];n=b[2]*[0,1,1];n=n/np.linalg.norm(n);h=np.array([0,n[2],-n[1]]);p=enveloppe(np.c_[x[:,0],x@h]);m=p.mean(0)
    p=p+(p-m)/np.linalg.norm(p-m,axis=1)[:,None]*.006;a,q=p.min(0),p.max(0);c=(a+q)/2;d=q-a;f=(x@n).max()   # 6 mm de marge : rien ne dépasse
    y=c[1]*h+f*n;P=np.c_[(p[:,0]-a[0])/d[0],(q[1]-p[:,1])/d[1]];j=len(P)//2;P=np.vstack([simple(P[:j+1],.008)[:-1],simple(np.vstack([P[j:],P[:1]]),.008)[:-1]])
    return dict(x=c[0],y=y[1],z=y[2],l=d[0],r=d[1]/d[0],i=np.degrees(np.arctan2(n[2],-n[1])),p=P)
def trouver(o,R):
    if o is None: return None
    e=ecran(R);f=fiche(e) if e is not None else cadrans(o,R)
    return f if f and f['l']<.5 and .2<f['r']<.9 and -20<f['i']<60 else None
if __name__=='__main__':
    D=pickle.load(open(sys.argv[1],'rb'))
    for k,(v,o,R) in D.items():
        f=trouver(o,R)
        if f: print(f"{k:16s} {f['x']:.3f} {f['y']:.3f} {f['z']:.3f} l {f['l']:.3f} r {f['r']:.2f} inc {f['i']:.0f} pts {len(f['p'])}")
        else: print(k,'---',[(r['mat'][-10:],np.ptp(r['x'],0).round(2).tolist(),r['u'].min(0).round(2).tolist(),r['u'].max(0).round(2).tolist()) for r in (R if o is not None else [])][:6])

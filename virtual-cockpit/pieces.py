from glb import *
import sys
def pieces(f,r=.3):
    g=Glb(f);j=g.j;W=g.monde();nm=[n.get('name') for n in j['nodes']]
    if 'dashglow' not in nm: return None,[]
    P=v3(W[nm.index('dashglow')][:3,3]);R=[]
    for n in j['nodes']:
        if 'mesh' not in n: continue
        for p in j['meshes'][n['mesh']]['primitives']:
            x=v3(g.lire(p['attributes']['POSITION']).astype(float));t=g.lire(p['indices']).reshape(-1,3).astype(int)
            if not len(t): continue
            u=g.lire(p['attributes']['TEXCOORD_0']) if 'TEXCOORD_0' in p['attributes'] else np.zeros((len(x),2))
            pr=np.linalg.norm(x[t].mean(1)-P,axis=1)<r
            if not pr.any(): continue
            c=groupes(x,t)
            for i in np.unique(c[t[pr].ravel()]):
                s=c==i;d=np.ptp(x[s],0)
                if d[0]<.08 or d[0]>.8 or d[2]>.4 or d[1]>.4: continue
                tt=t[s[t[:,0]]];N=np.cross(x[tt[:,1]]-x[tt[:,0]],x[tt[:,2]]-x[tt[:,0]]);A=np.linalg.norm(N,axis=1);no=N.sum(0)/max(A.sum(),1e-9)
                R.append(dict(noeud=n['name'][-9:],geo=p['extras']['vicerpf']['geometry'],mat=j['materials'][p['material']]['name'][10:],x=x,t=tt,u=u,s=s,no=no))
    return P,R
if __name__=='__main__':
    P,R=pieces(sys.argv[1]);print('dashglow',P)
    for r in R: s=r['s'];print(r['noeud'],'geo',r['geo'],r['mat'],'tri',len(r['t']),r['x'][s].min(0).round(3),r['x'][s].max(0).round(3),'uv',r['u'][s].min(0).round(2),r['u'][s].max(0).round(2),'n',r['no'].round(2))

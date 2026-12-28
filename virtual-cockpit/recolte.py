# Pour chaque véhicule du jeu : garde les surfaces tournées vers le conducteur près du compteur. Les fichiers du jeu sont seulement lus.
from glb import *
import glob,os,pickle,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
X=glob.glob('../vicerpf/cli/*/vicerpf.exe')[0];G='M:/Games/Grand Theft Auto VI/Game'
def un(f):
    g=Glb(f);j=g.j;W=g.monde();nm=[n.get('name') for n in j['nodes']];o={k:v3(W[nm.index(k)][:3,3]) for k in('dashglow','steeringwheel','seat_dside_f') if k in nm}
    P=o.get('dashglow')
    if P is None and 'steeringwheel' in o: P=o['steeringwheel']+[0,.17,.05]
    R=[]
    if P is None: return o,R
    for n in j['nodes']:
        if 'mesh' not in n: continue
        for p in j['meshes'][n['mesh']]['primitives']:
            if 'indices' not in p: continue
            x=v3(g.lire(p['attributes']['POSITION']).astype(float));t=g.lire(p['indices']).reshape(-1,3).astype(int)
            if not len(t) or not (np.linalg.norm(x-P,axis=1)<.35).any(): continue
            u=g.lire(p['attributes']['TEXCOORD_0']) if 'TEXCOORD_0' in p['attributes'] else np.zeros((len(x),2));c=groupes(x,t)
            for i in np.unique(c[t[np.linalg.norm(x[t].mean(1)-P,axis=1)<.35].ravel()]):
                s=c==i;d=np.ptp(x[s],0)
                if d[0]<.05 or d[0]>.8 or d[2]>.4 or d[1]>.4: continue
                tt=t[s[t[:,0]]];N=np.cross(x[tt[:,1]]-x[tt[:,0]],x[tt[:,2]]-x[tt[:,0]]);no=N.sum(0)/max(np.linalg.norm(N,axis=1).sum(),1e-9)
                if no[1]>-.5: continue
                q=np.where(s)[0];r=np.full(len(x),-1);r[q]=np.arange(len(q));R.append(dict(geo=p.get('extras',{}).get('vicerpf',{}).get('geometry'),mat=j['materials'][p['material']]['name'] if 'material' in p else '',x=x[q],u=u[q],t=r[tt],n=no))
    return o,R
def faire(v):
    f=f"modeles/tmp_{v['id']}.glb"
    try:
        s=subprocess.run([X,'catalog','glb',G,'vehicle',v['key'],'-o',f],capture_output=True,text=True,errors='replace',timeout=120)
        return v['id'],(v,*un(f)) if os.path.exists(f) else (v,None,s.stderr[-200:])
    except Exception as e: return v['id'],(v,None,repr(e))
    finally:
        if os.path.exists(f): os.remove(f)
if __name__=='__main__':
    L=json.load(open('modeles/vehicle.json',encoding='utf8'));L=[v for v in L if len(sys.argv)<2 or v['id'] in sys.argv[1:]];D={}
    with ThreadPoolExecutor(3) as e:
        for i,(k,r) in enumerate(e.map(faire,L)):
            D[k]=r
            if i%50==49: print(i+1,flush=True)
    pickle.dump(D,open('modeles/essai.pkl' if len(sys.argv)>1 else 'modeles/toutes.pkl','wb'));print(len(D),'véhicules,',sum(r[1] is None for r in D.values()),'échecs')

# L'icône 3D de chaque voiture du jeu, dessinée d'après son vrai modèle : vue de l'arrière et d'en haut, puis vue de dessus.
# python icones_autos.py [ident ...]   sans argument : toutes les voitures de la table COMPTEURS. Les fichiers du jeu sont seulement lus.
from glb import *
import glob,io,os,pickle,re,subprocess,sys
from concurrent.futures import ThreadPoolExecutor
from PIL import Image
X=glob.glob('../vicerpf/cli/*/vicerpf.exe')[0];G='M:/Games/Grand Theft Auto VI/Game'
T,S=152,3   # côté de l'image, et points calculés par point rendu
PEINTURE,VERRE,PNEU,JANTE,FEU,PHARE,NOIR=range(7);COUL=np.array([[188,197,210],[17,22,30],[20,21,24],[150,156,164],[232,30,34],[255,248,224],[34,36,41]],float)
def morceaux(f):
    g=Glb(f);j=g.j;W=g.monde();o={k.get('name'):v3(W[i][:3,3]) for i,k in enumerate(j['nodes'])};R=[]
    for i,k in enumerate(j['nodes']):
        if 'mesh' not in k: continue
        for p in j['meshes'][k['mesh']]['primitives']:
            if 'indices' not in p: continue
            x=v3(g.lire(p['attributes']['POSITION']).astype(float));t=g.lire(p['indices']).reshape(-1,3).astype(int);d=p.get('extras',{}).get('vicerpf',{}).get('drawable',0);m=j['materials'][p['material']] if 'material' in p else {};q=m.get('pbrMetallicRoughness',{})
            if not len(t): continue
            nu='baseColorFactor' not in q and 'baseColorTexture' not in q
            R.append(dict(x=x,t=t,roue=d>0,genre=VERRE if nu and 'NORMAL' not in p['attributes'] else NOIR if nu else PEINTURE,h=np.ptp(x[:,2])))
    r=[m['h'] for m in R if m['roue']]
    for m in R:
        if m['roue']: m['genre']=PNEU if r and m['h']>.93*max(r) else JANTE
    return o,R
def benne(o,R):
    # Le jeu range la benne des pick-up à part, avec les options : quand l'arrière n'est qu'un châssis, on en pose une, à la taille de la cabine.
    s=o.get('seat_dside_f');ar=o.get('wheel_lr')
    if s is None or ar is None: return None
    P=np.concatenate([m['x'][m['t']] for m in R if not m['roue']]);M=P.mean(1);cab=M[(M[:,2]>s[2]+.5)&(np.abs(M[:,0])<.6)&(M[:,1]>s[1]-2.2),1]
    if not len(cab): return None
    y1=np.percentile(cab,.5);y0=np.percentile(M[np.abs(M[:,0])<.7,1],.3);h=s[2]+.27;b=ar[2]+.02
    if y1-y0<1.2 or y1-y0>3.2 or ar[1]>y1: return None
    q=M[(M[:,1]<y1-.15)&(M[:,1]>y0+.1)&(M[:,2]>ar[2]+.22)&(np.abs(M[:,0])>.55)];cases={(int(a*8),int(c*8)) for a,c in q[:,:2]}   # des tôles de part et d'autre : la benne est déjà là
    if len(cases)>.25*(y1-y0)*8*8: return None
    c=M[(M[:,2]>s[2])&(M[:,2]<s[2]+.25)&(np.abs(M[:,1]-s[1])<.5),0];w=min(np.percentile(np.abs(c),90),1.05) if len(c) else .9
    def boite(x0,x1,a,d,z0,z1):
        v=np.array([[x,y,z] for x in(x0,x1) for y in(a,d) for z in(z0,z1)],float);return v[np.array([[0,1,3],[0,3,2],[4,6,7],[4,7,5],[0,4,5],[0,5,1],[2,3,7],[2,7,6],[1,5,7],[1,7,3],[0,2,6],[0,6,4]])]
    e=.09;y1-=.04;tole=[boite(-w,-w+e,y0,y1,b,h),boite(w-e,w,y0,y1,b,h),boite(-w,w,y0,y0+e,b,h),boite(-w,w,y1-e,y1,b,h)]
    return np.concatenate(tole+[boite(-w,w,y0,y1,b,b+.3)]+[boite(k*(w-.1)-.09,k*(w-.1)+.09,y0-.02,y0+.02,h-.38,h-.06) for k in(-1,1)]),np.r_[np.full(48,PEINTURE),np.full(12,NOIR),np.full(24,FEU)]
def dessiner(o,R,phi):
    P=np.concatenate([m['x'][m['t']] for m in R]);C=np.concatenate([np.full(len(m['t']),m['genre']) for m in R])
    if (C==PEINTURE).mean()<.1: C[C==NOIR]=PEINTURE   # carrosserie sans couleur dans le modèle
    N=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]);A=np.linalg.norm(N,axis=1);N/=np.maximum(A,1e-12)[:,None];M=P.mean(1)
    for n,c in (('taillight_l',FEU),('taillight_r',FEU),('brakelight_l',FEU),('brakelight_r',FEU),('headlight_l',PHARE),('headlight_r',PHARE)):
        if n in o: C[(np.linalg.norm((M-o[n])*[.55,1,1.3],axis=1)<.13)&((M[:,1]-o[n][1])*(-1 if c==FEU else 1)>-.12)&(C!=VERRE)]=c
    # Le modèle n'a pas toutes ses vitres : ce qu'on voit de l'habitacle par ces trous devient une vitre sombre ; décapotable, il reste un intérieur sombre.
    if 'seat_dside_f' in o:
        s=o['seat_dside_f'];arr=min(o[n][1] for n in ('seat_dside_r','seat_dside_f') if n in o);dedans=(np.abs(M[:,0])<abs(s[0])+.33)&(M[:,1]<s[1]+1.05)&(M[:,1]>arr-.95);au=dedans&(np.abs(M[:,0])<abs(s[0])+.1)&(np.abs(M[:,1]-s[1]+.1)<.35);toit=np.percentile(M[au,2],99.5) if au.any() else 0;ferme=toit>s[2]+.72
        C[dedans&(M[:,2]<(toit-.09 if ferme else s[2]+.62))&(M[:,2]>s[2]-.2)&(C==PEINTURE)]=VERRE if ferme else NOIR
    b=benne(o,R)
    if b: P=np.concatenate([P,b[0]]);C=np.r_[C,b[1]];N=np.cross(P[:,1]-P[:,0],P[:,2]-P[:,0]);A=np.linalg.norm(N,axis=1);N/=np.maximum(A,1e-12)[:,None]
    lo,hi=P.reshape(-1,3).min(0),P.reshape(-1,3).max(0);m=(lo+hi)/2;m[2]=lo[2];sp,cp=np.sin(np.radians(phi)),np.cos(np.radians(phi))
    e=T*S*(.88 if phi<80 else .76)/max(hi[1]-lo[1],4.2);cote=T*S;loin=np.array([0,-cp,sp])   # vers l'œil
    # Chaque triangle est rempli pour de vrai, rangé par taille pour que numpy en traite des milliers d'un coup ; le plus près de l'œil gagne.
    Q=P-m;U=Q[...,0]*e+cote/2;V=cote/2-(Q[...,1]*sp+(Q[...,2]-(hi[2]-lo[2])*.42)*cp)*e;Zt=Q@loin;D=np.full(cote*cote,-1e9);i=np.full(cote*cote,-1)
    x0=np.floor(U.min(1)-.5).astype(int);y0=np.floor(V.min(1)-.5).astype(int);t=np.maximum(np.ceil(U.max(1)+.5)-x0,np.ceil(V.max(1)+.5)-y0).astype(int);ar=(U[:,1]-U[:,0])*(V[:,2]-V[:,0])-(U[:,2]-U[:,0])*(V[:,1]-V[:,0]);bon=np.abs(ar)>1e-6;de=0
    for c in (3,5,9,17,33,65,129,cote+2):
        l=np.where(bon&(t>de)&(t<=c))[0];de=c;gy,gx=(q.ravel() for q in np.mgrid[:c,:c]);paq=max(1,1500000//(c*c))
        for d in range(0,len(l),paq):
            q=l[d:d+paq];px=x0[q,None]+gx;py=y0[q,None]+gy;X1,Y1=px+.5-U[q,:1],py+.5-V[q,:1];w1=(X1*(V[q,2]-V[q,0])[:,None]-(U[q,2]-U[q,0])[:,None]*Y1)/ar[q,None];w2=((U[q,1]-U[q,0])[:,None]*Y1-X1*(V[q,1]-V[q,0])[:,None])/ar[q,None]
            k,h=np.where((w1>=-1e-4)&(w2>=-1e-4)&(w1+w2<=1.0001)&(px>=0)&(py>=0)&(px<cote)&(py<cote));z=Zt[q[k],0]+w1[k,h]*(Zt[q[k],1]-Zt[q[k],0])+w2[k,h]*(Zt[q[k],2]-Zt[q[k],0]);r=py[k,h]*cote+px[k,h];s=np.argsort(z,kind='stable');r,z,k=r[s],z[s],q[k[s]]
            v=z>D[r];r,z,k=r[v],z[v],k[v];D[r]=z;i[r]=k
    D=D.reshape(cote,cote);i=i.reshape(cote,cote)
    w=i>=0;I=np.zeros((cote,cote,4));n=N[i[w]];n*=np.sign(n@loin)[:,None];c=C[i[w]];L=np.array([-.55,-.10,.80]);L/=np.linalg.norm(L);H=L+loin;H/=np.linalg.norm(H)
    dif=.26+.80*np.clip(n@L,0,1);br=np.clip(n@H,0,1);col=COUL[c]*dif[:,None];col+=(np.where(c==PEINTURE,70,np.where(c==VERRE,95,20))*br**24)[:,None];col=np.where(np.isin(c,(FEU,PHARE))[:,None],COUL[c]*(.75+.3*dif[:,None]),col);I[w]=np.c_[np.clip(col,0,255),np.full(len(c),255)]
    # Traits d'ombre là où la profondeur saute : vitres, capot et ailes se détachent même en petit.
    bord=np.zeros_like(D);
    for dy,dx in ((0,2),(2,0),(0,-2),(-2,0)): bord=np.maximum(bord,np.roll(D,(dy,dx),(0,1))-D)
    I[...,:3]*=(1-.45*np.clip((bord-.05)/.15,0,1)*w)[...,None]
    al=I[...,3:]/255;im=Image.fromarray(np.dstack([I[...,:3]*al,I[...,3]]).astype(np.uint8),'RGBa').convert('RGBA').resize((T,T),Image.LANCZOS)
    o=Image.new('RGBA',(T,T));from PIL import ImageFilter;a=im.split()[3];om=Image.new('RGBA',(T,T),(0,0,0,0));om.putalpha(a.transform((T,T),Image.AFFINE,(1,0,0,0,1,-T*.012)).filter(ImageFilter.GaussianBlur(T*.022)).point(lambda q:int(q*.55)));o.alpha_composite(om);o.alpha_composite(im);return o
def png(i): b=io.BytesIO();i.save(b,'PNG',optimize=True);return b.getvalue()
def faire(v):
    f=f"modeles/voitures/{v['id']}.glb";garde=os.path.exists(f)
    if not garde: f=f"modeles/tmp_i_{v['id']}.glb"
    try:
        if not garde: subprocess.run([X,'catalog','glb',G,'vehicle',v['key'],'-o',f],capture_output=True,timeout=120)
        o,R=morceaux(f);return v,(png(dessiner(o,R,38)),png(dessiner(o,R,89.9)))
    except Exception as e: return v,repr(e)
    finally:
        if not garde and os.path.exists(f): os.remove(f)
if __name__=='__main__':
    V=json.load(open('modeles/vehicle.json',encoding='utf8'));K=set(re.findall(r'\["0x([0-9A-F]{16})"\] = \{-?\d',open('virtual_cockpit.luau',encoding='utf8').read()));L=[v for v in V if (v['id'] in sys.argv[1:] if len(sys.argv)>1 else v['key'].upper() in K)];D={}
    with ThreadPoolExecutor(8) as e:
        for i,(v,r) in enumerate(e.map(faire,L)):
            if isinstance(r,str): print('RATE',v['id'],r,flush=True)
            else: D[v['key'].upper()]=(v['name'],*r)
            if i%30==29: print(i+1,'sur',len(L),flush=True)
    pickle.dump(D,open('modeles/essai-icones.pkl' if len(sys.argv)>1 else 'modeles/icones.pkl','wb'));print(len(D),'voitures,',sum(len(a)+len(b) for _,a,b in D.values())//1024,'Ko')

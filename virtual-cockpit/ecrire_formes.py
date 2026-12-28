# Met les compteurs lus dans les fichiers du jeu dans le script du mod, entre les deux repères.
import pickle,re,sys;from formes import *
D=pickle.load(open('modeles/toutes.pkl','rb'));L=[]
for k,(v,o,R) in sorted(D.items()):
    f=trouver(o,R)
    # Compteur d'un seul morceau : la partie de l'écran du véhicule qu'il montre (gauche, haut, droite, bas).
    e=ecran(R) if f else None;z=''
    if e is not None and np.corrcoef(e['x'][:,0],e['u'][:,0])[0,1]>.6 and np.corrcoef(e['x'][:,2],e['u'][:,1])[0,1]<-.9: z=', {%.3f, %.3f, %.3f, %.3f}'%(*e['u'].min(0),*e['u'].max(0))
    if f: L.append('    ["0x%s"] = {%.3f, %.3f, %.3f, %.3f, %.1f, %.1f, "%s"%s}, -- %s'%(v['key'].upper(),f['x'],f['y'],f['z'],f['l'],f['r']*100,f['i'],';'.join('%.3g,%.3g'%(abs(round(a,3)),abs(round(b,3))) for a,b in f['p']),z,v['name'] or k))
open('modeles/compteurs-bruts.luau','w',encoding='utf8',newline='\n').write('\n'.join(L)+'\n')
# Voitures sans écran à elles : contour taillé dans l'ouverture libre, « false », de combien l'écran avance, et pour trois écrans leurs ronds et la place du milieu (decoupe.py).
if len(sys.argv)<2:   # « bruts » : s'arrêter aux formes du jeu, pour relancer decoupe.py
    P=pickle.load(open('modeles/decoupe.pkl','rb'));C=[]
    for i,l in enumerate(L):
        k=l[8:24].lower();q=P.get(k);n=l.split('-- ')[-1].replace(' ','_');r=float(l.split(', ')[4]);t='-'
        if q:
            H,W=q['H'],q['L'];b=';'.join('%.4f,%.4f'%(min(max(x/W,0),1),min(max(y/H,0),1)) for x,y in q.get('centre',q.get('bord')))
            if q['n']==3: t=','.join('%.4f'%v for v in [f for c in (q['g'],q['d']) for f in (c[0]/W,c[1]/H,c[2]/W)]+[v/(W,H)[j%2] for j,v in enumerate(q['boite'])])
            L[i]=re.sub(r'"[^"]*"\}','"%s", false, %.4f%s}'%(b,q['avance'],', "%s"'%t if t!='-' else ''),l)
        else: b=re.findall(r'"([^"]*)"',l)[1]
        C.append('%s %.4f %s %d %s'%(n,r/100,b,bool(q),t))
    open('modeles/contours.txt','w',encoding='utf8',newline='\n').write('\n'.join(sorted(C,key=lambda c:not c.startswith('Animus ')))+'\n')
s=open('virtual_cockpit.luau',encoding='utf8').read();a='-- <compteurs>\n';b='-- </compteurs>\n';i=s.index(a)+len(a);j=s.index(b)
open('virtual_cockpit.luau','w',encoding='utf8',newline='\n').write(s[:i]+'local COMPTEURS: {[string]: {any}} = {\n'+'\n'.join(L)+'\n}\n'+s[j:]);print(len(L))

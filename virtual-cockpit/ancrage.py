# De combien de pixels le cockpit quitte le compteur (Animus, écran 3840 x 2160), selon ce qui est en retard.
import numpy as np
C=np.array([-.401,.742,.589]);l=.264;h=l*.34/2;i=np.radians(17);E=np.array([-.4,.081,.862])
P=np.array([C+[a*l/2,b*h*np.sin(i),b*h*np.cos(i)] for a,b in((-1,1),(1,1),(1,-1),(-1,-1))])
def vue(yaw,pitch,roll,o=(0,0,0),f=1.0):
    y,p,r=np.radians([yaw,pitch,roll]);sx,cx,sy,cy,sz,cz=np.sin(p),np.cos(p),np.sin(r),np.cos(r),np.sin(y),np.cos(y)
    F=np.array([-sz*cx,cz*cx,sx]);D=np.array([cz*cy-sz*sx*sy,sz*cy+cz*sx*sy,-cx*sy]);H=np.cross(D,F);v=P-E-np.array(o);z=v@F
    return np.c_[1920+v@D/z*1920*f,1080-v@H/z*1920*f]
n=lambda q:(q-q.min(0))/np.ptp(q,0)
B=vue(0,-10,0)
def ecart(a,b): return np.abs(a-b).max()
print('compteur à l\'écran : %.0f x %.0f px'%tuple(np.ptp(B,0)))
for kmh in(30,60,120): print(f'{kmh} km/h, caméra et voiture à une image d\'écart (25 i/s) : {ecart(B,vue(0,-10,0,(0,-kmh/3.6/25,0))):.0f} px')
T=1/25
for v in(30,90): print(f'tête qui tourne à {v}°/s, une image de retard : {ecart(B,vue(v*T,-10,0)):.0f} px ; milieu de deux images, avec glissement : {ecart(vue(v*T/2,-10,0),(B+vue(v*T,-10,0))/2):.2f} px')
for v in(30,90):
    q=vue(v*.08,-10,0);s=n(B)*np.ptp(q,0)+q.min(0);print(f'forme vieille de 80 ms posée sur la bonne place, {v}°/s : {ecart(s,q):.1f} px')
q=vue(0,-10,3);print('penché de 3°, forme pas encore refaite : %.1f px'%ecart(n(B)*np.ptp(q,0)+q.min(0),q))
if len(__import__('sys').argv)>1:
    V=[(-12,-14,0),(0,-10,0),(12,-14,4)];open('modeles/coins.txt','w').write(''.join(' '.join('%.2f'%q for q in vue(*v).ravel())+'\n' for v in V))

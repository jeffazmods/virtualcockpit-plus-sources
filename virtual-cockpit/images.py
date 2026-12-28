# Range les images du vrai dessin dans Bureau\Mods\Virtualcockpit++.
from PIL import Image
import glob,os
B=os.path.join(os.path.expanduser('~'),'Desktop','Mods','Virtualcockpit++');os.makedirs(B,exist_ok=True)
for f in sorted(glob.glob('rendu/vrai-*.png')+glob.glob('rendu/forme-*.png')):
    c=Image.open(f);p=Image.new('RGBA',c.size,'#30343a');p.alpha_composite(c);p.convert('RGB').save(os.path.join(B,os.path.basename(f)))
print(len(os.listdir(B)),'images')

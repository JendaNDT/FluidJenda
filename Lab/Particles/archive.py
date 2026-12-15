"""Bundle the caches for UE and the raw v22 coordinates separately."""
from pathlib import Path
import sys
import zipfile

lab = Path(__file__).resolve().parent
brook,root = map(Path,sys.argv[1:])
report = root/'report'
result = root/'release'
result.mkdir(exist_ok=True)
with zipfile.ZipFile(result/'Potok-UE-3D.zip','w',zipfile.ZIP_DEFLATED) as z:
    for source in [lab.parent/'Blender/IMPORT.md',brook/'Potok.glb',brook/'shot.json',
                   brook/'balance.csv',brook/'Voda-FJ.abc',brook/'Voda-FLIP.abc',
                   root/'32x8/Voda-PBF.abc',report/'levels.csv',report/'vs-flip.csv',
                   report/'PBF-particles.csv']:
        z.write(source,'Potok/'+source.name)

with zipfile.ZipFile(result/'Castice-data.zip','w',zipfile.ZIP_DEFLATED) as z:
    for name in ['particles.csv','levels.csv','xyz.f32']:
        z.write(root/'32x8'/name,'32x8/'+name)
    z.write(lab/'README.md','README.md')
for path in ('Potok-UE-3D.zip','Castice-data.zip'):
    with zipfile.ZipFile(result/path) as z:
        if z.testzip() is not None:
            raise ValueError(path)
        print(path,len(z.namelist()),'entries checked')

"""Validate reusable source library and import inventory offline."""
from pathlib import Path
from hashlib import md5
import json
root=Path(__file__).resolve().parents[1]
src=root/'Art/Sources'
meshes=root/'Art/Library'
ue=root/'Content/Garden/Library'
logs=json.loads((src/'manifest.json').read_text())
for name,item in logs.items():
    assert md5((src/name).read_bytes()).hexdigest()==item['md5'],name
    if not name.endswith('.fbx'):
        assert (ue/('T_'+Path(name).stem+'.uasset')).exists(),name
objects=json.loads((meshes/'library.json').read_text())
for name,info in objects.items():
    assert (meshes/(name+'.fbx')).is_file()
    assert (ue/(name+'.uasset')).is_file()
    assert (ue/('P_'+info['surface']+'.uasset')).is_file()
for name in ('Lake','Sand','Stone','Clay','Tile','Wood'):
    assert (ue/('P_'+name+'.uasset')).is_file()
print('Verified sources:',len(logs),'meshes:',len(objects),'materials:',len(list(ue.glob('P_*.uasset'))))

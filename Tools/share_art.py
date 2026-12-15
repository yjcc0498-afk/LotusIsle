"""Package only the garden artwork, its origin manifest and editing tools."""
from pathlib import Path
from zipfile import ZipFile,ZIP_DEFLATED
root=Path(__file__).resolve().parents[1]
files=[p for p in (root/'Art').rglob('*') if p.is_file() and not p.name.endswith('.blend1')]
files += [root/'Tools'/n for n in ('garden_studio.py','link_maps.py','fetch_art.py','pbr.py','lake.hlsl','rapids.py','Basin.hlsl','FlowNoise.ush','Spindrift.hlsl','Rill.hlsl','RillMotion.hlsl','Shallows.hlsl','Pebbles.hlsl','occlusion.hlsl','import_art.py')]
dest=root/'ReleaseV34'/'GardenStudio.zip'
dest.parent.mkdir(exist_ok=True)
with ZipFile(dest,'w',compression=ZIP_DEFLATED,compresslevel=2) as z:
    for p in files:z.write(p,p.relative_to(root).as_posix())
with ZipFile(dest) as z:
    assert z.testzip() is None
    print('ART ZIP OK',len(z.namelist()),dest.stat().st_size)

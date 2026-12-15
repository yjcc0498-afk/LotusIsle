"""Fetch selected CC0 assets and check file digests from Poly Haven's catalog."""
import json,requests,hashlib,concurrent.futures as cf,time
from pathlib import Path
base=Path(__file__).resolve().parents[1]
out=base/'Art/Sources';out.mkdir(parents=True,exist_ok=True)
log={}
headers={'User-Agent':'LotusIsle scenic garden prototype'}
catalog={'Crag':'rock_moss_set_01','Fern':'fern_02','Schist':'rock_moss_set_02','Pine':'pine_bark','Stone':'mossy_rock','Wood':'japanese_cedar_planks','Clay':'stony_dirt_path','Floor':'forest_ground_04','Tile':'grey_roof_tiles_02','Sand':'clean_pebbles','Bush':'shrub_02','Grass':'grass_medium_01','Floret':'flower_heliophila'}
def asset(pair):
    code,k=pair
    p=base/'Saved'/(k+'.json')
    if not p.exists():p.write_bytes(requests.get('https://api.polyhaven.com/files/'+k,headers=headers,timeout=25).content)
    info=json.loads(p.read_bytes())
    if 'Diffuse' not in info: print(code,'SKIP',list(info));return
    items=['Diffuse','nor_dx','arm']
    if 'fbx' in info:items.insert(0,'fbx')
    if 'Alpha' in info:items.append('Alpha')
    for kind in items:
        if kind not in info:continue
        res='2k' if code in ('Crag','Schist','Pine','Stone','Clay') and kind!='fbx' else '1k'
        fmt='fbx' if kind=='fbx' else ('png' if kind=='Alpha' else 'jpg')
        f=out/((code if kind=='fbx' else code+'_'+kind)+'.'+fmt)
        for sz in dict.fromkeys([res,'1k','2k']):
            try:
                entry=info[kind][sz][fmt]
                if entry['size']>28000000:break
                if f.exists() and hashlib.md5(f.read_bytes()).hexdigest()==entry['md5']:pass
                else:
                    resp=requests.get(entry['url'],timeout=30,headers=headers)
                    resp.raise_for_status()
                    if hashlib.md5(resp.content).hexdigest()!=entry['md5']:raise RuntimeError('checksum failed')
                    f.write_bytes(resp.content)
                log[f.name]=dict(id=k,page='https://polyhaven.com/a/'+k,license='CC0',size=sz,md5=entry['md5'],source=entry['url'])
                print(f.name,sz,flush=True)
                break
            except Exception as e:print(code,kind,str(e)[:115],flush=True)
with cf.ThreadPoolExecutor(5) as pool:
    for item in pool.map(asset,catalog.items()): pass
(out/'manifest.json').write_text(json.dumps(log,indent=2,sort_keys=True))

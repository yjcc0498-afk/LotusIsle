import runpy, os
folder=os.path.dirname(os.path.abspath(__file__))
if os.environ.get('LOTUS_WATER_SURFACE_ONLY')=='1':
    runpy.run_path(os.path.join(folder,'pbr.py'),init_globals={'WATER_SURFACE_ONLY':True})
else:
    runpy.run_path(os.path.join(folder,'pbr.py'),init_globals={'LAKE_ONLY':True})
    runpy.run_path(os.path.join(folder,'rapids.py'))

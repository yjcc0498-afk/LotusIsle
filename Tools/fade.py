import os,runpy
for file in ('materials.py','pbr.py'):
    runpy.run_path(os.path.join(os.path.dirname(__file__),file))
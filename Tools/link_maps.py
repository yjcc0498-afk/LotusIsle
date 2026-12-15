import os,bpy
from pathlib import Path
root=Path(bpy.data.filepath).parent
for img in bpy.data.images:
    if img.source != "FILE" or not img.filepath:continue
    path=root/"Sources"/Path(img.filepath).name
    if img.users and path.exists():
        img.filepath="//Sources/"+path.name
        img.reload()
for obj in bpy.context.scene.objects:
    if obj.type!="MESH":continue
    for slot in obj.material_slots:
        mat=slot.material
        if mat and mat.node_tree:
            for n in mat.node_tree.nodes:
                if n.type=="TEX_IMAGE" and n.image:
                    assert os.path.isfile(bpy.path.abspath(n.image.filepath)), n.image.filepath
print("Bound library",len(bpy.context.scene.objects))
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=bpy.data.filepath)
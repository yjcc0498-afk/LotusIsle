import bpy,glob
bpy.ops.wm.read_factory_settings(use_empty=True)
for path in glob.glob('Art/Sources/*.fbx'):
    bpy.ops.import_scene.fbx(filepath=path,use_image_search=False)
    for o in bpy.context.selected_objects:
        if o.type=='MESH': print(path,o.name,len(o.data.polygons), [round(q,2) for q in o.dimensions],len(o.data.uv_layers))

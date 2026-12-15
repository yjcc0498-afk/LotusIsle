"""Import V3 resources without recreating authored assets on repeated runs."""
import unreal as u, json, os
root=os.path.abspath(os.path.join(os.path.dirname(__file__),'..','Art'))
src=root+'/Sources/'
lib=root+'/Library/'
dst='/Game/Garden/Library'
tools=u.AssetToolsHelpers.get_asset_tools()
assets=u.EditorAssetLibrary
def setp(obj,**kw):
    for k,v in kw.items():obj.set_editor_property(k,v)
def load(f,n,mesh):
    path=dst+'/'+n
    if not assets.does_asset_exist(path):
        t=u.AssetImportTask()
        setp(t,filename=f,destination_path=dst,destination_name=n,automated=True,save=True,replace_existing=False)
        if mesh:
            cfg=u.FbxImportUI()
            setp(cfg,automated_import_should_detect_type=False,mesh_type_to_import=u.FBXImportType.FBXIT_STATIC_MESH,import_as_skeletal=False,import_mesh=True,import_materials=False,import_textures=False)
            d=cfg.get_editor_property('static_mesh_import_data')
            setp(d,combine_meshes=True,auto_generate_collision=False,generate_lightmap_u_vs=False,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,convert_scene=True)
            setp(t,options=cfg,factory=u.FbxFactory())
        tools.import_asset_tasks([t])
    obj=u.load_asset(path)
    assert obj is not None, path
    return obj
for fname in json.load(open(src+'manifest.json')):
    if fname.endswith('.fbx'):continue
    key='T_'+fname.split('.')[0]
    tex=load(src+fname,key,False)
    if 'nor_dx' in key:
        setp(tex,compression_settings=u.TextureCompressionSettings.TC_NORMALMAP,srgb=False)
    elif key.endswith(('_arm','_Alpha')):
        setp(tex,compression_settings=u.TextureCompressionSettings.TC_MASKS,srgb=False)
    else:
        setp(tex,compression_settings=u.TextureCompressionSettings.TC_DEFAULT,srgb=True)
    assets.save_loaded_asset(tex,True)
    u.log('Verified '+key)
for n in json.load(open(lib+'library.json')):
    obj=load(lib+n+'.fbx',n,True)
    u.log('Verified '+n+' '+str(obj.get_bounds()))
u.log("ART READY")

import os, unreal as u
exec(compile(open(os.path.join(os.path.dirname(__file__),'character_materials.py'),encoding='utf-8').read(),'character_materials.py','exec'))
character_materials=build_character_materials()
for n in ['Traveler34','Tang34','Zisu34','Xia34','Yan34','Lu34','Zhou34','Maple34','Moon34']:
    # The legacy FBX reimporter preserves unmatched slots even in unattended
    # reset mode. Discard the generated V3.4 array in memory before rebuilding
    # the sections. Save only after the six new bindings have been verified.
    path='/Game/Garden/'+n
    if u.EditorAssetLibrary.does_asset_exist(path):
        previous=u.load_asset(path)
        slots=previous.get_editor_property('materials')
        if any(str(slot.get_editor_property('imported_material_slot_name'))=='Brocade' for slot in slots):
            previous.set_editor_property('materials',[])
    task=u.AssetImportTask()
    cfg=u.FbxImportUI()
    cfg.set_editor_property('reset_to_fbx_on_material_conflict',True)
    def props(o,**kw):
        for k,v in kw.items():o.set_editor_property(k,v)
    props(cfg,automated_import_should_detect_type=False,import_mesh=True,import_as_skeletal=True,mesh_type_to_import=u.FBXImportType.FBXIT_SKELETAL_MESH,import_animations=False,import_materials=False,import_textures=False,create_physics_asset=False)
    data=cfg.get_editor_property('skeletal_mesh_import_data')
    props(data,vertex_color_import_option=u.VertexColorImportOption.REPLACE,normal_import_method=u.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS,convert_scene=True)
    if hasattr(data,'reorder_material_to_fbx_order'):props(data,reorder_material_to_fbx_order=True)
    props(task,filename=os.path.join(os.path.dirname(__file__),'People34',n+'.fbx'),destination_path='/Game/Garden',destination_name=n,options=cfg,automated=True,save=False,replace_existing=True,replace_existing_settings=True,factory=u.FbxFactory())
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    paths=task.get_editor_property('imported_object_paths')
    assert paths,(n,'FBX import failed')
    for a in paths:u.log('RIG '+a)
    obj=u.load_asset('/Game/Garden/'+n)
    assert isinstance(obj,u.SkeletalMesh), str(obj)
    mats=obj.get_editor_property("materials")
    u.log('IMPORTED SLOTS '+str([str(slot.get_editor_property('imported_material_slot_name')) for slot in mats]))
    bound=[]
    for slot in mats:
        names=[str(slot.get_editor_property(k)) for k in ('imported_material_slot_name','material_slot_name')]
        key=next((key for key in CHARACTER_SURFACES if any(name==key or name.startswith(key+'_') for name in names)),None)
        assert key is not None,(n,'unknown material slot',names)
        slot.set_editor_property('material_interface',character_materials[key])
        bound.append(key)
    assert len(mats)==6 and set(bound)==set(CHARACTER_SURFACES),(n,'six character surfaces required',bound)
    obj.set_editor_property('materials',mats)
    editor=u.get_editor_subsystem(u.SkeletalMeshEditorSubsystem)
    sections=[editor.get_lod_material_slot(obj,0,i) for i in range(editor.get_num_sections(obj,0))]
    u.log('SECTION SLOTS '+str(sections))
    assert set(sections)==set(range(6)),(n,'incomplete surface assignments',sections)
    sk=obj.get_editor_property("skeleton")
    u.log("SKELETON "+str(sk))
    if sk:u.EditorAssetLibrary.save_loaded_asset(sk,False)
    u.EditorAssetLibrary.save_loaded_asset(obj,False)
u.EditorLoadingAndSavingUtils.save_dirty_packages(False,True)

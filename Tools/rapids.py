"""Build the waterfall, spray and white plumage shaders in UE 5.8.
Only changes these four materials. Vertex data is authored in Rapids.cpp and Egret.cpp.
"""
import unreal as u
from pathlib import Path
base=Path(__file__).resolve().parent
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()

def make(name,lit=False,wpo=False):
    dst='/Game/Garden'
    path=dst+'/'+name
    m=u.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,dst,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    def prop(key,val):m.set_editor_property(key,val)
    prop('two_sided',True)
    if not lit:
        prop('shading_model',u.MaterialShadingModel.MSM_UNLIT)
        prop('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        prop('translucency_pass',u.MaterialTranslucencyPass.MTP_BEFORE_DOF)
    def node(cls,i):return lib.create_material_expression(m,cls,-1070,-430+i*235)
    nodes={'Data':node(u.MaterialExpressionVertexColor,0),'Pos':node(u.MaterialExpressionWorldPosition,1)}
    nodes['Pos'].set_editor_property('world_position_shader_offset',u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    for i,key in enumerate(['FlowTime','Season','EyeLoc']):
        nodes[key]=node(u.MaterialExpressionVectorParameter,2+i)
        nodes[key].set_editor_property('parameter_name',key)
    if lit:nodes['N']=node(u.MaterialExpressionPixelNormalWS,5)
    def output(kind,expr,y,channels):
        exp=lib.create_material_expression(m,u.MaterialExpressionCustom,-450,y)
        args=[]
        for k,n in nodes.items():
            if k not in expr:continue
            a=u.CustomInput()
            a.set_editor_property('input_name',k)
            args.append(a)
        exp.set_editor_property('inputs',args)
        exp.set_editor_property('description',name+' '+kind)
        exp.set_editor_property('code',expr)
        exp.set_editor_property('output_type',getattr(u.CustomMaterialOutputType,'CMOT_FLOAT'+str(channels)))
        for a in args:
            key=str(a.get_editor_property('input_name'))
            assert lib.connect_material_expressions(nodes[key],'',exp,key)
        assert lib.connect_material_property(exp,'',getattr(u.MaterialProperty,'MP_'+kind))
    if lit:
        output('BASE_COLOR','return pow(saturate(Data.rgb),2.14)*.78;',-500,3)
        output('EMISSIVE_COLOR',"""
float3 vane=Data.rgb*Data.rgb;
float3 eye=normalize(EyeLoc.xyz-Pos);
float rim=pow(1-saturate(abs(dot(eye,N))),3.5);
float light=saturate(.53+.47*N.z);
float3 fill=lerp(float3(.218,.329,.504),float3(.61,.64,.69),light);
return vane*(fill+float3(.18,.16,.13)*rim)*(1.-.32*FlowTime.y);
""",-160,3)
        output('ROUGHNESS','return .72;',120,1)
        output('SPECULAR','return .145;',340,1)
    else:
        shader=(base/(name+'.hlsl')).read_text()
        header=(base/'FlowNoise.ush').read_text()
        code=header+shader
        output('EMISSIVE_COLOR',code+'\nreturn radiance;',-330,3)
        output('OPACITY',code+'\nreturn saturate(opacity);',-50,1)
        if wpo:output('WORLD_POSITION_OFFSET',(base/'RillMotion.hlsl').read_text(),230,3)
    lib.recompile_material(m)
    assert assets.save_loaded_asset(m,False)
    u.log('READY '+name)
make('Rill',wpo=True)
make('Basin')
make('Spindrift')
make('Plume',lit=True)

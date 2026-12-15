"""UE material graphs for the third edition. Source maps are kept unmodified."""
import unreal as u, json, os, re
L=u.MaterialEditingLibrary
A=u.EditorAssetLibrary
D='/Game/Garden/Library'
ROOT=os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
noise="""
struct Waves {
 float hash(float2 v){float3 p=frac(v.xyx*float3(.1031,.1030,.0973));p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
 float n(float2 p){float2 i=floor(p),f=frac(p); f=f*f*(3-2*f);return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);}
};
Waves w;
float2 p=Pos.yx*.01;
"""
mask=open(os.path.join(ROOT,"Tools","occlusion.hlsl"),encoding="utf8").read()
def load(name):
    ob=u.load_asset(D+'/'+name)
    assert ob is not None,name
    return ob
def prop(obj,**kw):
    for k,v in kw.items():obj.set_editor_property(k,v)
def build(name):
    title='P_'+name
    path=D+'/'+title
    mat=load(title) if A.does_asset_exist(path) else u.AssetToolsHelpers.get_asset_tools().create_asset(title,D,u.Material,u.MaterialFactoryNew())
    L.delete_all_material_expressions(mat)
    lake=name=='Lake'
    sand=name=='Sand'
    canopy=name in ('Needle','Blossom')
    shrub=name in ('Bush','Fern','Grass','Floret')
    green=shrub or canopy
    instanced=green or name in ('Crag','Schist','Pine')
    prop(mat,two_sided=True,used_with_instanced_static_meshes=True)
    if lake or sand:prop(mat,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    if lake:prop(mat,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,translucency_pass=u.MaterialTranslucencyPass.MTP_BEFORE_DOF)
    if not (lake or sand):prop(mat,blend_mode=u.BlendMode.BLEND_MASKED)
    nodes={}
    def node(k,kind,**kw):
        n=L.create_material_expression(mat,getattr(u,'MaterialExpression'+kind),-1080,len(nodes)*180-920)
        prop(n,**kw)
        nodes[k]=n
        return n
    node('Col','VertexColor')
    node('Sight','CameraPositionWS')
    node('Pos','WorldPosition',world_position_shader_offset=u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    node('Sec','Time')
    node('UV','TextureCoordinate',coordinate_index=0)
    node('Norm','PixelNormalWS')
    for k in ['Season','EyeLoc','PlayerLoc','CatLoc','BoatLoc','Trail','Bob','School','Veil','Clock','Oar0','Oar1']+['Wake'+str(i) for i in range(7)]:
        node(k,'VectorParameter',parameter_name=k)
    def sampler(key,asset,st):
        n=node(key,'TextureSample',texture=load('T_'+asset),sampler_type=getattr(u.MaterialSamplerType,'SAMPLERTYPE_'+st))
        assert L.connect_material_expressions(nodes['UV'],'',n,'UVs')
    def out(k,code):
        typ='FLOAT1' if k in ('AMBIENT_OCCLUSION','ROUGHNESS','SPECULAR','OPACITY_MASK','OPACITY') else 'FLOAT3'
        if 'w.' in code:code=noise+code
        exp=L.create_material_expression(mat,u.MaterialExpressionCustom,-405,out.y)
        out.y+=240
        inputs=[]
        for key in nodes:
            if re.search(r'\b'+key+r'\b',code):
                i=u.CustomInput()
                prop(i,input_name=key)
                inputs.append(i)
        prop(exp,inputs=inputs,code=code,description=name+' '+k,output_type=getattr(u.CustomMaterialOutputType,'CMOT_'+typ))
        for i in inputs:
            key=str(i.get_editor_property('input_name'))
            outpin='ViewportUV' if key=='Screen' else ''
            if not L.connect_material_expressions(nodes[key],outpin,exp,key):raise RuntimeError('link '+key)
        assert L.connect_material_property(exp,'',getattr(u.MaterialProperty,'MP_'+k)),k
    out.y=-590
    if lake:
        node('Watershed','VectorParameter',parameter_name='Watershed')
        node('BedZ','SceneDepth')
        node('SurfaceZ','PixelDepth')
        node('Screen','ScreenPosition')
        node('Mirror','TextureObjectParameter',parameter_name='Mirror',texture=load('T_Sand_arm'),sampler_type=u.MaterialSamplerType.SAMPLERTYPE_MASKS)
        with open(os.path.join(ROOT,'Tools','lake.hlsl'),encoding='utf8') as f:out('EMISSIVE_COLOR',f.read())
        with open(os.path.join(ROOT,'Tools','Shallows.hlsl'),encoding='utf8') as f:out('OPACITY',f.read())
    elif sand:
        sampler('Dirt',name+'_Diffuse','COLOR')
        with open(os.path.join(ROOT,'Tools','Pebbles.hlsl'),encoding='utf8') as f:out('EMISSIVE_COLOR',f.read())
    else:
        if shrub:sampler('Cutout',name+'_Alpha','MASKS')
        out('OPACITY_MASK',('float cut=saturate(Cutout.r*1.28);' if shrub else 'float cut=1.;')+mask)
        if green:
            out('WORLD_POSITION_OFFSET',"""float breeze=sin(Pos.y*.008+Sec*1.16)+.51*sin(Pos.x*.029+Sec*2.32);
float k=(.64+1.47*saturate(Pos.z*.002))*(1+.91*Season.y);
return float3(.49,1,.29)*breeze*k;""")
        if not canopy:
            sampler('Albedo',name+'_Diffuse','COLOR')
            sampler('ARM',name+'_arm','MASKS')
            sampler('Detail',name+'_nor_dx','NORMAL')
        if name=='Clay':
            sampler('GrassColor','Floor_Diffuse','COLOR')
            sampler('GrassNormal','Floor_nor_dx','NORMAL')
            sampler('GrassARM','Floor_arm','MASKS')
        blend='float path=smoothstep(.155,.436,Col.r-Col.b*.62+(.5-w.n(p*5.2))*.19);' if name=='Clay' else ''
        if not canopy:
            out('NORMAL',blend+('return normalize(lerp(GrassNormal,Detail,path));' if name=='Clay' else 'return Detail;'))
            out('ROUGHNESS',blend+'return clamp('+('lerp(GrassARM.g,ARM.g,path)' if name=='Clay' else 'ARM.g')+'-.38*Season.y*saturate(Norm.z)+.11*Season.x,.15,.96);')
            out('AMBIENT_OCCLUSION',blend+('return lerp(GrassARM.r,ARM.r,path);' if name=='Clay' else 'return ARM.r;'))
        else:out('ROUGHNESS','return .81-.30*Season.y;')
        out('SPECULAR','return .29+.20*Season.y;')
        color={
          'Clay':'lerp(GrassColor.rgb*float3(.77,1.33,.61),sqrt(Albedo.rgb)*float3(1.16,1.04,.89),path)',
          'Wood':'pow(Col.rgb,1.54)*(.20+Albedo.rgb*1.39)*float3(.74,1.02,1.12)',
          'Stone':'pow(Col.rgb,1.73)*(.34+Albedo.rgb*2.56)',
          'Tile':'pow(Col.rgb,1.9)*(.44+Albedo.rgb*3.36)',
          'Pine':'sqrt(Albedo.rgb)*float3(.51,.41,.32)',
          'Needle':'lerp(float3(.012,.045,.024),float3(.187,.305,.054),pow(UV.x,1.56))*(.29+UV.y)',
          'Blossom':'lerp(float3(.165,.028,.037),float3(.98,.648,.594),UV.x)*(.47+.79*UV.y)',
          'Crag':'pow(Albedo.rgb,.82)*float3(.86,.95,1.15)','Schist':'pow(Albedo.rgb,.82)*float3(.91,.98,1.21)',
        }.get(name,'Albedo.rgb*float3(.87,1.23,.71)')
        shade=blend+'float3 col='+color+';'+"""
float2 q=p+Pos.z*.006;
float m=w.n(q*.64);
float dapple=w.n(p*1.34+Sec*.044)*.72+w.n(p*3.1-Sec*.027)*.28;
float up=saturate(Norm.z);
float wet=1.-.37*Season.y-.28*(1.-smoothstep(.0,41.,Pos.z));
float dust=smoothstep(.36,.92,up*.81+.18*m+dapple*.14)*Season.x;
float3 local=col*(.85+.24*m)*wet*(.73+.35*smoothstep(.26,.62,dapple));
"""
        out('BASE_COLOR',shade+'return lerp(local,float3(.655,.757,.91)*(.82+.17*dapple),dust);')
        out('EMISSIVE_COLOR',shade+"""float3 hemi=lerp(float3(.227,.267,.334),float3(.32,.397,.468),up);
float3 lift=lerp(hemi,hemi*float3(1.33,.84,.66),Season.z);
return (local*lift*(.77+.32*dapple)+dust*float3(.105,.128,.165))"""+('*1.63;' if green else ';'))
    L.recompile_material(mat)
    A.save_loaded_asset(mat,False)
    u.log('SURFACE '+title)
    return mat
if globals().get('WATER_SURFACE_ONLY',False):
    build("Lake")
    u.log("WATER SURFACE READY")
elif os.path.basename(__file__)=='pbr.py' and globals().get('LAKE_ONLY',False):
    build("Sand")
    build("Lake")
    u.log("LAKE READY")
else:
    mats={n:build(n) for n in ['Lake','Sand','Crag','Schist','Pine','Fern','Bush','Grass','Floret','Clay','Stone','Wood','Tile','Needle','Blossom']}
    for n,meta in json.load(open(os.path.join(ROOT,'Art','Library','library.json'))).items():
        mesh=load(n)
        mesh.set_material(0,mats[meta['surface']])
        A.save_loaded_asset(mesh,True)
    u.log('PBR READY')

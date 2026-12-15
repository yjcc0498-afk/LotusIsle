import unreal as u, glob, os
lib=u.MaterialEditingLibrary
assets=u.EditorAssetLibrary
tools=u.AssetToolsHelpers.get_asset_tools()
folder='/Game/Garden'
for filename in ([] if globals().get("FIELD_ONLY") else glob.glob(os.path.join(os.path.dirname(__file__),'*.wav'))):
    t=u.AssetImportTask()
    for k,v in dict(filename=filename,destination_path=folder,automated=True,replace_existing=True,save=True).items():
        t.set_editor_property(k,v)
    if not assets.does_asset_exist(folder+'/'+os.path.basename(filename)[:-4]):
        tools.import_asset_tasks([t])
        for p in t.get_editor_property('imported_object_paths'):
            a=u.load_asset(p)
            if a.get_name() in ('Lake','Rainfall'):
                a.set_editor_property('looping',True)
                assets.save_loaded_asset(a)
noise="""
struct Waves {
 float hash(float2 v){float3 p=frac(v.xyx*float3(.1031,.1030,.0973));p+=dot(p,p.yzx+33.33);return frac((p.x+p.y)*p.z);}
 float n(float2 p){float2 i=floor(p),f=frac(p); f=f*f*(3-2*f);return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);}
};
Waves w;
float2 p=Pos.yx*.01;
"""
def mat(name,base=None,emit=None,alpha=None,wpo=None,mask=None):
    path=folder+'/'+name
    m=u.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    m.set_editor_property('two_sided',True)
    if name in ('Brocade','Brocade34'):
        m.set_editor_property('used_with_skeletal_mesh',True)
    if not base:m.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
    if alpha:m.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
    nodes={k:lib.create_material_expression(m,c,-950,i*200) for i,(k,c) in enumerate([('Col',u.MaterialExpressionVertexColor),('Pos',u.MaterialExpressionWorldPosition),('Sec',u.MaterialExpressionTime)])}
    if name in ('Brocade','Brocade34'):
        for i,key in enumerate(['ClothRG','ClothB']):
            node=lib.create_material_expression(m,u.MaterialExpressionTextureCoordinate,-910,760+200*i)
            node.set_editor_property('coordinate_index',i)
            nodes[key]=node
    if mask:
        nodes['Sight']=lib.create_material_expression(m,u.MaterialExpressionCameraPositionWS,-1100,-200)
        m.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        for i,k in enumerate(['PlayerLoc','CatLoc','EyeLoc','Veil']):
            node=lib.create_material_expression(m,u.MaterialExpressionVectorParameter,-980,680+i*220)
            node.set_editor_property('parameter_name',k)
            nodes[k]=node
    if name in ('Leaves','Cover','Silk','Deep','Reflection'):
        for i,k in enumerate(['Season','BoatLoc']):
            node=lib.create_material_expression(m,u.MaterialExpressionVectorParameter,-1200,-450+i*240)
            node.set_editor_property('parameter_name',k)
            nodes[k]=node
        nodes['Norm']=lib.create_material_expression(m,u.MaterialExpressionPixelNormalWS,-1030,-650)
    nodes['Pos'].set_editor_property('world_position_shader_offset',u.WorldPositionIncludedOffsets.WPT_EXCLUDE_ALL_SHADER_OFFSETS)
    for i,(prop,code) in enumerate([('OPACITY_MASK',mask),('BASE_COLOR',base),('EMISSIVE_COLOR',emit),('OPACITY',alpha),('WORLD_POSITION_OFFSET',wpo),('ROUGHNESS','return .86;' if base else None)]):
        if not code:continue
        exp=lib.create_material_expression(m,u.MaterialExpressionCustom,-460,i*200)
        inputs=[]
        for k in nodes:
            if k in code or (k=='Pos' and 'w.' in code):
                ci=u.CustomInput()
                ci.set_editor_property('input_name',k)
                inputs.append(ci)
        exp.set_editor_property('inputs',inputs)
        exp.set_editor_property('code',(noise if 'w.' in code else '')+code)
        exp.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1 if prop in ('ROUGHNESS','OPACITY','OPACITY_MASK') else u.CustomMaterialOutputType.CMOT_FLOAT3)
        for ci in inputs:
            k=str(ci.get_editor_property('input_name'))
            assert lib.connect_material_expressions(nodes[k],'',exp,k)
        assert lib.connect_material_property(exp,'',getattr(u.MaterialProperty,'MP_'+prop))
    lib.recompile_material(m)
    assets.save_loaded_asset(m)
    u.log('Built '+name)
if not globals().get('FIELD_ONLY'):
    mat('Earth','float2 q=p+Pos.z*.007; return Col.rgb*Col.rgb*(.58+.42*w.n(q*2)+.27*w.n(q*13)+.17*w.n(q*70));','return Col.rgb*Col.rgb*float3(.28,.37,.52);')
    mask="float cut=1.;"+open(os.path.join(os.path.dirname(__file__),"occlusion.hlsl"),encoding="utf8").read()
    mat('Lantern',emit="""
    float3 ray=normalize(EyeLoc.rgb-Pos);
    float3 d=Pos-PlayerLoc.rgb;
    float3 e=Pos-CatLoc.rgb;
    float proximity=max((1-smoothstep(60.,157.,length(d-ray*dot(d,ray))))*smoothstep(20.,85.,dot(d,ray)),(1-smoothstep(35.,112.,length(e-ray*dot(e,ray))))*smoothstep(15.,50.,dot(e,ray)));
    return Col.rgb*Col.rgb*lerp(3.6,.58,proximity);
    """,mask=mask)
    mat('Brocade','return pow(saturate(float3(ClothRG.xy,ClothB.x)),1.78);','return pow(saturate(float3(ClothRG.xy,ClothB.x)),1.86)*float3(.44,.45,.53);')
    mat('Drizzle',emit='return Col.rgb*Col.rgb*1.32;',alpha='return .48;')
    mat('Snowfall',emit='return Col.rgb*1.7;',alpha='return .87;')
    surface="""
    float2 q=p+float2(.37,.67)*Pos.z*.01;
    float fine=w.n(q*52),dirt=w.n(q*3+fine*.18),big=w.n(q*.9);
    float up=saturate(Norm.z);
    float3 c=Col.rgb*Col.rgb;
    float stone=1-smoothstep(.05,.20,max(c.r,c.g)-min(c.r,c.g)+abs(c.b-c.r));
    float vein=w.n(q*float2(2.4,12)+dirt*2.4+big);
    float grain=w.n(float2(p.x*35+sin(p.y*1.9)*1.7,Pos.z*.031+p.y*3.4));
    float weathering=lerp(.72+.37*grain,.47+.59*vein+.16*big,stone);
    float3 rock=lerp(c,c*float3(.47,.68,.28),stone*up*smoothstep(.5,.78,dirt*.38+big*.62)*.85);
    rock*=weathering*(.58+.41*dirt+.24*fine+.18*w.n(q*148));
    float light=w.n(p*.56+Sec*.035)+.38*w.n(q*3.4+Sec*.05);
    rock*=.81+.23*smoothstep(.26,.94,light);
    rock*=1-Season.y*.28;
    return lerp(rock,float3(.72,.855,.99)*(.68+fine*.24),Season.x*smoothstep(.42,.81,up*.75+big*.27+dirt*.17));
    """
    for name in ['Cover','Leaves']:
        mat(name,surface,'return Col.rgb*Col.rgb*float3(.31,.39,.50)*(1.0-.29*Season.y)+Season.x*.095*saturate(Norm.z);',mask=mask,
            wpo='float strength=1.0+2.3*saturate(Pos.z*.002);return float3(.43,1,.21)*strength*(sin(Pos.y*.008+Sec*1.27)+.5*sin(Pos.x*.023+Sec*2.1));' if name=='Leaves' else None)
    mat('Bloom',emit='return Col.rgb*Col.rgb*3.6;')
    mat('Reflection',emit='return Col.rgb*Col.rgb*float3(.115,.225,.32)*(1-Season.y*.3);',wpo='float a=w.n(p*float2(2,16)+Sec*.42);return float3(7,15,1)*(a-.5);')
    mat('Silk',emit="""
    float2 q=p*float2(.69,3.5);
    float a=w.n(q+Sec*.34),b=w.n(q*2.7-Sec*.6);
    float c=w.n(q*7+Sec*.91);
    float v=a*.45+b*.31+c*.24;
    float clouds=w.n(p*.077+Sec*.012)*.73+w.n(p*.23+v*.24)*.27;
    float3 sky=lerp(float3(.027,.116,.158),float3(.22,.45,.66),clouds*clouds+.13*v);
    sky+=float3(.29,.32,.35)*smoothstep(.54,.91,clouds)*.6;
    float sun=smoothstep(.685,.84,v)*smoothstep(.39,.8,clouds);
    float k=Season.z;
    float path=exp(-abs(p.x-3.5+1.3*sin(.21*p.y)+3.3*(v-.5))*.27);
    float3 gold=lerp(float3(.14,.068,.139),float3(.96,.396,.14),saturate(.72*clouds+.43*path));
    gold+=float3(1,.54,.101)*pow(path,3)*smoothstep(.40,.69,v)*1.3;
    sky=lerp(sky,gold,k);
    sky=lerp(sky,float3(.28,.48,.60),Season.x*.38);
    sky*=1-Season.y*.46;
    float drop=0;
    for(int layer=0;layer<2;layer++){
        float2 grid=p*(1.15+.87*layer)+.321*layer;
        float2 cell=floor(grid);
        float r=w.hash(cell);
        float2 seed=.24+.52*float2(w.hash(cell+57),w.hash(cell+134));
        float phase=frac(Sec*(.92+.45*r)+r*19);
        float d=abs(length(frac(grid)-seed)-(.182+.104*r)*phase);
        drop+=(1-smoothstep(.005,.042,d))*(1-phase)*smoothstep(.32,.79,r);
    }
    float2 off=p-BoatLoc.xy;
    float arc=length(off*float2(1,.94))+.17*a;
    float swell=pow(saturate(.5+.5*cos(arc*16-Sec*5)),9)*exp(-abs(arc-1.94)*1.7);
    float lines=pow(saturate(.5+.5*cos(a*18+b*5+c*3)),15)*.029;
    return sky*(.74+v*.49)+lines+float3(1.9,1.8,1.49)*sun*(1-.62*Season.y)+.28*drop*Season.y+swell*(.085+.53*BoatLoc.z);
    """,alpha='return .48+.23*w.n(p*.21)+Season.z*.17;')
    mat('Deep',emit='return lerp(float3(.022,.102,.152)+float3(.07,.13,.18)*w.n(p*.048),float3(.16,.078,.13),Season.z);')

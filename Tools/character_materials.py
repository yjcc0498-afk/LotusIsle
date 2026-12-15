"""Build the six vertex-coloured character surfaces used by the V3.5 rigs.

UV0 is a 30 cm surface projection. Fine detail fades below pixel resolution
so distant cloth and hair remain stable while the character moves.
"""
import os
import re
import unreal as u

CHARACTER_SURFACES = ('Cloth35', 'Skin35', 'Hair35', 'Metal35', 'Leather35', 'Eyes35')


def build_character_materials():
    library = u.MaterialEditingLibrary
    assets = u.EditorAssetLibrary
    tools = u.AssetToolsHelpers.get_asset_tools()
    folder = '/Game/Garden'
    result = {}
    helpers = """
struct Surface {
 float hash(float2 p) { return frac(sin(dot(p,float2(127.1,311.7)))*43758.5453); }
 float noise(float2 p) {
  float2 i=floor(p), f=frac(p); f=f*f*(3-2*f);
  return lerp(lerp(hash(i),hash(i+float2(1,0)),f.x),
              lerp(hash(i+float2(0,1)),hash(i+1),f.x),f.y);
 }
 float wave(float v) {
  float fade=1-smoothstep(.18,.65,fwidth(v));
  return sin(v*6.2831853)*fade;
 }
};
Surface s;
"""
    # FBX vertex colours are stored as sRGB bytes. Decode once at the shader
    # boundary. The small fill term keeps faces readable under the blue rim.
    colour = 'float3 c=pow(saturate(Col.rgb),2.2);\n'
    settings = {
        'Cloth35': dict(
            base=colour+'float weave=s.wave(UV.x*112)*s.wave(UV.y*112); return c*(.975+.025*weave+.035*(s.noise(UV*7)-.5));',
            rough='return .76+.035*s.wave(UV.x*112)*s.wave(UV.y*112);',
            normal='return normalize(float3(s.wave(UV.x*112)*.045,s.wave(UV.y*112)*.045,1));',
            spec='.22', fill='.15'),
        'Skin35': dict(
            base=colour+'return c*float3(1.015,.985,.98);',
            rough='return .57+.025*(s.noise(UV*95)-.5);',
            spec='.26', fill='.28'),
        'Hair35': dict(
            base=colour+'return c*(.94+.10*s.wave(UV.y*55));',
            rough='return .36+.035*s.wave(UV.y*55);',
            normal='return normalize(float3(0,s.wave(UV.y*55)*.035,1));',
            spec='.35', fill='.12'),
        'Metal35': dict(
            base=colour+'return c*(.97+.03*s.noise(UV*80));',
            rough='return .31+.045*s.noise(UV*56);',
            metallic='.64', spec='.5', fill='.14'),
        'Leather35': dict(
            base=colour+'return c*(.94+.08*s.noise(UV*68));',
            rough='return .66+.07*s.noise(UV*68);',
            normal='return normalize(float3((s.noise(UV*90)-.5)*.035,(s.noise(UV.yx*90+17)-.5)*.035,1));',
            spec='.29', fill='.045'),
        'Eyes35': dict(
            base=colour+'return c;',
            rough='return .29;', spec='.4', fill='.29'),
    }
    for name in CHARACTER_SURFACES:
        path = folder+'/'+name
        material = u.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
        library.delete_all_material_expressions(material)
        material.set_editor_property('two_sided', True)
        material.set_editor_property('used_with_skeletal_mesh', True)
        material.set_editor_property('shading_model', u.MaterialShadingModel.MSM_DEFAULT_LIT)
        material.set_editor_property('blend_mode', u.BlendMode.BLEND_OPAQUE)
        nodes = {
            'Col': library.create_material_expression(material, u.MaterialExpressionVertexColor, -900, -150),
            'UV': library.create_material_expression(material, u.MaterialExpressionTextureCoordinate, -900, 100),
        }
        nodes['UV'].set_editor_property('coordinate_index', 0)

        def output(prop, code, row):
            expression = library.create_material_expression(material, u.MaterialExpressionCustom, -350, row*180)
            inputs = []
            for key in nodes:
                if re.search(r'\b'+key+r'\b', code):
                    item = u.CustomInput()
                    item.set_editor_property('input_name', key)
                    inputs.append(item)
            expression.set_editor_property('inputs', inputs)
            expression.set_editor_property('code', (helpers if 's.' in code else '')+code)
            expression.set_editor_property('description', name+' '+prop)
            vector = prop in ('BASE_COLOR', 'NORMAL', 'EMISSIVE_COLOR')
            expression.set_editor_property('output_type', u.CustomMaterialOutputType.CMOT_FLOAT3 if vector else u.CustomMaterialOutputType.CMOT_FLOAT1)
            for item in inputs:
                key = str(item.get_editor_property('input_name'))
                assert library.connect_material_expressions(nodes[key], '', expression, key), (name, key)
            assert library.connect_material_property(expression, '', getattr(u.MaterialProperty, 'MP_'+prop)), (name, prop)

        config = settings[name]
        outputs = [('BASE_COLOR', config['base']), ('ROUGHNESS', config['rough']),
                   ('SPECULAR', 'return '+config['spec']+';'),
                   ('METALLIC', 'return '+config.get('metallic', '0')+';'),
                   ('EMISSIVE_COLOR', colour+'return c*'+config['fill']+';')]
        if 'normal' in config:
            outputs.append(('NORMAL', config['normal']))
        for row, (prop, code) in enumerate(outputs):
            output(prop, code, row)
        library.recompile_material(material)
        assets.save_loaded_asset(material, False)
        result[name] = material
        u.log('CHARACTER SURFACE '+name)
    return result


if os.path.basename(__file__) == 'character_materials.py':
    build_character_materials()

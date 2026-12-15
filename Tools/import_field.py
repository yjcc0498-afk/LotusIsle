"""Field recordings, translucent mist and highlights for the six expedition areas."""
from pathlib import Path
import runpy
import unreal as u
root=Path(__file__).resolve().parent
tools=u.AssetToolsHelpers.get_asset_tools()
for wav in (root/'Field').glob('*.wav'):
    task=u.AssetImportTask()
    for k,v in dict(filename=str(wav),destination_path='/Game/Garden',automated=True,replace_existing=True,save=True).items():
        task.set_editor_property(k,v)
    tools.import_asset_tasks([task])
    sound=u.load_asset('/Game/Garden/'+wav.stem)
    assert isinstance(sound,u.SoundWave)
    sound.set_editor_property('looping',not wav.stem.startswith('Bell'))
    u.EditorAssetLibrary.save_loaded_asset(sound,False)
mat=runpy.run_path(str(root/'materials.py'),init_globals={'FIELD_ONLY':True})['mat']
mat('SpringWater',emit="""
float moving=w.n(p*float2(1.52,4.39)+float2(.13,.79)*Sec+Pos.z*.017);
float glow=pow(saturate(.55+.46*cos(p.y*15.+moving*16.+Sec*3.3)),6.);
return Col.rgb*Col.rgb*(.53+.39*moving)+float3(.36,.62,.68)*glow*.56;
""",alpha='return .64+.13*w.n(p*2.52+Sec*.4);')
mat('GroundMist',emit='return float3(.49,.68,.75)*Col.r;',alpha="""
float a=w.n(p*float2(.67,1.62)+float2(.42,.1)*Sec+Pos.z*.018);
float b=w.n(p*float2(.15,.46)-float2(.12,.019)*Sec);
return saturate((a+.71*b-.53)*.36)*Col.g*Col.r;
""")
mat('BeachSand',base="""
float s=w.n(p*1.39)+.19*w.n(p*44.);
float band=smoothstep(.04,.77,Pos.z*.01);
return lerp(float3(.284,.164,.081),float3(.93,.71,.404),band)*(.71+.47*s);
""",emit="""
float s=w.n(p*2.31)*.47+.69;
return lerp(float3(.036,.098,.084),float3(.286,.244,.158),smoothstep(-.27,.63,Pos.z*.01))*s;
""")
mat('MoonWash',emit="""
float wisp=w.n(p*2.1+Sec*.28+Pos.z*.017);
float edge=pow(saturate(.51+.52*cos(Pos.z*.074-wisp*2.1+Sec*1.4)),9.);
return Col.rgb*Col.rgb*(.53+.48*wisp)+float3(.064,.21,.24)*(.3+.76*wisp+edge);
""",alpha="""
return saturate(.26+.32*w.n(p*float2(1.8,4.4)+Sec*.35+Pos.z*.019)+.23*Col.r);
""")
mat('Brocade34',base="""
float3 dye=pow(saturate(float3(ClothRG.xy,ClothB.x)),1.85);
float fine=sin(6.28*Pos.z*2.3)*cos(6.28*Pos.y*1.9);
return dye*(.972+.026*fine+.046*w.n(p*48));
""",emit='return pow(saturate(float3(ClothRG.xy,ClothB.x)),1.96)*float3(.43,.435,.53);')
u.log('FIELD ASSETS READY')

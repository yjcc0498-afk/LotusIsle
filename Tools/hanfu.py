"""Seven travellers and residents, plus two compatible travelling outfits.

The character silhouette is sculpted independently from the existing rig.
Bone names and reference pivots remain compatible with the runtime poses.
"""
import bpy, os
from collections import Counter
from math import pi,sin,cos,asin,exp
from mathutils import Vector
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.context.scene.unit_settings.system='METRIC'
bpy.context.scene.unit_settings.scale_length=.01
base=os.path.join(os.path.dirname(os.path.abspath(__file__)),'People34')
os.makedirs(base,exist_ok=True)
# Model space: +Y faces the viewer, X is lateral. Mirror Y when writing the mesh.
def xyz(p):return (p[0],-p[1],p[2])
MATERIAL_NAMES=('Cloth35','Skin35','Hair35','Metal35','Leather35','Eyes35')

def material(name):
    mat=bpy.data.materials.get(name) or bpy.data.materials.new(name)
    mat.use_nodes=True
    nodes=mat.node_tree.nodes
    shader=nodes.get('Principled BSDF')
    color=nodes.new('ShaderNodeVertexColor')
    color.layer_name='Color'
    mat.node_tree.links.new(color.outputs['Color'],shader.inputs['Base Color'])
    roughness,metallic={'Cloth35':(.68,0),'Skin35':(.46,0),'Hair35':(.43,0),
                        'Metal35':(.27,.72),'Leather35':(.57,0),'Eyes35':(.18,0)}[name]
    shader.inputs['Roughness'].default_value=roughness
    shader.inputs['Metallic'].default_value=metallic
    if name=='Cloth35':
        shader.inputs['Sheen Weight'].default_value=.24
    if name=='Skin35':
        shader.inputs['Subsurface Weight'].default_value=.075
    return mat

MATERIALS=[material(name) for name in MATERIAL_NAMES]
def character(style,name,outfit=0):
    verts,faces,cols,weights,vertex_materials=[],[],[],[],[]
    girl=style in (1,2,3)
    elder=style in (5,6)
    # Use the same remap for vertices and pivots, including the hand sockets.
    # Keep this reference mapping stable for the runtime's existing skeletons.
    def fit(p,b):
        x,y,z=p
        if isinstance(b,str) and b in ('neck','gaze') and (z>120 or elder and z!=119):
            crown=[1.,1.02,1.,1.,1.03,.98,1.05][style]
            return x*.492*crown,y*.487,152.6+(z-144)*.50
        return x*[.81,.773,.784,.856,.842,.785,.974][style],y*(.87 if style in (3,6) else .825),z*1.138
    bones={}
    def bone(b,p,parent='root'): bones[b]=(p,parent)
    bone('root',(0,0,0),None)
    bone('pelvis',(0,0,74))
    bone('spine',(0,0,79),'pelvis')
    bone('neck',(0,0,119),'spine')
    bone('gaze',(0,27,144),'neck')
    bone('hem',(0,0,78),'pelvis')
    for side,j in [('L',-1),('R',1)]:
        bone('hip'+side,(j*11,0,72),'pelvis')
        bone('knee'+side,(j*11,0,39),'hip'+side)
        bone('ankle'+side,(j*11,0,11),'knee'+side)
        bone('arm'+side,(j*21,0,111),'spine')
        bone('elbow'+side,(j*32,0,89),'arm'+side)
        bone('hand'+side,(j*36,5,68),'elbow'+side)
        bone('silk'+side,(j*12,-21,88),'spine')
        bone('tail'+side,(j*18,-29,56),'silk'+side)
    def category(col,b):
        if b=='gaze':return 5
        if col==skin or col in (0xac765b,0x8d5c42,0x9c725e,0x82573f,0xc68c6d,0x986545,0xc58c6b,0xa16c4c,0xaa6c60,0x8e6250,0xd89d86,0xbd8869,0xb0805e,0x925f43):return 1
        if b=='neck' and col in (hair,0xaaa08d,0x4b3b2f,0x3b2a29,ink):return 2
        if col==gold:return 3
        return 0
    def v(p,col,b,shade=1,mat=None):
        q=fit(p,b)
        if isinstance(b,str) and b in ('neck','gaze'):
            # All head details, including locks below the chin, use one frame.
            # Keep eye height fixed for the gaze bone and broaden the silhouette
            # to make the expression legible in the isometric camera.
            x,y,z=p
            crown=[1.,1.02,1.,1.,1.03,.98,1.05][style]
            q=(x*.561*crown,y*.531,152.6+(z-144)*.565)
        verts.append(xyz(q))
        cols.append([min(1,((col>>i)&255)/255*shade) for i in (16,8,0)]+[1])
        weights.append(b if isinstance(b,dict) else {b:1.})
        vertex_materials.append(category(col,b) if mat is None else mat)
        return len(verts)-1
    def surface(rows,k):
        for prev,cur in zip(rows,rows[1:]):
            for i in range(k):
                j=(i+1)%k
                faces.append((prev[i],cur[i],cur[j],prev[j]))
    def rings(layers,col,b,k=48,flute=0,mat=None):
        # Interpolate the section profiles before building the surface so the
        # chest, jaw and sleeves have continuous curves between design points.
        expanded=[]
        for index,layer in enumerate(layers[:-1]):
            before=layers[max(0,index-1)]
            end=layers[index+1]
            after=layers[min(len(layers)-1,index+2)]
            for sample in range(3):
                t=sample/3
                section=[]
                for axis in range(5):
                    a,c,d,e=before[axis],layer[axis],end[axis],after[axis]
                    section.append(.5*(2*c+(d-a)*t+(2*a-5*c+4*d-e)*t*t+(3*c-a-3*d+e)*t*t*t))
                start_color=layer[5] if len(layer)>5 else col
                end_color=end[5] if len(end)>5 else col
                section.append(sum(round(((start_color>>shift)&255)*(1-t)+((end_color>>shift)&255)*t)<<shift for shift in (0,8,16)))
                start_bone=layer[6] if len(layer)>6 else b
                end_bone=end[6] if len(end)>6 else b
                if isinstance(start_bone,str) and start_bone==end_bone:
                    section.append(start_bone)
                else:
                    first={start_bone:1.} if isinstance(start_bone,str) else start_bone
                    last={end_bone:1.} if isinstance(end_bone,str) else end_bone
                    section.append({name:first.get(name,0)*(1-t)+last.get(name,0)*t for name in first.keys()|last.keys()})
                expanded.append(section)
        expanded.append(layers[-1])
        rows=[]
        surface_mat=category(col,b) if mat is None else mat
        for i,layer in enumerate(expanded):
            x,y,z,w,d=layer[:5]
            c=layer[5] if len(layer)>5 else col
            boneid=layer[6] if len(layer)>6 else b
            row=[]
            for j in range(k):
                a=j*2*pi/k
                fold=sin(a*10)*flute
                row.append(v((x+w*cos(a)*(1+fold),y+d*sin(a)*(1+fold),z),c,boneid,(.99+.01*cos(a*10)) if flute else 1,mat=surface_mat))
            rows.append(row)
        surface(rows,k)
        faces.extend([tuple(rows[0]),tuple(reversed(rows[-1]))])
    def ball(p,d,c,b,k=24,m=14,tilt=0,mat=None):
        x,y,z=p;w,h,l=d;rows=[]
        for i in range(m+1):
            a=(i/m-.5)*3.124
            row=[]
            for j in range(k):
                t=j*2*pi/k;xx=w*cos(t)*cos(a);zz=l*sin(a)
                row.append(v((x+xx*cos(tilt)-zz*sin(tilt),y+h*sin(t)*cos(a),z+zz*cos(tilt)+xx*sin(tilt)),c,b,.98+.02*sin(a),mat=mat))
            rows.append(row)
        surface(rows,k)
        faces.extend([tuple(rows[0]),tuple(reversed(rows[-1]))])
    def thread(pts,r,c,b,k=10,mat=None):
        pts=list(map(Vector,pts))
        rows=[]
        for i,p in enumerate(pts):
            w=(pts[min(i+1,len(pts)-1)]-pts[max(0,i-1)]).normalized()
            u=w.cross(Vector((0,0,1) if abs(w.z)<.97 else (1,0,0))).normalized()
            y=w.cross(u)
            row=[v(p+(u*cos(2*pi*j/k)+y*sin(2*pi*j/k))*(r[i] if isinstance(r,list) else r),c,b,mat=mat) for j in range(k)]
            rows.append(row)
        surface(rows,k)
    def smooth_path(pts,radii):
        pts=list(map(Vector,pts))
        curve=[];widths=[]
        for i in range(len(pts)-1):
            a,b,c0,d=pts[max(0,i-1)],pts[i],pts[i+1],pts[min(len(pts)-1,i+2)]
            for sample in range(4):
                t=sample/4
                curve.append(.5*(2*b+(c0-a)*t+(2*a-5*b+4*c0-d)*t*t+(3*b-a-3*c0+d)*t*t*t))
                widths.append(radii[i]*(1-t)+radii[i+1]*t)
        curve.append(pts[-1]);widths.append(radii[-1])
        return curve,widths
    def lock(pts,radii,c,k=14,depth=.55):
        """A continuous tapered lock with a smooth silhouette at each bend."""
        curve,widths=smooth_path(pts,radii)
        rows=[]
        for i,p in enumerate(curve):
            tangent=(curve[min(i+1,len(curve)-1)]-curve[max(0,i-1)]).normalized()
            across=tangent.cross(Vector((0,1,0))).normalized()
            outward=across.cross(tangent).normalized()
            row=[]
            for n in range(k):
                a=2*pi*n/k
                ridge=1+.035*cos(a*5+i*.13)
                row.append(v(p+across*cos(a)*widths[i]*ridge+outward*sin(a)*widths[i]*depth,c,'neck',.96+.04*cos(a),mat=2))
            rows.append(row)
        surface(rows,k)
        faces.extend([tuple(rows[0]),tuple(reversed(rows[-1]))])
    def cloth_band(pts,widths,c,b='spine',thickness=.38,trim=None):
        """A flat curved lapel with a thin fabric edge instead of a round tube."""
        points,radii=smooth_path(pts,widths)
        rows=[]
        borders=[[],[]]
        for i,p in enumerate(points):
            tangent=points[min(i+1,len(points)-1)]-points[max(0,i-1)]
            across=Vector((tangent.z,0,-tangent.x)).normalized()*radii[i]
            # Eight corners give the fabric a softly rolled, visible edge.
            depth=Vector((0,thickness,0))
            rows.append([v(p-across*.94+depth,c,b,mat=0),v(p+across*.94+depth,c,b,mat=0),
                         v(p+across+depth*.55,c,b,mat=0),v(p+across-depth*.55,c,b,.94,mat=0),
                         v(p+across*.94-depth,c,b,.9,mat=0),v(p-across*.94-depth,c,b,.9,mat=0),
                         v(p-across-depth*.55,c,b,.94,mat=0),v(p-across+depth*.55,c,b,mat=0)])
            for side,sign in enumerate((-1,1)):
                borders[side].append(p+across*.82*sign+Vector((0,thickness+.12,0)))
        surface(rows,8)
        faces.extend([tuple(rows[0]),tuple(reversed(rows[-1]))])
        if trim is not None:
            for border in borders:thread(border,.15,trim,b,8,mat=0)
    skin=0xffcfaa;ink=0x201824;hair=0x30232a;gold=0xf2ba61;cream=0xffedc1;red=0xcf3827
    coat=[0x197673,0xc64c38,0x77549b,0xe2be88,0x264773,0x956e46,0x426068][style]
    shade=[0x143648,0x702530,0x382958,0x8f4324,0x192b50,0x50372b,0x243442][style]
    pale=[0x92cfaf,0xffb087,0xd8b8eb,0xf8e7c1,0x91bade,0xe9cda5,0xbd934e][style]
    hair=[0x242231,0x2b1c26,0x29202d,0x442e26,0x202337,0xbfb4a1,0x43382d][style]
    skin=[0xffd4ab,0xffd5b3,0xffdfbd,0xf8c093,0xedb484,0xe2a67a,0xc68050][style]
    if outfit==1:
        coat,shade,pale,red=0x9e4532,0x442836,0xf4b563,0xffaa3c
    if outfit==2:
        coat,shade,pale,cream=0xc8e5e4,0x22466b,0x7eb4cb,0xfdf4d7
    # Pleated lower robe and overlapping coloured borders.
    h=([34,18,15,19,45,29,49][style] if not outfit else (44 if outfit==1 else 25))
    # Split the traveller's lapels into two curved panels; the trousers show in stride.
    layers=[(h,33,28,shade),(h+.6,33.2,28.2,cream),(h+1.5,33,28,gold),
        (h+2.1,32.8,27.8,shade),(h+4.7,32.2,27.2,shade),(h+5.2,32,27,coat),
        (h+13,29.5,24.8,coat),(61,25.8,21.4,coat),(70,23.4,19.2,coat),(79,21,17,shade)]
    profiles=[]
    for index,layer in enumerate(layers[:-1]):
        end=layers[index+1]
        before=layers[max(0,index-1)]
        after=layers[min(len(layers)-1,index+2)]
        for sample in range(3):
            t=sample/3
            shape=[]
            for axis in range(3):
                a,c,d,e=before[axis],layer[axis],end[axis],after[axis]
                shape.append(.5*(2*c+(d-a)*t+(2*a-5*c+4*d-e)*t*t+(3*c-a-3*d+e)*t*t*t))
            shape.append(layer[3] if t<.5 else end[3])
            profiles.append(shape)
    profiles.append(layers[-1])
    rows=[]
    for z,w,d,c in profiles:
        r=[]
        for k in range(65):
            slit=(0 if girl else .36)*max(0,(69-z)/(69-h))
            a=pi*.5+slit+(2*pi-2*slit)*k/64
            fall=max(0,min(1,(79-z)/(79-h)))
            fold=1+fall*(.018*sin(10*a+.32*fall)+.011*sin(6*a-.2))
            r.append(v((w*cos(a)*fold,(d*sin(a)*fold-1),z+(4 if not girl else 0)*cos(a)),
                       cream if k in (0,64) else c, 'hem' if z<65 else 'pelvis',.985+.015*cos(a*10),mat=0))
        rows.append(r)
    for prev,cur in zip(rows,rows[1:]):
        for i in range(64):faces.append((prev[i],cur[i],cur[i+1],prev[i+1]))
    for i in range(18):
        a=2*pi*i/18
        if girl:ball((31*cos(a),-1+26*sin(a),h+8),(.38,.38,.8),cream,'hem',10,7,mat=0)
    # Overlapping cloud stitches along the moving lower hem, sewn to its
    # own pleats. Placing each motif in local polar coordinates avoids clipping.
    for j in range(14):
        a=pi*.5+(j+.5)*pi/7
        if not girl and (j<1 or j>12):continue
        def embroidery(phi,up):
            fold=1+.042*sin(phi*10)
            return (32.1*cos(phi)*fold,-1+27.31*sin(phi)*fold,h+up+(4*cos(phi) if not girl else 0))
        thread([embroidery(a+k*.022,7.25+1.25*sin(k*.71)) for k in range(-7,8)],.19,pale,'hem',7,mat=0)
        for sign in (-1,1):
            curve,width=smooth_path([embroidery(a,7),embroidery(a+.057*sign,9),embroidery(a+.046*sign,11),embroidery(a,9)],[.19,.27,.21,.1])
            thread(curve,width,gold,'hem',7,mat=0)
    # A fitted jacket with a softened shoulder, chest and waist. Small diagonal
    # folds have their own geometry and follow the pull of the belt.
    rings([(0,0,71,21,17),(0,0,82,21.5,16.8),(0,0,94,20.3,16),
           (0,.2,104,23.7,17.7),(0,0,111,25,17),(0,0,116,19,14),
           (0,0,119,10,10)],coat,'spine',64,flute=.009,mat=0)
    rings([(0,0,73,22,19,gold),(0,0,73.7,22.2,19.2,cream),(0,0,74.3,22,19,shade),
           (0,0,82,22,19,shade),(0,0,82.6,22.2,19.2,cream),(0,0,83.3,22,19,gold)],shade,'pelvis',64,mat=0)
    for side in (-1,1):
        for fold in range(3):
            points,widths=smooth_path([(side*(12+fold*2.9),12.8,86),(side*(14.4+fold*2.4),14.1,90+fold*2),
                                      (side*(18+fold*1.7),11.3,98+fold*2)], [.08,.28,.035])
            thread(points,widths,coat,'spine',8,mat=0)
    # The front skirt opening has a second facing and a narrow stitched edge.
    for side in (-1,1):
        pts=[(side*5,27.8,h+4),(side*6.7,24,h+16),(side*5.8,21,61),(side*3.5,18.5,73)]
        if not girl:
            cloth_band(pts,[1.4,1.6,1.6,1.2],shade,'hem',.28)
    # Wrap the short inner facing under the long outer lapel. The endpoints
    # sink into the collar and belt instead of crossing as two loose straps.
    cloth_band([(-8.2,6.7,122.6),(-9.3,14.3,116),(-5.7,18.5,109),(.9,18.5,101)],
               [1.8,2.7,3.,2.8],pale,trim=gold)
    cloth_band([(8.1,6.7,122.6),(9,14.3,116),(5.6,19.1,109),(-1.7,19.4,100),
                (-11.5,15.8,90),(-15.2,12.7,82.4)],
               [1.8,2.7,3.15,3.25,3.,2.6],cream,trim=gold)
    cloth_band([(11.3,7.5,120),(12.4,14.5,114),(8.7,18.1,107),(1.1,19.4,98),
                (-9,17.2,88.3),(-12.7,14,82.3)],
               [1.,1.3,1.35,1.25,1.15,.9],shade,trim=pale)
    ball((0,20,78),(4,1.1,4.4),gold,'pelvis',32,18,mat=3)
    ball((0,21,78),(2.9,.7,3.3),pale,'pelvis',32,18,mat=3)
    # A standing collar, knot and pendant cords, with the two lapels tucked in.
    # Taper the neck into the jaw and give its upper edge a little head motion.
    # Dictionary weights deliberately retain the body's coordinate mapping.
    rings([(0,0,112,7.4,6.6),(0,0,116,6.8,6.1),
           (0,.3,120,6.1,5.8,skin,{'spine':.75,'neck':.25}),
           (0,1,127.8,5.8,5.7,skin,{'neck':1.})],skin,'spine',32)
    rings([(0,0,114,16,13),(0,0,118,13,11,shade),(0,0,121.7,10.5,9.2,shade),
           (0,0,122.1,10.3,9.2,gold),(0,0,122.5,10.2,9.1,cream),
           (0,0,123.3,9.8,8.8,cream)],pale,'spine',mat=0)
    for side in (-1,1):
        thread([(side*3,20,77),(side*7,19,74),(side*8,19,69),(side*6,20,66)],[.58,.54,.51,.38],red,'pelvis',6)
        ball((side*6,20,66),(1.29,1.44,1.72),pale,'pelvis',9)
        thread([(side*6,20,65),(side*7,21,61),(side*8,21.6,55)],[.43,1.12,1.72],red,'hem',7)
    for j in range(8):
        a=j*pi/4
        ball((3.1*cos(a),21.7,78+3.6*sin(a)),(.25,.3,.25),cream,'pelvis',12,8,mat=3)
    # Lantern border, shoulder embroidery and crossing silk cord.
    for j in (-1,1):
        curve,widths=smooth_path([(j*19,11,109),(j*18,12,106),(j*17,11,100),(j*15,12,96)],[.2,.28,.23,.08])
        thread(curve,widths,gold,'spine',8,mat=0)
        for k in range(5):
            a=1.257*k
            ball((j*16.8+1.78*cos(a),12.68,105+1.81*sin(a)),(.65,.2,1.22),pale,'spine',16,10,tilt=-a,mat=0)
        ball((j*16.8,13,105),(.4,.25,.48),gold,'spine',14,8,mat=0)
    if girl and style in (1,2):
        # A separate brocade front panel has its own cloth thickness, side
        # bindings and a vertically repeated cloud pattern.
        panel=[(0,20,73),(0,22,61),(0,25,h+20),(0,28,h+6)]
        cloth_band(panel,[3.5,4.4,5.5,6.3],shade,'hem',.22)
        for sign in (-1,1):
            points=[(sign*w,p[1]+.3,p[2]) for p,w in zip(panel,[3.3,4.2,5.3,6.1])]
            curve,widths=smooth_path(points,[.17]*4)
            thread(curve,widths,gold,'hem',8,mat=0)
        for index in range(4):
            z=h+13+index*9.8
            y=28-(z-h-6)*.15
            for sign in (-1,1):
                points=[(0,y,z-2),(sign*2.5,y+.15,z),(sign*1.3,y+.1,z+2.7),(0,y,z+1.2)]
                curve,widths=smooth_path(points,[.12,.23,.18,.08])
                thread(curve,widths,pale,'hem',8,mat=0)
    if style in (3,4):
        # Tied aprons, contrasting lining and a printed pocket.
        apron=0xa2522c if style==3 else 0x84a3af
        rows=[]
        for z,d,w in ((h+4,29,23),(h+7,29,23),(64,22,18),(79,20,16)):
            rows.append([v((w*sin(a/10),d*cos(a/10),z),cream if z==h+4 else apron,'hem') for a in range(-11,12)])
        for prev,cur in zip(rows,rows[1:]):
            for i in range(22):faces.append((prev[i],cur[i],cur[i+1],prev[i+1]))
        for j in range(5):
            thread([(-8,23+j*.36,69-j),(-4,24+j*.36,64-j),(2,24+j*.36,65-j)],.47,cream,'hem')
    if style==6:
        for j in (-1,1):
            for k in range(6):
                thread([(j*(11+k*2),-11,82),(j*(10+k*2),-9,112),(j*(12+k*2),1,117),
                        (j*(11+k*2),14-k,111),(j*(11+k*1.5),16-k,84)],1.65,0xba853e if k%2 else 0x966337,'spine')
    # Shorter lower face, a rounded chin and a readable jaw/neck transition.
    # The cheek, brow and forehead radii stay continuous in a three-quarter view.
    head_start=len(verts)
    rings([(0,12,123.2,3.5,4.3),(0,9,124.6,9,10),(0,5,128,16,18),
           (0,2.8,133,22,22),(0,1.7,139,26,24.9),(0,1.1,144,28.2,26.9),
           (0,.3,151,28.5,26.5),(0,-.7,159,26.5,23.7),(0,-2,166,21,20),
           (0,-3,172,11,11),(0,-3,174,2.5,2.5)],skin,'neck',80)
    # Blend a restrained warm cheek colour into the face, fading towards
    # the chin and temples. Tint the hairline so it meets the fringe softly.
    for i in range(head_start,len(verts)):
        x,y,z=verts[i]
        if y>=0:continue
        blush=exp(-((abs(x)-8.3)/3.2)**2-((z-149)/2.25)**2)
        edge=.09*max(0.,min(1.,(z-155)/6))
        for channel,tint in enumerate((0,.17,.145)):
            cols[i][channel]*=1-blush*tint-edge
    rings([(0,27.1,137.5,.65,.7),(0,28.0,138.6,2.25,1.3),
           (0,28.7,140.2,1.5,1.45),(0,27.6,143.5,.85,1),
           (0,26.4,147.5,.4,.5)],skin,'neck',32,mat=1)
    for side in (-1,1):
        thread([(side*.8,29.1,138.1),(side*1.4,29.0,138),(side*1.8,28.8,138.2)],
               [.035,.1,.035],0xac765b if not elder else 0x8d5c42,'neck',8,mat=1)
    # A continuous scalp replaces the overlapping spherical fringe. Its front
    # edge follows the temples, while the back continues below the ears.
    scalp=[]
    for level in range(25):
        row=[]
        for k in range(96):
            a=2*pi*k/96
            front=max(0.,sin(a))
            edge=137+20*front**1.35
            # A small centre part and asymmetry keep the hairline organic.
            edge+=1.1*cos(a*2)+(.8 if girl else .35)*cos(a*3)
            edge_angle=asin(max(-.95,min(.95,(edge-153)/29.2)))
            lat=edge_angle+(pi*.5-.001-edge_angle)*level/24
            ridge=1+.003*cos(a*34+lat*4.8)
            row.append(v((30.1*cos(a)*cos(lat)*ridge,-3.0+28.2*sin(a)*cos(lat)*ridge,
                          153+29.2*sin(lat)),hair,'neck',.965+.035*cos(a*22+lat*3.2)))
        scalp.append(row)
    surface(scalp,96)
    faces.append(tuple(reversed(scalp[-1])))
    for side,j in [('L',-1),('R',1)]:
        # Flattened almond-shaped eyes sit within the face instead of protruding
        # as spheres. Thin upper/lower lids leave room for a smaller iris.
        eye_z=143.8
        eye_y=26.5
        eye_h=1.95 if elder else 3.15 if girl else 2.95
        # The almond follows the curvature of the cheek. Both lids share its
        # profile, so the visible white does not extend beyond the outer lid.
        def eye_point(t,h):
            x=10.6+5.5*t
            return (j*x,1.1+26.9*max(0.,1-(x/28.2)**2)**.5+.43,
                    eye_z+.37*t+eye_h*h)
        eye_rows=[]
        for row in range(5):
            strip=[]
            for i in range(25):
                t=i/12-1
                arch=max(.015,1-t*t)
                strip.append(v(eye_point(t,arch*(1-.43*row)),0xfff3e3,'gaze',mat=5))
            eye_rows.append(strip)
        for a,b in zip(eye_rows,eye_rows[1:]):
            for i in range(24):faces.append((a[i],b[i],b[i+1],a[i+1]))
        start_eye=len(verts)
        ball((j*10.3,eye_y+.53,eye_z+.18),(2.48,.37,eye_h*.875),0x714329 if style!=2 else 0x66516d,'gaze',32,16,mat=5)
        ball((j*10.3,eye_y+.83,eye_z+.53),(1.71,.25,eye_h*.72),0x251a21,'gaze',24,14,mat=5)
        ball((j*10.3-.77,eye_y+1.1,eye_z+1.19),(.53,.14,.55),0xfff6e0,'gaze',12,8)
        for i in range(start_eye,len(verts)):
            x,y,z=verts[i]
            verts[i]=(x,y+.375*(j*x-10.3*.561),z)
        lid=[eye_point(t,1-t*t) for t in (-1,-.55,0,.55,.91)]+[(j*17.4,22.85,eye_z+1.19)]
        curve,widths=smooth_path(lid,[.08,.39,.51,.59,.42,.025])
        thread(curve,widths,ink,'gaze',10,mat=2)
        thread([eye_point(t,-.72*(1-t*t)) for t in (-1,-.55,0,.55,1)],
               [.04,.13,.18,.18,.06],0x9c725e if not elder else 0x82573f,'gaze',10,mat=1)
        eyebrow,widths=smooth_path([(j*5.6,26.9,150.25),(j*9.5,26.1,151.25),(j*13.3,24.7,151.95),(j*17.8,21.5,151.25)],
                                    [.15,.69,.65,.08])
        thread(eyebrow,widths,hair,'neck',10,mat=2)
        thread([(j*7.5,26.2,147.4),(j*10.2,25.8,148.1),(j*13.5,24.2,147.9)],
               [.06,.13,.06],0xc68c6d if not elder else 0x986545,'neck',6)
        ball((j*28,1,141),(3.5,4.1,5.5),skin,'neck',20,12)
        ball((j*29,3.8,141.2),(1.75,.55,3.4),0xc58c6b if not elder else 0xa16c4c,'neck',16,8)
        # Two curved locks describe a part and lead into tapered temple strands.
        for strand in range(4):
            q=strand*2.6
            lock([(j*(1.8+q*.5),7-q*.1,181-q*.17),(j*(6+q*.8),18.7,174-q*.25),
                  (j*(13.5+q*.85),24.3-q*.13,166-q*.2),(j*(22+q*.6),18.2-q*.3,156-q*.6),
                  (j*(25.5+q*.3),8.4-q*.5,143-q*.8)],
                 [.13,1.65,2.12,1.48,.035],hair,16,depth=.48)
        for strand in range(4):
            q=2.1*strand
            lock([(j*(6.5+q),16.4,177-strand*.45),(j*(12+q),23.8,167),
                  (j*(20.2+q*.61),15.3-q*.44,157),(j*(26.2+q*.57),8.54-q*.51,146-strand*1.1),
                  (j*(28.8+q*.2),1.4-q*.4,140-strand*.45)],
                 [.025,.08,.11,.075,.012],0xaaa08d if style==5 else 0x4b3b2f if elder else 0x3b2a29,8,depth=.42)
        # Layered, tapered side locks frame the cheek and continue below the
        # ear. The two sides deliberately have different lengths and widths.
        if not elder:
            sweep=1.8 if j==1 else -2.9
            lock([(j*2.4,19,175),(j*8.4,25.7,166),(j*(16+sweep),24.8,159),
                  (j*(18.9+sweep),22.9,153),(j*(18+sweep),22.4,149.5+j*2)],
                 [.3,3.1,3.85,1.84,.04],hair,16,depth=.45)
            for index in range(3):
                w=2.8*index
                length=(114 if girl else 126)+2.4*index+2*j
                lock([(j*16,15.5,171),(j*(21+w*.54),19-w*.42,159),
                      (j*(23+w*.7),17-w*.77,148),(j*(22.5+w*.73),14-w*.77,137),
                      (j*(22.8+w),11-w*.84,length+3),(j*(21.6+w),12-w,length)],
                     [.1,2.9,2.48,1.8,.64,.035],hair,14,depth=.57)
        if girl:
            if style in (1,2):
                for ribbon in range(4):
                    k=ribbon*3.9
                    lock([(j*(11+k),-19,168),(j*(16+k),-20,146),
                          (j*(19+k*.85),-19,123),(j*(23+k*.92),-18,100),
                          (j*(27+k*.85),-15,83+k*.72),(j*(24+k*.86),-12,75+k*.95)],
                         [.22,5.6,4.95,3.9,2.4,.05],hair,14,depth=.72)
            if style==1:
                ball((j*24,-13,173),(9,10,10),hair,'neck',32,20,mat=2)
                for wrap in range(5):
                    lock([(j*(23+8*cos(a)), -13+10*sin(a),173+(-2+wrap)*1.7) for a in [k*pi/12 for k in range(25)]],
                         [.22]*25,hair,10,depth=.7)
            for k in range(5):
                a=k*1.257
                if j>0 or style==1:ball((j*29+4*cos(a),4,164+4*sin(a)),(3.1,2.1,3.1),cream if style==1 else pale,'neck',10,7)
            ball((j*29,7,164),(2,2,2),gold,'neck')
            thread([(j*31,4,161),(j*34,4,149),(j*33,3,133)],.6,gold,'neck')
            ball((j*33,3,132),(1.5,1.5,3),red,'neck',10)
        if style==0 and outfit==0:
            cord,width=smooth_path([(j*55,3,171),(j*38,5,147),(j*28,8,128),(j*21,14,114)], [.8,.82,.79,.65])
            thread(cord,width,red,'neck',mat=0)
        if style==0 and outfit!=1:
            curve,widths=smooth_path([(j*17,-24,93),(j*19,-11,114),(j*18,1,116),(j*18,13,110),(j*20,13,95),(j*17,12,84)], [1.4]*6)
            thread(curve,widths,0x855632,'spine',12,mat=4)
            ball((j*19.2,13.2,96),(2,.55,2.9),gold,'spine',20,12,mat=3)
        if elder:
            thread([(j,28,135),(j*8,26.5,133),(j*14,23,129)],[1.3,2.6,.6],hair,'neck')
            thread([(j*14,23.8,141),(j*17,22.5,140.4),(j*19,20.8,140)],
                   [.045,.13,.035],0xb0805e if style==5 else 0x925f43,'neck',7)
        # Sleeves blend over the elbow.
        arm='arm'+side;fore='elbow'+side;hand='hand'+side;hip='hip'+side;knee='knee'+side;foot='ankle'+side
        rings([(j*36,4,67,11.8,12.8,shade),(j*36,4,67.5,12.1,13.1,cream),
            (j*36,4,68.2,12.2,13.2,gold),(j*36,4,69,12.4,13.4,shade),
            (j*36,4,72.3,13.4,14.4,shade),(j*36,4,73,13.5,14.5,pale),
            (j*36,4,73.7,13.5,14.5,gold),(j*35.8,3.6,74.5,13.3,14.3,coat),
            (j*35,2,79,12.5,13.5,coat),(j*32,0,89,10.5,11.5,coat,{arm:.5,fore:.5}),
            (j*29,0,99,10.6,11.3,coat,arm),(j*24,0,110,10.4,11.3,coat,arm),
            (j*20,0,115,7,8,coat,arm)],coat,fore,48,.013,mat=0)
        rings([(j*36,4,66.8,8.5,9.5,shade),(j*36,4,67.8,10.8,11.8,shade),
               (j*36,4,69,11.2,12.2,shade)],shade,fore,48,mat=0)
        for k in range(12):
            a=pi*k/6
            # Alternating, raised chevrons read as embroidery at game distance.
            pts=[(j*36+13.8*cos(a+q),4+14.7*sin(a+q),71.2+1.0*cos(q*11)) for q in [-.12,0,.12]]
            curve,widths=smooth_path(pts,[.16,.22,.16])
            thread(curve,widths,gold,fore,8,mat=0)
        for k in range(4):
            ball((j*(34+k*1.56),10,61.5+.6*abs(k-1)),(1.67,2.42,3.23),skin,hand,9,5)
        ball((j*36,6,64),(5.64,6.21,6.4),skin,hand)
        ball((j*32,10,65),(2.7,3.5,4),skin,hand,10)
        rings([(j*11,0,12,7,8),(j*11,0,25,10,11),(j*11,0,39,10.5,11,shade,{hip:.5,knee:.5}),(j*11,0,72,11,10,shade,hip)],shade,knee,20)
        ball((j*11,4,7),(8.7,14,7),ink,foot,32,18,mat=4)
        ball((j*11,4,2.6),(8.9,14.5,2.1),cream,foot,32,16,mat=4)
        thread([(j*11-5,6.5,11),(j*11,12.6,12.1),(j*11+5,6.5,11)],.67,gold,foot,6)
        thread([(j*11-7,7,8.2),(j*11,17.4,8.84),(j*11+7,7,8.2)],.55,pale,foot,6)
        ball((j*11,17.12,8.1),(1.4,1.42,1.58),gold,foot,8)
        rings([(j*11,0,10,8.1,8.8),(j*11,0,19,8.6,8.9),(j*11,0,20.2,8.9,9,shade),
               (j*11,0,21,8.9,9,gold)],ink,knee,32,mat=4)
        silk='silk'+side;tip='tail'+side
        end=37+5*j if style<3 else 51
        ribbon=red if style in (0,1) else pale
        rings([(j*21,-37,end,3,1.2,gold,tip),(j*21,-37,end+2,3,1.2,ribbon,tip),
               (j*18,-29,56,3,1.4,ribbon,{tip:.5,silk:.5}),(j*14,-25,72,3,1.5),(j*12,-21,88,3,1.4)],ribbon,silk,12)
    thread([(-3.5,25.05,133.4),(-1.1,25.7,133.6),(0,25.8,133.35),(1.1,25.7,133.6),(3.5,25.05,133.4)],
           [.05,.28,.24,.28,.05],0xaa6c60 if not elder else 0x8e6250,'neck',8)
    thread([(-2.7,25.15,132.9),(0,25.65,132.6),(2.7,25.15,132.9)],[.06,.34,.06],0xd89d86 if not elder else 0xbd8869,'neck',8)
    if elder:
        rings([(0,18,105 if style==5 else 115,2,2),(0,20,120,11,6),(0,20,126,13,5)],hair,'neck')
    if style in (0,2,4):
        for tress in range(7):
            offset=(tress-3)*2.65
            lock([(offset,-24,152),(offset,-30.8,135),(3+offset*.92,-35,119),
                  (10+offset*.84,-36,104),(13+offset*.71,-34,91+abs(offset)*.82)],
                 [3.2,3.3,3.15,2.2,.07],hair,16,depth=.85)
        ball((0,-32,138),(9,5.3,1.8),red if not style else pale,'neck',32,12,mat=0)
    if not style and not outfit:
        brim=len(verts)
        rings([(0,-1,169.5,51.8,48.8,0x6e492b),(0,-1,170.1,53,50,0xb98a4a),
          (0,-1,170.8,52.7,49.7,0xd8ad68),(0,-1,175,44,42,0xcfa15b),
          (0,-1,184,29,28,0xb88642),(0,-1,192,11,10.7,0xc99c56),
          (0,-1,193,4,4,0x9f713a)],0xb98a4a,'neck',96,mat=0)
        for i in range(64):
            a=2*pi*i/64
            thread([(52.5*cos(a),49.5*sin(a)-1,171.2),(43.8*cos(a),41.8*sin(a)-1,175.4),
                    (28.8*cos(a),27.8*sin(a)-1,184.3),(10.8*cos(a),10.5*sin(a)-1,192.3)],.18,0xe6c488,'neck',7,mat=0)
        for t,r in [(172,50),(174,46),(177,41),(180,36),(183,31),(186,25),(189,18),(191,13)]:
            thread([(r*cos(i*pi/48),r*.957*sin(i*pi/48)-1,t) for i in range(97)],.2,0x8c6031,'neck',7,mat=0)
        ball((0,0,193.5),(3.5,3.5,1.5),red,'neck',28,14,mat=0)
        for i in range(brim,len(verts)):
            x,y,z=verts[i];verts[i]=(x*1.16,y*1.16,z+1.8-y*.14)
    if not style and outfit!=1:
        rings([(0,-25,67,14,10),(0,-27,96,18,12),(0,-27,99,19,12,cream)],0xa4642b,'spine')
        for i in range(24):
            a=i*pi/12
            thread([(15*cos(a),-25+10*sin(a),67),(19*cos(a),-27+12*sin(a),98)],.7,0x754321,'spine',5)
        for h in range(70,98,5):
            k=(h-67)/29
            thread([((15+4*k)*cos(i*pi/20),-25-2*k+(10+3*k)*sin(i*pi/20),h) for i in range(41)],.85,gold,'spine',5)
        thread([(-24,-28,101),(24,-28,101)],5,cream,'spine',16)
        for s in [-1,1]: thread([(s*11,-28,101),(s*14,-28,101)],5.4,red,'spine',12)
    if style or outfit:
        bun_z=178 if style==3 else 183
        ball((0,-13,bun_z),(15,14,12),hair,'neck',40,24,mat=2)
        for coil in range(7):
            height=(coil-3)*2.4
            radius=(1-(height/14)**2)**.5
            lock([(14.8*radius*cos(a),-13+14*radius*sin(a),bun_z+height+.6*sin(2*a)) for a in [k*pi/20 for k in range(41)]],
                 [.2]*41,0xaaa08d if style==5 else hair,10,depth=.65)
        thread([(-28,-10,178),(26,-10,190)],1,gold if girl else shade,'neck')
        ball((26,-10,190),(3,3,3),pale,'neck')
        if style in (4,6):
            thread([(30*cos(i*pi/16),-5+27*sin(i*pi/16),166+2*sin(i*pi/16)) for i in range(33)],3.7,pale,'neck')
        for i in range(4):
            thread([(19*cos(k*pi/16),-13+16*sin(k*pi/16),178+i) for k in range(33)],.61,gold if i in (0,3) else pale,'neck',6)
        for k in range(3):
            ball((25.4+k,1.5,187.9-4.3*k),(1.97,2.31,1.95),gold if k==0 else pale,'neck',9,6)
        if outfit:
            for k in (-1,1):
                thread([(k*15,-15,180),(k*19,-24,169),(k*17,-29,147),(k*14,-28,124)],[1.8,1.92,1.6,.27],red if outfit==1 else pale,'neck',7)
    me=bpy.data.meshes.new(name)
    me.from_pydata(verts,[],faces)
    me.update()
    for p in me.polygons:p.use_smooth=True
    attr=me.color_attributes.new(name="Color",type='BYTE_COLOR',domain='CORNER')
    for l in me.loops:attr.data[l.index].color_srgb=cols[l.vertex_index]
    uv=me.uv_layers.new(name='UVMap')
    for mat in MATERIALS:me.materials.append(mat)
    for polygon in me.polygons:
        polygon.material_index=Counter(vertex_materials[index] for index in polygon.vertices).most_common(1)[0][0]
    # A centimetre-based projection gives the imported mesh useful texture
    # coordinates and tangents for the shared 30 cm fabric weave.
    for polygon in me.polygons:
        axis=max(range(3),key=lambda item:abs(polygon.normal[item]))
        for index in polygon.loop_indices:
            point=me.vertices[me.loops[index].vertex_index].co
            a,c=((point.y,point.z) if axis==0 else (point.x,point.z) if axis==1 else (point.x,point.y))
            uv.data[index].uv=(a/30,c/30)
    ob=bpy.data.objects.new(name,me)
    bpy.context.collection.objects.link(ob)
    armature=bpy.data.armatures.new('SilkRig')
    rig=bpy.data.objects.new('Armature',armature)
    bpy.context.collection.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    bpy.ops.object.mode_set(mode='EDIT')
    for b,(p,parent) in bones.items():
        e=armature.edit_bones.new(b)
        pivot=xyz(fit(p,b))
        e.head=pivot;e.tail=Vector(pivot)+Vector((0,0,8))
        if parent:e.parent=armature.edit_bones[parent]
    bpy.ops.object.mode_set(mode='OBJECT')
    groups={b:ob.vertex_groups.new(name=b) for b in bones}
    for i,ws in enumerate(weights):
        for b,w in ws.items():groups[b].add([i],w,'REPLACE')
    ob.parent=rig;ob.modifiers.new('Skin','ARMATURE').object=rig
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True);rig.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(base,name+'.fbx'),use_selection=True,
        add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',colors_type='SRGB')
    print(name,len(verts),len(bones))
    rig.location.x=(style if not outfit else 6+outfit)*165
    rig.name=name+'_Rig'
for i,n in enumerate(['Traveler34','Tang34','Zisu34','Xia34','Yan34','Lu34','Zhou34']):character(i,n)
character(0,'Maple34',1)
character(0,'Moon34',2)
bpy.ops.wm.save_as_mainfile(filepath=os.path.join(base,'Hanfu.blend'))

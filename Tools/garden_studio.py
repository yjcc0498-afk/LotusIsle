"""Studio source: prepare CC0 scans, grow a windswept pine and a flowering plum.
Run in Blender 5.2. The scene and every export use centimetres at the UE boundary.
"""
import bpy, math, random, os, json
from pathlib import Path
from math import sin,cos,pi
from mathutils import Vector as V,Matrix
root=Path(__file__).resolve().parents[1]/'Art'
lib=root/'Library'
bpy.ops.wm.read_factory_settings(use_empty=True)
catalog={}
def export(ob,name,group,loc=(0,0,0)):
    ob.name=name
    bpy.ops.object.select_all(action='DESELECT')
    ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    ob.data.materials.clear()
    mat=bpy.data.materials.get(group) or bpy.data.materials.new(group)
    ob.data.materials.append(mat)
    if not mat.use_nodes:
        mat.use_nodes=True
        tree=mat.node_tree
        bs=tree.nodes.get("Principled BSDF")
        for suffix,socket in [('Diffuse','Base Color'),('Alpha','Alpha')]:
            file=root/'Sources'/f"{group}_{suffix}.{'jpg' if suffix=='Diffuse' else 'png'}"
            if file.exists():
                node=tree.nodes.new('ShaderNodeTexImage')
                node.image=bpy.data.images.load(str(file))
                node.location=(-430,260 if suffix=='Diffuse' else -40)
                tree.links.new(node.outputs[0],bs.inputs[socket])
            elif suffix=='Diffuse':
                bs.inputs['Base Color'].default_value=(.14,.32,.07,1) if group=='Needle' else (.93,.43,.49,1)
    for poly in ob.data.polygons:poly.material_index=0
    bpy.ops.export_scene.fbx(filepath=str(lib/(name+'.fbx')),use_selection=True,
        object_types={'MESH'},add_leaf_bones=False,bake_anim=False,mesh_smooth_type='FACE',path_mode='STRIP')
    catalog[name]=dict(surface=group,faces=len(ob.data.polygons),dimensions=list(ob.dimensions))
    ob.location=loc
    print('LIB',name,len(ob.data.polygons),flush=True)
for row,(key,indices) in enumerate([('Crag',[0,1,3,4]),('Schist',[0,1,3,4]),('Fern',[0,1,2]),('Bush',[0,1,2]),('Grass',[4,5,8]),('Floret',[11])]):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.fbx(filepath=str(root/'Sources'/(key+'.fbx')),use_image_search=False)
    batch=sorted([o for o in bpy.context.selected_objects if o.type=='MESH'],key=lambda o:o.name)
    for o in batch:
        if batch.index(o) not in indices:
            bpy.data.objects.remove(o,do_unlink=True)
    for j,idx in enumerate(indices):
        ob=batch[idx]
        world=ob.matrix_world.copy()
        pts=[world@V(x) for x in ob.bound_box]
        center=sum(pts,V())/8
        if key not in ('Crag','Schist'):center.z=min(x.z for x in pts)
        ob.parent=None;ob.matrix_world=Matrix.Identity(4)
        ob.data.transform(Matrix.Translation(-center)@world)
        bpy.context.view_layer.update()
        if key in ('Crag','Schist','Floret'):
            bpy.context.view_layer.objects.active=ob
            mod=ob.modifiers.new('Retain silhouette','DECIMATE')
            mod.ratio=min(1.,(3200 if key!='Floret' else 2700)/len(ob.data.polygons))
            bpy.ops.object.modifier_apply(modifier=mod.name)
        export(ob,'SM_'+key+str(j),key,(j*4,row*3,0))

class Mesh:
    def __init__(self):self.p=[];self.f=[];self.uv=[]
    def save(self,name,mat,x):
        m=bpy.data.meshes.new(name)
        m.from_pydata(self.p,[],self.f);m.update()
        uv=m.uv_layers.new(name='UVMap')
        for l in m.loops:uv.data[l.index].uv=self.uv[l.vertex_index]
        for p in m.polygons:p.use_smooth=True
        ob=bpy.data.objects.new(name,m);bpy.context.collection.objects.link(ob)
        export(ob,name,mat,(x,21,0))
def xy(a,r=1):return V((r*cos(a),r*sin(a),0))
def z(h):return V((0,0,h))
def tree(plum):
    rng=random.Random(78+plum)
    r=rng.uniform;wood=Mesh();leaves=Mesh()
    def stem(pts,radii,k=9,sub=3):
        pts=list(map(V,pts))
        line=[];rads=[]
        for i in range(len(pts)-1):
            a,b,c,d=pts[max(0,i-1)],pts[i],pts[i+1],pts[min(i+2,len(pts)-1)]
            for m in range(sub):
                t=m/sub
                line.append(.5*(2*b+(c-a)*t+(a*2-b*5+c*4-d)*t*t+(b*3-a-c*3+d)*t*t*t))
                rads.append((1-t)*radii[i]+t*radii[i+1])
        line.append(pts[-1]);rads.append(radii[-1])
        u=V((.52,-.83,.21));l=0
        for i,p in enumerate(line):
            tangent=(line[min(i+1,len(line)-1)]-line[max(0,i-1)]).normalized()
            u=(u-tangent*tangent.dot(u)).normalized()
            v=tangent.cross(u)
            if i:l+=(p-line[i-1]).length
            for j in range(k+1):
                a=2*pi*j/k
                f=a+.095*l
                rad=rads[i]*(1+.105*sin(5*f-.5)+.055*sin(8*f)+.039*cos(f*17+l))
                q=p+(u*cos(a)+v*sin(a))*rad
                n=len(wood.p)
                wood.p.append(q);wood.uv.append((j/k*max(.14,radii[0]*4.6),l*.61))
                if i and j:wood.f.append((n-k-2,n-k-1,n,n-1))
    def fan(center,rad):
        for i in range(32 if plum else 39):
            a=i*2.4+r(-.26,.26);d=r(.12,1.14)
            stalk=center+xy(a,d*rad)+z(rad*(.36-.36*d*d+r(-.27,.29)))
            s=r(.15,.285)
            # Thin, overlapping sprays with different inclinations instead of solid crown masses.
            for h in range(8):
                t=a+2.4*h
                base=stalk+xy(t,.04)
                slope=r(-.45,.8);axis=(xy(t)+z(slope)).normalized()*s*r(.68,1.22)
                side=xy(t+pi/2,s*(.39 if plum else .315))
                mid=base+axis*.46
                n=len(leaves.p)
                leaves.p.extend([base,mid-side,base+axis,mid+side,mid+z(.033)])
                value=r(.07,.98)
                leaves.uv.extend([(value,.1),(value,.42),(value,1.),(value,.42),(value,.67)])
                leaves.f.extend([(n,n+1,n+4),(n+1,n+2,n+4),(n+2,n+3,n+4),(n+3,n,n+4)])
    if not plum:
        path=[(0,0,-.58),(.06,.02,.22),(.51,.07,1.24),(.45,.24,1.93),(-.51,.34,3.08),(-.81,.11,3.86),(-.53,.05,4.67),(.32,.21,5.48),(.39,.34,6.01),(1.15,.55,6.34)]
        branches=[(3,(-3.7,-.7,2.86)),(4,(-4.56,.09,4.03)),(4,(-1.51,2.71,4.16)),(5,(-2.74,-1.41,4.81)),(5,(1.85,-.31,4.58)),(6,(-3.57,1.3,5.38)),(6,(-1.8,.12,5.94)),(7,(.31,-1.62,6.31)),(7,(2.48,.21,6.03)),(8,(-.51,1.27,6.56)),(8,(.63,.2,6.97))]
    else:
        path=[(0,0,-.3),(.03,0,.19),(-.43,.05,1.12),(-.3,-.08,1.78),(-.73,-.2,2.57),(-1.27,-.2,3.03),(-1.11,-.24,3.66),(-1.3,-.32,4.2),(-1.14,.23,4.6),(-1.91,.31,5.3)]
        branches=[(2,(2.94,.3,3.47)),(3,(2.16,-1.36,2.98)),(3,(.45,1.64,3.95)),(4,(-2.64,-1.3,2.37)),(4,(.11,-1.86,3.92)),(5,(-3.39,1.12,3.78)),(5,(-2.67,-.17,4.48)),(6,(1.51,.21,5.02)),(7,(-1.53,1.63,4.84)),(8,(-1.67,-.72,5.57))]
    stem(path,[q*(.71 if plum else 1) for q in [.75,.54,.41,.387,.34,.29,.226,.16,.081,.011]],32,7)
    for i in range(11):
        a=i*2.4;d=r(.9,1.72)
        stem([z(.64),xy(a,.52)+z(.2),xy(a+.27,d*.71)+z(.017),xy(a-.1,d)-z(.37)],[.246,.192,.119,.015],12)
    for j,(ix,end) in enumerate(branches):
        p=V(path[ix]);q=V(end);d=q-p;side=xy(j*3.7,.44)
        knee=p+d*.38+side-z(.31);w=p+d*.73-side*.32+z(.18)
        size=.219-.011*j
        stem([p,knee,w,q],[size,size*.81,size*.45,.022],13)
        for l in range(5):
            b=w.lerp(q,.15*l)
            e=q+xy(l*2.4+j,r(.39,1.15))+z(r(-.2,.52))
            m=b.lerp(e,.67)-z(.19)
            stem([b,m,e],[.062,.038,.011],7,2)
            for k in range(2):
                t=e+xy(l*2.42+k*2.7,r(.21,.66))+z(r(.01,.42))
                stem([m,e,t],[.032,.023,.006],5,2)
                fan(t,r(.42,.84))
    label='Plum' if plum else 'Song'
    wood.save('SM_'+label+'Bole','Pine',plum*10)
    leaves.save('SM_'+label+'Crown','Blossom' if plum else 'Needle',plum*10)
tree(0);tree(1)
(lib/'library.json').write_text(json.dumps(catalog,indent=2))
bpy.ops.wm.save_as_mainfile(filepath=str(root/'GardenStudio.blend'))
exec((root.parent/'Tools'/'link_maps.py').read_text())

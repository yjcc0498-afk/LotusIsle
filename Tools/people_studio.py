"""Render reproducible portraits and validate the generated character source.

Run with Blender in background mode after hanfu.py. The stage is kept outside
the FBX files and the saved character source.
"""
import argparse
import hashlib
import json
import math
import sys
from collections import Counter
from pathlib import Path

import bpy
import numpy as np
from mathutils import Vector


def options():
    parser = argparse.ArgumentParser()
    parser.add_argument('--source', type=Path, default=Path(__file__).parent / 'People34' / 'Hanfu.blend')
    parser.add_argument('--output', type=Path, default=Path(__file__).parent / 'People34' / 'Review')
    parser.add_argument('--tag', default='refined')
    parser.add_argument('--characters', nargs='+')
    parser.add_argument('--views', nargs='+', choices=['front', 'quarter', 'side', 'full', 'full-quarter'], default=['front', 'quarter'])
    parser.add_argument('--reference', type=Path, default=Path(__file__).parent / 'People34' / 'rig_reference.json')
    parser.add_argument('--verify-fbx', action='store_true')
    parser.add_argument('--validate-only', action='store_true')
    parser.add_argument('--resolution-percentage', type=int, default=100)
    parser.add_argument('--samples', type=int, default=32)
    return parser.parse_args(sys.argv[sys.argv.index('--') + 1:] if '--' in sys.argv else [])


def look_at(ob, target):
    ob.rotation_euler = (Vector(target) - ob.location).to_track_quat('-Z', 'Y').to_euler()


def sha256(path):
    with path.open('rb') as handle:
        return hashlib.file_digest(handle, 'sha256').hexdigest()


def surface_signature(mesh):
    """Compare the exported corner order, per-face slots and 8-bit sRGB colors."""
    attr = mesh.color_attributes['Color']
    assert attr.domain == 'CORNER' and len(attr.data) == len(mesh.loops), mesh.name
    rgba = np.empty((len(mesh.loops), 4), dtype=np.float32)
    attr.data.foreach_get('color_srgb', rgba.ravel())
    assert np.isfinite(rgba).all() and rgba.min() >= 0 and rgba.max() <= 1.00001, mesh.name
    colors = np.rint(rgba * 255).astype(np.uint8)
    assert np.any(colors[:, :3] != colors[0, :3]), mesh.name + ' solid vertex color'
    indices = np.empty(len(mesh.loops), dtype='<i4')
    mesh.loops.foreach_get('vertex_index', indices)
    faces = np.empty((2, len(mesh.polygons)), dtype='<i4')
    mesh.polygons.foreach_get('loop_start', faces[0])
    mesh.polygons.foreach_get('material_index', faces[1])
    return {
        'corners': len(indices),
        'corner_vertices_sha256': hashlib.sha256(indices).hexdigest(),
        'polygon_starts_and_materials_sha256': hashlib.sha256(faces).hexdigest(),
        'color_srgb8_rgba_sha256': hashlib.sha256(colors).hexdigest(),
    }


def main():
    args = options()
    if args.verify_fbx and not args.reference.is_file():
        raise FileNotFoundError(f'FBX verification needs a rig reference: {args.reference}')
    bpy.ops.wm.open_mainfile(filepath=str(args.source.resolve()))
    args.output.mkdir(parents=True, exist_ok=True)
    roster = ['Traveler34', 'Tang34', 'Zisu34', 'Xia34', 'Yan34', 'Lu34', 'Zhou34', 'Maple34', 'Moon34']
    material_names = ['Cloth35', 'Skin35', 'Hair35', 'Metal35', 'Leather35', 'Eyes35']
    expected = {'root', 'pelvis', 'spine', 'neck', 'gaze', 'hem'}
    expected.update(part + side for side in ['L', 'R'] for part in ['hip', 'knee', 'ankle', 'arm', 'elbow', 'hand', 'silk', 'tail'])
    report = {}
    reference = json.loads(args.reference.read_text(encoding='utf-8')) if args.reference.exists() else None
    source_hash = sha256(args.source)
    rig_hash = sha256(args.reference) if reference is not None else None
    for name in roster:
        ob = bpy.data.objects[name]
        rig = ob.parent
        assert rig.type == 'ARMATURE', name
        assert {bone.name for bone in rig.data.bones} == expected, name
        assert len(ob.data.polygons) > 1000, name
        assert all(math.isfinite(c) for v in ob.data.vertices for c in v.co), name
        assert all(abs(sum(g.weight for g in v.groups) - 1.) < 1e-5 for v in ob.data.vertices), name
        slots = [slot.name for slot in ob.data.materials]
        assert slots == material_names, (name, 'source material slots', slots)
        material_faces = Counter(poly.material_index for poly in ob.data.polygons)
        assert all(material_faces[index] > 0 for index in range(len(material_names))), name + ' unused material slot'
        assert all(math.isfinite(axis) for loop in ob.data.uv_layers['UVMap'].data for axis in loop.uv), name + ' UV coordinates'
        report[name] = {
            'blender': bpy.app.version_string,
            'source_sha256': source_hash,
            'reference_sha256': rig_hash,
            'vertices': len(ob.data.vertices),
            'polygons': len(ob.data.polygons),
            'surface': surface_signature(ob.data),
            'source_validated': True,
            'reference_matches': reference is not None,
            'fbx_roundtrip_validated': False,
            'material_slots': slots,
            'material_faces': {material_names[index]:material_faces[index] for index in range(len(material_names))},
            'bones': {bone.name: {
                'parent': bone.parent.name if bone.parent else None,
                'head': [round(c, 6) for c in bone.head_local],
                'tail': [round(c, 6) for c in bone.tail_local],
            } for bone in rig.data.bones},
        }
        if reference is not None:
            assert report[name]['bones'] == reference[name]['bones'], 'Reference rig changed: ' + name
        ob.hide_render = True
        rig.location.x = 0
    print('PEOPLE SOURCE PASS', len(roster), 'characters,', len(expected), 'bones each', flush=True)
    if args.verify_fbx:
        for name in roster:
            bpy.ops.object.select_all(action='DESELECT')
            fbx = args.source.parent / (name + '.fbx')
            bpy.ops.import_scene.fbx(filepath=str(fbx.resolve()), use_image_search=False, colors_type='SRGB')
            imported = list(bpy.context.selected_objects)
            mesh = next(ob for ob in imported if ob.type == 'MESH')
            rig = next(ob for ob in imported if ob.type == 'ARMATURE')
            assert len(mesh.data.vertices) == report[name]['vertices'], name + ' export vertices'
            assert {bone.name for bone in rig.data.bones} == expected, name + ' export bones'
            assert all(abs(sum(g.weight for g in v.groups) - 1.) < 1e-5 for v in mesh.data.vertices), name + ' export weights'
            assert all(math.isfinite(c) for vertex in mesh.data.vertices for c in vertex.co), name + ' export finite coordinates'
            imported_slots = [slot.name.split('.')[0] for slot in mesh.data.materials]
            assert imported_slots == material_names, (name, 'FBX material slots', imported_slots)
            imported_surface = surface_signature(mesh.data)
            for key, value in imported_surface.items():
                assert value == report[name]['surface'][key], (name, 'FBX mismatch', key)
            assert all(math.isfinite(axis) for loop in mesh.data.uv_layers['UVMap'].data for axis in loop.uv), name + ' export UV coordinates'
            max_error = 0.
            for bone in rig.data.bones:
                assert (bone.parent.name if bone.parent else None) == report[name]['bones'][bone.name]['parent'], name + ' export hierarchy'
                actual = rig.matrix_world @ bone.head_local
                target = Vector(report[name]['bones'][bone.name]['head'])
                error = (actual - target).length
                assert error < .003, (name, bone.name, list(actual), list(target))
                max_error = max(max_error, error)
            print('PEOPLE FBX PASS', name, flush=True)
            report[name]['fbx_sha256'] = sha256(fbx)
            report[name]['fbx_surface_matches'] = True
            report[name]['fbx_max_bone_head_error_cm'] = max_error
            report[name]['fbx_roundtrip_validated'] = True
            imported_mesh, imported_rig = mesh.data, rig.data
            for ob in imported:
                bpy.data.objects.remove(ob, do_unlink=True)
            bpy.data.meshes.remove(imported_mesh)
            bpy.data.armatures.remove(imported_rig)
    (args.output / (args.tag + '-source.json')).write_text(json.dumps(report, ensure_ascii=False, indent=2), encoding='utf-8')
    if args.validate_only:
        return

    # Keep the six source materials so fabric, skin, hair and metal can be
    # reviewed independently while every surface still uses the vertex colors.
    scene = bpy.context.scene
    scene.render.engine = 'CYCLES'
    scene.cycles.samples = args.samples
    scene.cycles.use_denoising = True
    scene.render.resolution_x = 700
    scene.render.resolution_y = 820
    scene.render.resolution_percentage = args.resolution_percentage
    scene.render.image_settings.file_format = 'PNG'
    scene.view_settings.view_transform = 'AgX'
    world = bpy.data.worlds.new('Portrait environment')
    if bpy.app.version < (5, 0, 0):
        world.use_nodes = True
    world.node_tree.nodes['Background'].inputs[0].default_value = (.23, .29, .28, 1)
    world.node_tree.nodes['Background'].inputs[1].default_value = .42
    scene.world = world
    for label, pos, energy, size in [
        ('Key', (-170, -240, 290), 250000, 200),
        ('Fill', (170, -110, 180), 110000, 170),
        ('Edge', (50, 150, 250), 180000, 130),
    ]:
        data = bpy.data.lights.new(label, 'AREA')
        data.energy = energy
        data.shape = 'DISK'
        data.size = size
        light = bpy.data.objects.new(label, data)
        scene.collection.objects.link(light)
        light.location = pos
        look_at(light, (0, 0, 145))
    cam_data = bpy.data.cameras.new('Portrait camera')
    camera = bpy.data.objects.new('Portrait camera', cam_data)
    scene.collection.objects.link(camera)
    scene.camera = camera
    cam_data.type = 'ORTHO'
    cam_data.clip_end = 10000
    for name in args.characters or roster:
        ob = bpy.data.objects[name]
        ob.hide_render = False
        views = {
            'front': ((0, -360, 160), (0, 0, 145), 87),
            'quarter': ((230, -350, 163), (0, 0, 145), 87),
            'side': ((360, 0, 154), (0, 0, 145), 87),
            'full': ((0, -420, 115), (0, 0, 89), 209),
            'full-quarter': ((280, -430, 140), (0, 0, 89), 209),
        }
        for view in args.views:
            location, target, scale = views[view]
            camera.location = location
            look_at(camera, target)
            cam_data.ortho_scale = scale
            scene.render.filepath = str((args.output / (args.tag + '-' + name + '-' + view + '.png')).resolve())
            bpy.ops.render.render(write_still=True)
        ob.hide_render = True


if __name__ == '__main__':
    main()

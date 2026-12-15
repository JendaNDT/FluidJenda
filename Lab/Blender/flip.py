"""Portable display of triangulated Mantaflow snapshots, one per animation frame."""
import bpy
import numpy as np
from reach import root,frames

def frame_mesh(frame):
    name = f'FLIP • {frame:02}'
    with np.load(root/f'flip-{frame:02}.npz',allow_pickle=False) as data:
        points = data['xyz']
        tri = data['tri']
    if (points.shape[1]!=3 or tri.shape[1]!=3 or not np.isfinite(points).all()
        or tri.min()<0 or tri.max()>=len(points)):
        raise ValueError(name)
    mesh = bpy.data.meshes.new(name)
    mesh.vertices.add(len(points))
    mesh.vertices.foreach_set('co',points.ravel())
    mesh.loops.add(tri.size)
    mesh.loops.foreach_set('vertex_index',tri.ravel())
    mesh.polygons.add(len(tri))
    mesh.polygons.foreach_set('loop_start',np.arange(0,tri.size,3,dtype=np.int32))
    mesh.polygons.foreach_set('use_smooth',np.ones(len(tri),bool))
    mesh.update(calc_edges=True)
    return bpy.data.objects.new(name,mesh)

def add_comparison(reference, material):
    other = reference.copy()
    other.use_fake_user = True
    other.name = '02 • Blender FLIP'
    other.render.filepath = '//Render/FLIP-'
    other.timeline_markers.clear()
    other.collection.children.unlink(bpy.data.collections['Výpočet • FluidJenda'])
    col = bpy.data.collections.new('Výpočet • Mantaflow FLIP')
    other.collection.children.link(col)
    for k in range(1,frames+1):
        ob = frame_mesh(k)
        col.objects.link(ob)
        ob.data.materials.append(material)
        for t in (k-1,k,k+1):
            ob.hide_viewport = ob.hide_render = t!=k
            ob.keyframe_insert('hide_viewport',frame=t)
            ob.keyframe_insert('hide_render',frame=t)
        for curve in ob.animation_data.action.fcurves:
            for p in curve.keyframe_points:
                p.interpolation = 'CONSTANT'
    return other

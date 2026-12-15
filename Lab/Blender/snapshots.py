"""Portable playback of variable-topology meshes without external caches."""
import bpy
import numpy as np


def frame_mesh(path, name):
    with np.load(path,allow_pickle=False) as data:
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


def attach(col,ob,material,k):
    col.objects.link(ob)
    ob.data.materials.append(material)
    for t in (k-1,k,k+1):
        ob.hide_viewport = ob.hide_render = t!=k
        ob.keyframe_insert('hide_viewport',frame=t)
        ob.keyframe_insert('hide_render',frame=t)
    for curve in ob.animation_data.action.fcurves:
        for p in curve.keyframe_points:
            p.interpolation = 'CONSTANT'

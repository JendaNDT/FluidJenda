"""Portable display of triangulated Mantaflow snapshots, one per animation frame."""
import bpy
from snapshots import frame_mesh, attach
from reach import root,frames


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
        ob = frame_mesh(root/f'flip-{k:02}.npz',f'FLIP • {k:02}')
        attach(col,ob,material,k)
    return other

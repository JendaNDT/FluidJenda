"""Export each animated water surface as one Alembic track for a geometry cache."""
from pathlib import Path
import sys
import bpy

root = Path(sys.argv[sys.argv.index('--')+1]).resolve()
bpy.ops.wm.open_mainfile(filepath=str(root/'FluidJenda-Potok.blend'),load_ui=False)
scene = bpy.context.scene
n = scene.frame_end
assert bpy.app.build_options.alembic
assert scene.name.startswith('01')
fj = next(o for o in scene.objects if o.name.startswith('Hladina'))

def write(ob,name):
    bpy.ops.object.select_all(action='DESELECT')
    bpy.context.view_layer.objects.active = ob
    ob.select_set(True)
    r = bpy.ops.wm.alembic_export(filepath=str(root/(name+'.abc')),selected=True,
        start=1,end=n,flatten=True,uvs=False,normals=False,triangulate=True,
        export_hair=False,export_particles=False,as_background_job=False)
    if 'FINISHED' not in r:
        raise RuntimeError(name)

write(fj,'Voda-FJ')
# Mesh snapshots can change topology. Select a single instance by timeline index
# and realize it in a temporary object. No scripts needed at playback time.
library = bpy.data.collections.new('Per-frame geometry')
for k in range(1,n+1):
    snapshot = bpy.data.objects[f'FLIP • {k:02}']
    library.objects.link(bpy.data.objects.new(f'Frame{k:02}',snapshot.data))
body = bpy.data.objects.new('Voda_FLIP',bpy.data.meshes.new('Single track'))
scene.collection.objects.link(body)
ng = bpy.data.node_groups.new('Frames','GeometryNodeTree')
ng.interface.new_socket(name='Geometry',in_out='OUTPUT',socket_type='NodeSocketGeometry')
source = ng.nodes.new('GeometryNodeCollectionInfo')
source.inputs['Collection'].default_value = library
source.inputs['Separate Children'].default_value = True
index = ng.nodes.new('GeometryNodeInputIndex')
time = ng.nodes.new('GeometryNodeInputSceneTime')
inc = ng.nodes.new('ShaderNodeMath')
inc.operation = 'ADD'
inc.inputs[1].default_value = 1
ng.links.new(index.outputs[0],inc.inputs[0])
choose = ng.nodes.new('ShaderNodeMath')
choose.operation = 'COMPARE'
choose.inputs[2].default_value = .25
ng.links.new(time.outputs['Frame'],choose.inputs[0])
ng.links.new(inc.outputs[0],choose.inputs[1])
part = ng.nodes.new('GeometryNodeSeparateGeometry')
part.domain = 'INSTANCE'
ng.links.new(source.outputs[0],part.inputs['Geometry'])
ng.links.new(choose.outputs[0],part.inputs['Selection'])
realize = ng.nodes.new('GeometryNodeRealizeInstances')
ng.links.new(part.outputs['Selection'],realize.inputs[0])
ng.links.new(realize.outputs[0],ng.nodes.new('NodeGroupOutput').inputs['Geometry'])
body.modifiers.new('FLIP','NODES').node_group = ng
for k in (1,18,n):
    scene.frame_set(k)
    deps = bpy.context.evaluated_depsgraph_get()
    mesh = body.evaluated_get(deps).data
    target = bpy.data.objects[f'FLIP • {k:02}'].data
    if len(mesh.vertices)!=len(target.vertices):
        raise RuntimeError(f'FLIP frame {k} has wrong size')
write(body,'Voda-FLIP')

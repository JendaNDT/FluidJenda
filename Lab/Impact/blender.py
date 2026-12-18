"""Bake the measured surfaces into standalone Blender shape keys (SI metres)."""
import bpy
import csv
from mathutils import Vector
import numpy as np
from pathlib import Path
import sys

names=['Dopad z 20 cm','Deset dopadů','Dopad z 5 cm','Bez dopadu']
views=[20,21,15,0]
root=Path(sys.argv[sys.argv.index('--')+1]).resolve()
with (root/'impact.csv').open() as stream:
    rows=list(csv.DictReader(stream))
nx,ny=96,64
waves=np.fromfile(root/'impact.bin','<f4').reshape(4,121,ny*nx)
waves+=np.array([float(r['base_m']) for r in rows],dtype='f').reshape(4,121,1)
with (root/'air.csv').open() as stream:
    air=list(csv.DictReader(stream))
with (root/'events.csv').open() as stream:
    impacts=list(csv.DictReader(stream))


def material(label,rgb,rough,metal=0):
    m=bpy.data.materials.new(label)
    m.diffuse_color=(*rgb,1)
    m.use_nodes=True
    bs=m.node_tree.nodes['Principled BSDF']
    bs.inputs['Base Color'].default_value=(*rgb,1)
    bs.inputs['Roughness'].default_value=rough
    bs.inputs['Metallic'].default_value=metal
    return m


def add(scene,label,data,location=(0,0,0)):
    ob=bpy.data.objects.new(label,data)
    scene.collection.objects.link(ob)
    ob.location=location
    return ob


def look(ob,target):
    ob.rotation_euler=(Vector(target)-ob.location).to_track_quat('-Z','Y').to_euler()


def geometry(scene,label,points,faces,mat):
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(points,[],faces)
    mesh.materials.append(mat)
    return add(scene,label,mesh)


def build(k):
    sc=bpy.data.scenes.new(f'{k+1:02} · {names[k]}')
    bpy.context.window.scene=sc
    sc.frame_start,sc.frame_end,sc.render.fps=1,121,24
    sc.render.engine='CYCLES'
    sc.cycles.samples=48
    sc.cycles.use_denoising=True
    sc.render.resolution_x,sc.render.resolution_y=1440,840
    sc.render.resolution_percentage=100
    sc.view_settings.look='AgX - Medium High Contrast'
    sc.world=bpy.data.worlds.new('Studio')
    sc.world.use_nodes=True
    sc.world.node_tree.nodes['Background'].inputs[0].default_value=(.02,.06,.09,1)
    width,length=.6,.9
    sc['SecondsPerSample']=float(rows[k*121+1]['time_s'])
    # Sample points are cell centres, not the physical endpoints of the pool.
    points=np.zeros((nx*ny,3),dtype='f')
    points[:,0]=np.tile(((np.arange(nx)+.5)/nx-.5)*length,ny)
    points[:,1]=np.repeat(((np.arange(ny)+.5)/ny-.5)*width,nx)
    quads=[(i,i+1,i+1+nx,i+nx) for i in range(nx*(ny-1)) if i%nx!=nx-1]
    colour=(.018,.16,.22)
    mat=material(names[k],colour,.045,.36)
    bs=mat.node_tree.nodes['Principled BSDF']
    # Colour encodes directional slope. This increases contrast, never height.
    nodes,links=mat.node_tree.nodes,mat.node_tree.links
    geom=nodes.new('ShaderNodeNewGeometry')
    geom.location=(-950,240)
    dot=nodes.new('ShaderNodeVectorMath')
    dot.operation='DOT_PRODUCT'
    dot.location=(-740,240)
    dot.inputs[1].default_value=(.82,.572,0)
    links.new(geom.outputs['Normal'],dot.inputs[0])
    gain=nodes.new('ShaderNodeMath')
    gain.operation='MULTIPLY_ADD'
    gain.label='Kontrast sklonu'
    gain.location=(-510,240)
    gain.inputs[1].default_value=[130,90,230,130][k]
    gain.inputs[2].default_value=.5
    links.new(dot.outputs['Value'],gain.inputs[0])
    ramp=nodes.new('ShaderNodeValToRGB')
    ramp.location=(-300,240)
    links.new(gain.outputs[0],ramp.inputs[0])
    stops=ramp.color_ramp.elements
    stops[0].color=(.001,.005,.016,1)
    stops[1].color=(.69,.99,1.,1)
    stops.new(.5).color=(*colour,1)
    links.new(ramp.outputs[0],bs.inputs['Base Color'])
    bs.inputs['Coat Weight'].default_value=.12
    bs.inputs['Coat Roughness'].default_value=.025
    water=geometry(sc,'Hladina',points.tolist(),quads,mat)
    water.data.polygons.foreach_set('use_smooth',np.ones(len(quads),dtype=bool))
    water.shape_key_add(name='Klid')
    for n,z in enumerate(waves[k]):
        key=water.shape_key_add(name=f'Vzorek {n:03}')
        points[:,2]=z
        key.data.foreach_set('co',points.ravel())
        for frame,value in ((n,0),(n+1,1),(n+2,0)):
            key.value=value
            key.keyframe_insert('value',frame=frame)
    for curve in water.data.shape_keys.animation_data.action.fcurves:
        for knot in curve.keyframe_points:
            knot.interpolation='LINEAR'
    mod=water.modifiers.new('Vyhlazení náhledu','SUBSURF')
    mod.levels=1
    mod.render_levels=2
    border=material('Čedič',(.017,.032,.042),.38)
    brass=material('Mosaz',(.69,.33,.06),.29,.55)
    for sign in (-1,1):
        for j in (0,1):
            bpy.ops.mesh.primitive_cube_add(size=1)
            rim=bpy.context.object
            rim.location=((length*.503*sign,0,-.01*length) if j==0 else (0,(width*.5+.003*length)*sign,-.01*length))
            rim.dimensions=((.017*length,width+.024*length,.044*length) if j==0 else
                            (length,.022*length,.044*length))
            rim.data.materials.append(brass if (j==0 and sign==-1) else border)
    for event in impacts:
        if int(event['scene'])!=k:
            continue
        tick=float(event['time_s'])*60+1
        sc.timeline_markers.new('Dopad '+event['id'],frame=round(tick))
        bpy.ops.mesh.primitive_uv_sphere_add(radius=(3e-6/(4*np.pi))**(1/3))
        drop=bpy.context.object
        drop.name='Dávka '+event['id']
        drop.data.materials.append(material('Voda',(.1,.68,.94),.1))
        x,y=float(event['x_m']),float(event['y_m'])
        for row in air:
            if int(row['scene'])==k and abs(float(row['x_m'])-x)+abs(float(row['y_m'])-y)<1e-7:
                drop.location=(x-.45,y-.3,float(row['z_m']))
                drop.keyframe_insert('location',frame=1+int(row['frame']))
        drop.location=(x-.45,y-.3,float(event['z_m'])-.12)
        drop.keyframe_insert('location',frame=tick)
        for frame,value in ((1,1),(tick,0)):
            drop.scale=(value,)*3
            drop.keyframe_insert('scale',frame=frame)
        for curve in drop.animation_data.action.fcurves:
            for knot in curve.keyframe_points:
                # Blender merges scale keys closer than its frame tolerance.
                knot.interpolation='CONSTANT' if curve.data_path=='scale' else 'LINEAR'
    bpy.ops.mesh.primitive_cylinder_add(vertices=64,radius=.025,depth=.05)
    float_ob=bpy.context.object
    float_ob.name='Plovák'
    float_ob.location=(.085,.005,.005)
    float_ob.data.materials.append(material('Oranžová',(.99,.16,.025),.24))
    bevel=float_ob.modifiers.new('Lem','BEVEL')
    bevel.width,bevel.segments=.002,4
    for n in range(121):
        float_ob.location.z=.005+float(rows[121*k+n]['body_m'])
        float_ob.keyframe_insert('location',index=2,frame=n+1)
    cam=sc.camera=add(sc,'Kamera',bpy.data.cameras.new('Makro'),(.14*length,-1.39*length,.94*length))
    look(cam,(0,0,0))
    cam.data.lens=43
    cam.data.clip_start=.001
    # Narrow studio reflections make the measured slopes visible.
    for x,y,z,w,h,power,col in [
            (-.68,1.42,.85,.11,1.7,30,(.58,.85,1)),
            (.32,1.6,1.11,.095,1.6,42,(1,.89,.67)),
            (.55,1.6,1.11,.022,1.55,9,(1,.68,.34)),
            (-.45,-.7,1.65,1.15,.85,26,(.46,.75,1))]:
        lamp=bpy.data.lights.new('Softbox','AREA')
        lamp.shape='RECTANGLE'
        lamp.size,lamp.size_y=w*length,h*length
        lamp.energy=power*length*length*(1.3 if y<0 else .15)
        lamp.color=col
        look(add(sc,'Odraz',lamp,(x*length,y*length,z*length)),(0,0,0))
    sc.frame_set(views[k]+1)
    return sc


if 'check' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(root/'Dopad.blend'),load_ui=False,use_scripts=False)
    assert len(bpy.data.scenes)==4
    for k,sc in enumerate(bpy.data.scenes):
        bpy.context.window.scene=sc
        water=next(o for o in sc.objects if o.name.startswith('Hladina'))
        spheres=[o for o in sc.objects if o.name.startswith('Dávka ')]
        assert len(spheres)==[1,10,1,0][k]
        coords=np.empty((nx*ny,3),dtype='f')
        for n in range(121):
            sc.frame_set(n+1)
            deps=bpy.context.evaluated_depsgraph_get()
            visible=[o.evaluated_get(deps) for o in spheres if o.evaluated_get(deps).scale.x>.5]
            falling=[a for a in air if int(a['scene'])==k and int(a['frame'])==n]
            assert len(visible)==len(falling),(k,n)
            for a in falling:
                position=Vector((float(a['x_m'])-.45,float(a['y_m'])-.3,float(a['z_m'])))
                assert min((o.location-position).length for o in visible)<1e-6
            active=water.evaluated_get(deps)
            keys=active.data.shape_keys.key_blocks
            keys[n+1].data.foreach_get('co',coords.ravel())
            assert np.array_equal(coords[:,2],waves[k,n])
            assert keys[n+1].value==1 and sum(key.value for key in list(keys)[1:])==1
            z=next(o for o in sc.objects if o.name.startswith('Plovák')).evaluated_get(deps).location.z
            assert abs(z-.005-float(rows[121*k+n]['body_m']))<1e-7
        print('OK',sc.name,flush=True)
elif 'render' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(root/'Dopad.blend'),load_ui=False,use_scripts=False)
    for k in (0,1,2):
        sc=bpy.data.scenes[k]
        bpy.context.window.scene=sc
        sc.frame_set(views[k]+1)
        sc.render.resolution_percentage=50
        sc.cycles.samples=8
        sc.render.filepath=str(root/f'pool-{k}.png')
        bpy.ops.render.render(write_still=True,scene=sc.name)
else:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    old=bpy.context.scene
    scenes=[build(k) for k in range(4)]
    bpy.data.scenes.remove(old)
    bpy.context.window.scene=scenes[1]
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_perspective='CAMERA'
                space.overlay.show_overlays=False
                space.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Dopad.blend'),compress=True)

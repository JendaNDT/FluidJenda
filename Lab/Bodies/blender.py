"""Bake the measured surfaces into standalone Blender shape keys (SI metres)."""
import bpy
import csv
from mathutils import Vector
import numpy as np
from pathlib import Path
import sys

names=['Plovák','Pád kamene','Tah 55 cm za sekundu','Tah 30 cm za sekundu','Obrácený směr','Mělčí voda']
views=[20,9,36,37,35,39]
root=Path(sys.argv[sys.argv.index('--')+1]).resolve()
with (root/'bodies.csv').open() as stream:
    rows=list(csv.DictReader(stream))
nx,ny=96,64
waves=np.fromfile(root/'bodies.bin','<f4').reshape(6,121,ny*nx)
waves+=np.array([float(r['mean_m']) for r in rows],dtype='f').reshape(6,121,1)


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
    gain.inputs[1].default_value=[50,13,16,45,16,16][k]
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
    if k==1:
        bs.inputs['Transmission Weight'].default_value=.38
        bs.inputs['IOR'].default_value=1.333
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
    depth=float(rows[k*121]['depth_m'])
    for sign in (-1,1):
        for j in (0,1):
            bpy.ops.mesh.primitive_cube_add(size=1)
            rim=bpy.context.object
            rim.location=((length*.503*sign,0,.005-depth/2) if j==0 else (0,(width*.5+.003*length)*sign,.005-depth/2))
            rim.dimensions=((.017*length,width+.024*length,depth+.01) if j==0 else
                            (length,.022*length,depth+.01))
            rim.data.materials.append(brass if (j==0 and sign==-1) else border)
    bpy.ops.mesh.primitive_cube_add(size=1,location=(0,0,-depth-.005))
    bed=bpy.context.object
    bed.dimensions=(.9,.60,.01)
    bed.data.materials.append(border)
    if k==1:
        bpy.ops.mesh.primitive_uv_sphere_add(radius=.024)
    else:
        bpy.ops.mesh.primitive_cube_add(size=1)
    body=bpy.context.object
    body.name='Těleso'
    if k!=1:
        body.dimensions=(.06,.06,.04)
        bpy.ops.object.transform_apply(location=False,rotation=False,scale=True)
        bevel=body.modifiers.new('Zaoblení','BEVEL')
        bevel.width,bevel.segments=.003,4
    body.data.materials.append(material('Oranžová',(.99,.22,.025),.24))
    if k>=2:
        sc.timeline_markers.new('Uvolnění tahu',frame=37)
        path=[(-.08,-.028),(.033,-.035),(.064,-.022),(.08,0),(.064,.022),(.033,.035),(-.08,.028)]
        points=[(x*w,y*w,z) for z,w in [(-.022,.78),(.021,1)] for x,y in path]
        faces=[tuple(reversed(range(7))),tuple(range(7,14))]+[(i,(i+1)%7,7+(i+1)%7,7+i) for i in range(7)]
        hull=geometry(sc,'Trup',points,faces,material('Lak',(.87,.86,.65),.23))
        bevel=hull.modifiers.new('Lem','BEVEL')
        bevel.width,bevel.segments=.004,3
        hull.rotation_euler.z=3.14159265 if k==4 else 0
        for x,z,dims,paint in [(-.012,.03,(.059,.047,.022),border),(-.012,.043,(.061,.049,.004),brass)]:
            bpy.ops.mesh.primitive_cube_add(size=1)
            part=bpy.context.object
            part.parent=hull
            part.location=(x,0,z)
            part.dimensions=dims
            part.data.materials.append(paint)
    for n in range(121):
        r=rows[k*121+n]
        body.location=(0,.09 if k>=2 else 0,float(r['z_m'])-depth)
        body.keyframe_insert('location',frame=n+1)
        if k>=2:
            hull.location=(float(r['hull_m'])-.45,-.045,.00046666666666667)
            hull.keyframe_insert('location',frame=n+1)
    for obj in ([body,hull] if k>=2 else [body]):
        for curve in obj.animation_data.action.fcurves:
            for knot in curve.keyframe_points:
                knot.interpolation='LINEAR'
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
    bpy.ops.wm.open_mainfile(filepath=str(root/'Telesa.blend'),load_ui=False,use_scripts=False)
    assert len(bpy.data.scenes)==6
    for k,sc in enumerate(bpy.data.scenes):
        bpy.context.window.scene=sc
        water=next(o for o in sc.objects if o.name.startswith('Hladina'))
        coords=np.empty((nx*ny,3),dtype='f')
        for n in range(121):
            sc.frame_set(n+1)
            deps=bpy.context.evaluated_depsgraph_get()
            active=water.evaluated_get(deps)
            keys=active.data.shape_keys.key_blocks
            keys[n+1].data.foreach_get('co',coords.ravel())
            assert np.array_equal(coords[:,2],waves[k,n])
            assert keys[n+1].value==1 and sum(key.value for key in list(keys)[1:])==1
            r=rows[121*k+n]
            z=next(o for o in sc.objects if o.name.startswith('Těleso')).evaluated_get(deps).location.z
            assert abs(z+float(r['depth_m'])-float(r['z_m']))<1e-7
            if k>=2:
                x=next(o for o in sc.objects if o.name.startswith('Trup')).evaluated_get(deps).location.x
                assert abs(x+.45-float(r['hull_m']))<1e-7
        print('OK',sc.name,flush=True)
elif 'render' in sys.argv:
    bpy.ops.wm.open_mainfile(filepath=str(root/'Telesa.blend'),load_ui=False,use_scripts=False)
    for k in (2,1,0):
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
    scenes=[build(k) for k in range(6)]
    bpy.data.scenes.remove(old)
    bpy.context.window.scene=scenes[2]
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.region_3d.view_perspective='CAMERA'
                space.overlay.show_overlays=False
                space.shading.color_type='MATERIAL'
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'Telesa.blend'),compress=True)

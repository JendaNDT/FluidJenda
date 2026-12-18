"""Blender 4.3. Bake the 10 mm recording, independent of Python at playback."""
import bpy
import bmesh
import csv
import sys
import math
from mathutils import Vector
from pathlib import Path

root=Path(sys.argv[sys.argv.index('--')+1]).resolve()
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.name='Přepad · 10 mm'
sc.render.engine='CYCLES'
sc.cycles.samples=6
sc.cycles.use_denoising=False
sc.render.resolution_percentage=100
sc.render.fps=30
sc.frame_start=1
sc.frame_end=181
sc.unit_settings.system='METRIC'
sc.world=bpy.data.worlds.new('Pozadí')
sc.world.color=(.003,.009,.017)
sc.view_settings.view_transform='Standard'
sc.render.image_settings.file_format='PNG'

def data(name):
    with (root/'0'/(name+'.csv')).open() as f:
        return list(csv.DictReader(f))

def mat(name,c,light=.55,alpha=1):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*c,alpha)
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=(*c,1)
    bs.inputs['Roughness'].default_value=.28
    bs.inputs['Emission Color'].default_value=(*c,1)
    bs.inputs['Emission Strength'].default_value=light
    bs.inputs['Alpha'].default_value=alpha
    return m

def add(name,mesh,material):
    obj=bpy.data.objects.new(name,mesh)
    sc.collection.objects.link(obj)
    mesh.materials.append(material)
    return obj

def box(name,lo,hi,m):
    bpy.ops.mesh.primitive_cube_add(size=1,location=tuple((a+b)/2 for a,b in zip(lo,hi)))
    o=bpy.context.object
    o.name=name
    o.scale=tuple(b-a for a,b in zip(lo,hi))
    o.data.materials.append(m)
    return o

def animate(o,coords):
    o.shape_key_add(name='Základ')
    for n,xyz in enumerate(coords):
        key=o.shape_key_add(name=f'Čas {n/30:.3f} s',from_mix=False)
        key.data.foreach_set('co',[v for p in xyz for v in p])
        for f,value in [(n,0),(n+1,1),(n+2,0)]:
            key.value=value
            key.keyframe_insert(data_path='value',frame=f)

def camera(name,pos,target):
    d=bpy.data.cameras.new(name)
    o=bpy.data.objects.new(name,d)
    sc.collection.objects.link(o)
    o.location=pos
    o.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
    d.type='ORTHO'
    d.ortho_scale=.98
    return o

side=camera('01  Boční řez',(.45,-1.5,.31),(.45,.15,.31))
top=camera('02  Shora',(.45,.15,2),(.45,.15,.1))
top.rotation_euler=(0,0,0)
base=mat('Břidlice',(.026,.073,.105))
pool=mat('Hloubka',(.008,.115,.22))
line=mat('Měřítko',(.08,.27,.39))
water=mat('Voda',(.009,.42,.64))
air=mat('Vzduch',(.45,1,.85),1.2)
spray=mat('Tříšť',(1,.46,.12),1.1)
foam=mat('Pěna',(.85,.96,1),1)
glass=mat('Hladina',(.015,.31,.48),.7,.26)
box('Dno',(0,0,-.01),(.9,.30,0),pool)
box('Zadní stěna',(0,.30,0),(.9,.31,.30),pool)
box('Horní nádrž',(.04,.09,.532),(.16,.21,.54),base)
box('Podpěra',(.04,.09,.30),(.055,.21,.532),base)
for i in range(10):
    x=.1*i
    box('Dělení 10 cm',(x,0,.0001),(x+.00055,.30,.0005),line)
    box('Svislice',(x,.299,0),(x+.00055,.30,.30),line)
for i in range(1,4):
    box('Vodorovné dělení',(0,.299,.1*i),(.9,.30,.1*i+.0005),line)
lip=box('Horní voda',(.04,.09,.54),(.16,.21,.59),water)
surface=box('Střední hladina',(0,0,.299),(.90,.30,.30),glass)
edge=box('Řez hladinou',(0,.001,.299),(.90,.002,.30),water)
rows=data('flow')[:181]
for frame,r in enumerate(rows,1):
    h=float(r['top_m'])-.54
    lip.location.z=.54+h/2
    lip.scale.z=h
    lip.keyframe_insert(data_path='location',frame=frame)
    lip.keyframe_insert(data_path='scale',frame=frame)
    for o in (surface,edge):
        o.location.z=float(r['level_m'])-.0005
        o.keyframe_insert(data_path='location',frame=frame)
shapes={kind:[[] for _ in rows] for kind in 'wasf'}
for r in data('points'):
    i=int(r['frame'])
    if i>=len(rows): continue
    xyz=tuple(float(r[k]) for k in ('x','y','z'))
    shapes[r['kind']][i].append((xyz,float(r['radius'])))
for r in data('surface'):
    i=int(r['frame'])
    if i>=len(rows) or float(r['coverage'])<.002: continue
    xyz=((int(r['column'])+.5)*.03,(int(r['row'])+.5)*.03,float(rows[i]['level_m'])+.0008)
    shapes['f'][i].append((xyz,.015*math.sqrt(float(r['coverage']))))
for kind,name,m in [('w','Proud',water),('a','Bubliny',air),('s','Tříšť',spray),('f','Plocha pěny',foam)]:
    bm=bmesh.new()
    if kind=='f': bmesh.ops.create_cube(bm,size=2)
    else: bmesh.ops.create_icosphere(bm,subdivisions=2,radius=1)
    bm.verts.index_update()
    verts=[tuple(v.co) for v in bm.verts]
    faces=[tuple(v.index for v in f.verts) for f in bm.faces]
    bm.free()
    peak=max(map(len,shapes[kind]))
    def coordinates(frame):
        for j in range(peak):
            (x,y,z),radius=frame[j] if j<len(frame) else ((0,0,0),0)
            for a,b,c in verts:
                yield (x+radius*a,y+radius*b,z+radius*c*(.09 if kind=='f' else 1))
    mesh=bpy.data.meshes.new(name)
    mesh.from_pydata(list(coordinates([])),[],[tuple(v+j*len(verts) for v in f) for j in range(peak) for f in faces])
    mesh.update()
    o=add(name,mesh,m)
    animate(o,(coordinates(items) for items in shapes[kind]))
    print(name,peak,flush=True)
bpy.ops.object.light_add(type='AREA',location=(.40,-.40,1.3))
light=bpy.context.object
light.data.energy=8
light.data.shape='DISK'
light.data.size=.6
sc.frame_set(31)
for cam,h,file in [(top,500,'shora'),(side,944,'rez')]:
    sc.camera=cam
    sc.render.resolution_x=1440
    sc.render.resolution_y=h
    sc.render.filepath=str(root/(file+'.png'))
    bpy.ops.render.render(write_still=True)
sc.render.filepath='//render/'
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type=='VIEW_3D':
            area.spaces.active.region_3d.view_perspective='CAMERA'
            area.spaces.active.shading.color_type='MATERIAL'
            area.spaces.active.overlay.show_overlays=False
bpy.ops.wm.save_as_mainfile(filepath=str(root/'Prepad.blend'),compress=True)

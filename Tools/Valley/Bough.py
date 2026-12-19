"""Blender background bake of an original fir branch, root at bottom centre."""
import bpy, math, random, pathlib
from mathutils import Vector
bpy.ops.wm.read_factory_settings(use_empty=True)
rng = random.Random(64)
v, f, mat = [], [], []
def blade(a,b,w,m):
    delta=b-a
    side=Vector((delta.y,-delta.x,0)).normalized()*w
    i=len(v)
    v.extend((a-side,a+side,b+side*.24,b-side*.24))
    f.append((i,i+1,i+2,i+3))
    mat.append(m)
def twig(a,angle,length,level):
    def at(t):
        return a+Vector((math.sin(angle)*t,math.cos(angle)*t,.05*t*t))*length
    blade(a,at(1),[.003,.005,.009,.013][level],0)
    for sign in (-1,1):
        for i in range([10,5,7,12][level]):
            t=(i+rng.random())/[10,5,7,12][level]
            theta=angle+sign*rng.uniform(.39,1.26)
            if level:
                frac=[0,.46,.39,.33][level]
                twig(at(t),theta,length*frac*rng.uniform(.68,1.19)*(1-.73*t),level-1)
            else:
                start=at(t)
                blade(start,start+Vector((math.sin(theta),math.cos(theta),rng.uniform(-.3,.3)))*rng.uniform(.009,.021),rng.uniform(.0007,.0015),rng.randint(1,4))
twig(Vector((0,-.48,0)),0,.9,3)
mesh=bpy.data.meshes.new("Fir")
mesh.from_pydata(v,[],f)
for color in [(.09,.052,.021),(.038,.085,.038),(.089,.146,.054),(.15,.199,.085),(.054,.121,.064)]:
    m=bpy.data.materials.new('Needle')
    m.diffuse_color=(*color,1)
    mesh.materials.append(m)
mesh.polygons.foreach_set('material_index',mat)
s=bpy.context.scene
s.collection.objects.link(bpy.data.objects.new('Branch',mesh))
bpy.ops.object.camera_add(location=(0,0,3))
s.camera=bpy.context.object
s.camera.data.type='ORTHO'
s.camera.data.ortho_scale=1.02
s.render.engine='BLENDER_WORKBENCH'
s.display.shading.light='FLAT'
s.display.shading.color_type='MATERIAL'
s.render.film_transparent=True
s.view_settings.view_transform='Standard'
s.render.resolution_percentage=100
s.render.resolution_x=s.render.resolution_y=1024
s.render.image_settings.file_format='PNG'
s.render.image_settings.color_mode='RGBA'
s.render.filepath=str(pathlib.Path(__file__).resolve().parents[2]/'build/Alpine/Bough.png')
bpy.ops.render.render(write_still=True)


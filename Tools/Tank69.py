"""Run in the UE editor once to author the Tank69 map and its materials."""
import unreal as u
V=u.Vector
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
dest='/Game/Tank69'
path=dest+'/Tank69'
assets=u.EditorAssetLibrary
assert not assets.does_asset_exist(path)
assert level.new_level(path)
editor.set_level_viewport_camera_info(V(186,336,198),u.Rotator(roll=0,pitch=-19,yaw=-119))
tools=u.AssetToolsHelpers.get_asset_tools()
lib=u.MaterialEditingLibrary
def setp(obj,**kw):
    for k,v in kw.items(): obj.set_editor_property(k,v)
    return obj
def material(name,rgb,metal=0.,rough=.35,glow=.06,alpha=1.):
    m=tools.create_asset('M_'+name,dest,u.Material,u.MaterialFactoryNew())
    if alpha<1: setp(m,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True,translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    def out(kind,p,y,**kw):
        n=setp(lib.create_material_expression(m,getattr(u,'MaterialExpression'+kind),-400,y),**kw)
        assert lib.connect_material_property(n,'',getattr(u.MaterialProperty,'MP_'+p))
    out('Constant3Vector','BASE_COLOR',0,constant=u.LinearColor(*rgb,1))
    out('Constant3Vector','EMISSIVE_COLOR',220,constant=u.LinearColor(*(x*glow for x in rgb),1))
    out('Constant','ROUGHNESS',450,r=rough)
    out('Constant','METALLIC',610,r=metal)
    if alpha<1: out('Constant','OPACITY',770,r=alpha)
    lib.recompile_material(m)
    assets.save_loaded_asset(m,False)
    return m
def spawn(cls,label,pos):
    a=actors.spawn_actor_from_class(cls,V(*pos))
    a.set_actor_label(label)
    return a
def box(label,p,size,m,shape='Cube'):
    a=spawn(u.StaticMeshActor,label,p)
    comp=a.static_mesh_component
    comp.set_static_mesh(assets.load_asset('/Engine/BasicShapes/'+shape))
    comp.set_material(0,m)
    a.set_actor_scale3d(V(*(s*.01 for s in size)))
    comp.set_collision_enabled(u.CollisionEnabled.NO_COLLISION)
    return a
def sun(name,pitch,yaw,intensity,tint):
    a=spawn(u.DirectionalLight,name,(0,0,350))
    a.set_actor_rotation(u.Rotator(roll=0,pitch=pitch,yaw=yaw),False)
    c=a.light_component
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_intensity(intensity)
    c.set_light_color(u.LinearColor(*tint,1))
    return c
key=sun('Key',-48,-125,5.3,(1.,.96,.89))
fill=sun('Rim',-35,40,2.7,(.66,.84,1.))
fill.set_cast_shadows(False)
steel=material('Steel',(.25,.36,.44),.6,.25,.25)
base=material('Basalt',(.026,.05,.077),.35,.27,.25)
ivory=material('Ceramic',(.57,.68,.71),.18,.34,.22)
orange=material('Copper',(.98,.235,.027),.28,.25,.4)
box('Bench',(0,0,-10),(323,112,12),base)
box('Bed',(0,0,-2),(305,95,4),ivory)
box('Sill',(-97.5,0,30),(105,90,60),steel)
box('Weir',(63.75,15,22.5),(22.5,30,45),ivory)
for side in [-1,1]:
    box('Rail',(0,side*46,0),(305,2,4),steel)
    box('Guide',(-45,side*47,86),(4,5,172),orange)
    for end in [-1,1]:
        box('Post',(end*151,side*46,75),(2,2,150),steel)
box('Crossbar',(-45,0,171),(7,101,5),orange)
actors.select_nothing()
print('Tank frame ready')
def mat(s): return assets.load_asset(dest+'/M_'+s)
steel,base,ivory,orange=map(mat,['Steel','Basalt','Ceramic','Copper'])
key=next(a for a in actors.get_all_level_actors() if a.get_actor_label()=='Key').light_component
key.set_editor_property('forward_shading_priority',1)
glass=material('Glass',(.23,.72,.87),.12,.15,.65,.062)
edge=material('Edge',(.28,.65,.78),.2,.25,.58)
dark=material('Graphite',(.016,.032,.053),.1,.62,.32)
cyan=material('Indicator',(.025,.83,1.),.05,.34,1.3)
box('Studio',(0,0,-29),(25000,25000,2),dark)
for s in (-1,1):
    for x in (-134,134):
        box('Foot',(x,s*38,-22),(26,16,12),steel)
    box('Glass side',(0,s*45.6,75),(300,1.1,150),glass)
    box('Glass rim',(0,s*45.6,150),(300,1.15,.42),edge)
    box('Glass end',(s*150.6,0,75),(1.1,90,150),glass)
    box('Lip',(s*150.6,0,150),(1.15,90,.42),edge)
    box('Accent',(0,s*56.1,-7),(318,.35,.55),cyan)
    for i in range(31):
        w=7 if i%5==0 else 3.2
        box('Depth scale',(s*(147-w/2),46.3,i*5), (w,.16,.34),ivory)
    for x in (-156,156):
        box('Clamp',(x,s*48,-3.6),(5,5,1.1),steel,'Cylinder')
    box('Bearing',(-45,s*25,175),(9,9,4),steel,'Cylinder')
    box('Rod',(-45,s*25,180),(2,2,32),steel,'Cylinder')
for i in range(31):
    length=4 if i%5==0 else 1.8
    box('Ruler',(-150+i*10,56.15,-10-length/2),(.38,.3,length),ivory)
for i in range(1,10):
    box('Sill rib',(-150+i*10,45.05,29),(1.1,.4,50),base)
for s in (-1,1):
    box('Seal',(-45,s*46.5,31),(6,3,62),base)
box('Target strip',(63.75,15,45.04),(22,29,.1),orange)
box('Threshold',(-46.5,0,60.1),(3,89,.35),ivory)
actors.select_nothing()
editor.set_level_viewport_camera_info(V(112,290,173),u.Rotator(roll=0,pitch=-17,yaw=-111))
level.save_current_level()
print('Tank glazing ready')
assert editor.get_editor_world().get_path_name().startswith(path+'.')
pool=material('Pool',(.005,.32,.55),.14,.12,.65,.68)
for a in [box('Initial reservoir',(-97.5,0,93.75),(105,90,67.5),pool),box('Initial pool',(52.5,0,7.5),(195,90,15),pool)]:
    a.set_actor_hidden_in_game(True)
    a.set_editor_property('is_editor_only_actor',True)
g=box('Sluice',(-45,0,99),(2,89.5,78),assets.load_asset(dest+'/M_Steel'))
g.static_mesh_component.set_mobility(u.ComponentMobility.MOVABLE)
g.set_editor_property('tags',['TankGate'])
actors.select_nothing()
level.save_current_level()
print('Initial tank ready')
def water_shader():
    m=tools.create_asset('M_Stream',dest,u.Material,u.MaterialFactoryNew())
    setp(m,blend_mode=u.BlendMode.BLEND_TRANSLUCENT,two_sided=True,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    def node(t,y): return lib.create_material_expression(m,getattr(u,'MaterialExpression'+t),-850,y)
    v=node('VertexColor',0)
    inputs={'Dye':v,'Eye':node('CameraVectorWS',250),'Norm':node('PixelNormalWS',470)}
    code="""
    float3 n = normalize(Norm);
    float3 r = reflect(-Eye,n);
    float f = pow(1-saturate(abs(dot(n,Eye))),4);
    float sky = saturate(r.z*.6+.42);
    float3 env = lerp(float3(.025,.11,.21),float3(.58,.85,1.),sky);
    float strips = smoothstep(.967,.995,cos(12*r.x + 5*r.y))*smoothstep(.15,.55,r.z);
    float key = pow(saturate(dot(r,normalize(float3(-.5,-.35,.8)))),55);
    return lerp(Dye.rgb*(.82+.24*n.z),env,.14+.72*f) + (strips*.55+key*1.6)*float3(.83,.96,1);
    """
    s=setp(lib.create_material_expression(m,u.MaterialExpressionCustom,-350,0),inputs=[setp(u.CustomInput(),input_name=k) for k in inputs],code=code,output_type=u.CustomMaterialOutputType.CMOT_FLOAT3)
    for k,i in inputs.items(): assert lib.connect_material_expressions(i,'',s,k)
    assert lib.connect_material_property(s,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(v,'A',u.MaterialProperty.MP_OPACITY)
    lib.recompile_material(m)
    assets.save_loaded_asset(m,False)
water_shader()
level.save_current_level()
print('Stream shader ready')
# A continuous studio background for shallow and front camera angles.
def studio():
    wall=tools.create_asset('M_Horizon',dest,u.Material,u.MaterialFactoryNew())
    setp(wall,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    c=setp(lib.create_material_expression(wall,u.MaterialExpressionConstant3Vector,-300,0),constant=u.LinearColor(.019,.038,.071,1))
    assert lib.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.recompile_material(wall)
    assets.save_loaded_asset(wall,False)
    for side in (-1,1):
        for p,size in [((side*3600,0,1800),(5,7200,3700)),((0,side*3600,1800),(7200,5,3700))]:
            box('Backdrop',p,size,wall).static_mesh_component.set_cast_shadow(False)
    glass=assets.load_asset(dest+'/M_Glass')
    setp(glass,shading_model=u.MaterialShadingModel.MSM_UNLIT)
    lib.delete_all_material_expressions(glass)
    tint=setp(lib.create_material_expression(glass,u.MaterialExpressionConstant3Vector,-350,0),constant=u.LinearColor(.15,.55,.72,1))
    alpha=setp(lib.create_material_expression(glass,u.MaterialExpressionConstant,-350,230),r=.037)
    assert lib.connect_material_property(tint,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
    assert lib.connect_material_property(alpha,'',u.MaterialProperty.MP_OPACITY)
    lib.recompile_material(glass)
    assets.save_loaded_asset(glass,False)
    actors.select_nothing()
    level.save_current_level()
studio()
print('Studio ready')

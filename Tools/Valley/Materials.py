"""Rebuild UE materials in the project using the UE PythonScriptPlugin commandlet."""
from pathlib import Path
import unreal as u
root = Path(__file__).resolve().parents[2] / "build/Alpine"
dest = "/Game/Valley"
assets = u.EditorAssetLibrary
tools = u.AssetToolsHelpers.get_asset_tools()
lib = u.MaterialEditingLibrary
def setp(obj, **kwargs):
    for key, value in kwargs.items():
        obj.set_editor_property(key, value)
    return obj

def load_texture(name):
    path = dest + "/" + name
    if not assets.does_asset_exist(path):
        source = root / (name + (".png" if name == "Bough" else ".jpg"))
        task = setp(u.AssetImportTask(), filename=str(source), destination_path=dest,
                    automated=True, save=True, replace_existing=False)
        tools.import_asset_tasks([task])
    tex = assets.load_asset(path)
    if not tex:
        raise RuntimeError(path)
    if name.endswith("_nor_dx"):
        setp(tex, srgb=False, compression_settings=u.TextureCompressionSettings.TC_NORMALMAP)
    if name == 'lake':
        setp(tex, max_texture_size=4096)
    assets.save_loaded_asset(tex)
    return tex

tex = {n: load_texture(n) for n in ["lake", "Bark", "Bough"] +
       [base+"_"+kind for base in ["Stone","Meadow","Pebble","Wall","Soil"] for kind in ["diff","nor_dx"]]}
u.log("ALPINE textures ready")

def node(kind, x=-1100, **props):
    y = rows.get(x, -420)
    rows[x] = y + 240
    return setp(lib.create_material_expression(m, getattr(u,"MaterialExpression"+kind), x, y), **props)

def plug(src, target, key, pin=""):
    if not lib.connect_material_expressions(src,pin,target,key):
        raise RuntimeError(f"Bad link to {key}")

def out(n, prop, pin=""):
    if not lib.connect_material_property(n,pin,getattr(u.MaterialProperty,"MP_"+prop)):
        raise RuntimeError(prop)

def custom(code, size=3, x=-340, **inputs):
    names=[setp(u.CustomInput(),input_name=k) for k in inputs]
    n=node("Custom",x,code=code,description=code[:30],inputs=names,
           output_type=getattr(u.CustomMaterialOutputType,"CMOT_FLOAT"+str(size)))
    for k,v in inputs.items():
        plug(v,n,k)
    return n

def sample(key, coords=None):
    n=node("TextureSample",-740,texture=tex[key],sampler_type=(
        u.MaterialSamplerType.SAMPLERTYPE_NORMAL if key.endswith("_nor_dx") else u.MaterialSamplerType.SAMPLERTYPE_COLOR))
    if coords:
        plug(coords,n,"UVs")
    return n

def create(name, **props):
    global m, rows
    rows={}
    path=dest+"/"+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,dest,u.Material,u.MaterialFactoryNew())
    lib.delete_all_material_expressions(m)
    setp(m,**props)

def finish():
    lib.recompile_material(m)
    assets.save_loaded_asset(m,False)
    u.log("ALPINE "+m.get_name())

create("M_Sky", shading_model=u.MaterialShadingModel.MSM_UNLIT, two_sided=True)
d=node("CameraVectorWS",-1550)
sphere="return float2(0.5+atan2(-D.y,-D.x)*0.15915494,0.5+asin(clamp(D.z,-1,1))*0.31830989);"
h=sample('lake',custom(sphere,2,-1100,D=d))
out(custom("return pow(max(H,0.001),1.28)*2.15;",H=h),"EMISSIVE_COLOR")
finish()

for name,key,rough in [('Rock','Stone',.83),('Concrete','Wall',.71),('Trunk','Bark',.93),('Alloy',None,.39)]:
    create('M_'+name)
    c=node('VertexColor')
    if key:
        out(custom("return A*C;",A=sample(key if key=='Bark' else key+'_diff'),C=c),'BASE_COLOR')
        if key!='Bark':
            out(sample(key+'_nor_dx'),'NORMAL')
    else:
        out(c,'BASE_COLOR')
        out(node('Constant',r=.48),'METALLIC')
    out(node('Constant',r=rough),'ROUGHNESS')
    finish()

create("M_Fir",blend_mode=u.BlendMode.BLEND_MASKED,two_sided=True,opacity_mask_clip_value=.26)
branch=sample('Bough')
out(custom("return A*C*float3(.77,.86,.87);",A=branch,C=node("VertexColor")),'BASE_COLOR')
out(branch,'OPACITY_MASK','A')
out(node('Constant',r=.86),'ROUGHNESS')
finish()

create("M_Grass",two_sided=True)
out(node('VertexColor'),'BASE_COLOR')
out(node('Constant',r=.9),'ROUGHNESS')
finish()

create("M_Banks")
weights=node("VertexColor")
uv=node("TextureCoordinate",-1750)
macro=custom("return P*0.087+0.19;",2,-1320,P=uv)
mod=sample('Soil_diff',macro)
for channel,prop in [('diff','BASE_COLOR'),('nor_dx','NORMAL')]:
    a,b,c=[sample(k+'_'+channel,uv) for k in ('Pebble','Meadow','Stone')]
    value="lerp(lerp(A,B*float3(.62,1.08,.75),smoothstep(.04,.9,W.r+0.7*(B.r-A.r))),C,W.g)" if channel=='diff' else "lerp(lerp(A,B,W.r),C,W.g)"
    code="return "+value+"*W.b*(.66+2.6*D.r);" if channel=='diff' else "return normalize("+value+");"
    out(custom(code,A=a,B=b,C=c,W=weights,**({'D':mod} if channel=='diff' else {})),prop)
out(node('Constant',r=.84),'ROUGHNESS')
finish()

create("M_Current",blend_mode=u.BlendMode.BLEND_TRANSLUCENT, two_sided=True,
       translucency_lighting_mode=u.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING,
       screen_space_reflections=True)
uv=node("TextureCoordinate",-1750)
v=node("TextureCoordinate",-1750,coordinate_index=1)
w=node("VertexColor",-1750)
t=node("ScalarParameter",-1750,parameter_name="Seconds",default_value=0)
# Two phase-shifted samples carry the detail through the local velocity field.
def drift(phase):
    return custom("float age=frac(T*0.49+"+phase+");return P*.14 - (clamp(V,-4.,4.)*.29)*age + float2(-.04,.013)*T;",2,-1320,P=uv,V=v,T=t)
a=sample('Stone_nor_dx',drift('0.0'))
b=sample('Stone_nor_dx',drift('0.5'))
c=sample('Pebble_nor_dx',custom("return P*.59 + float2(.073,-.052)*T;",2,-1320,P=uv,T=t))
n=custom("""float2 n=lerp(A.xy,B.xy,abs(2.*frac(T*.49)-1.));
return normalize(float3((n+0.38*C.xy)*(.12+.37*W.g),1.));""",x=-520,A=a,B=b,C=c,W=w,T=t)
foam=custom("return saturate(W.b*1.32-.38+(.68*C.x+.95*A.y)*saturate(W.b*4.));",1,-520,W=w,A=a,C=c)
out(n,"NORMAL")
out(custom("""float3 tint=lerp(float3(.032,.133,.105),float3(.004,.036,.035),saturate(W.r*1.85));
return lerp(tint,float3(.72,.84,.83),F);""",x=-190,W=w,F=foam),"BASE_COLOR")
out(custom("return lerp(.072,.42,F);",1,-190,F=foam),'ROUGHNESS')
out(custom("""float graze=pow(1.-saturate(abs(D.z)),4.);
return saturate(.16+W.r*1.16+F*.79+.38*graze);""",1,-190,D=node("CameraVectorWS"),W=w,F=foam),"OPACITY")
out(node("Constant",r=.34),'SPECULAR')
view=node("CameraVectorWS",-1550)
ref=custom("""float3 R=reflect(-D,N);
return float2(.5+atan2(R.y,R.x)*.15915494,.5-asin(clamp(R.z,-1,1))*.31830989);""",2,-125,D=view,N=n)
sky=node("TextureSample",125,texture=tex['lake'])
plug(ref,sky,'UVs')
out(custom("""float edge=pow(1.-saturate(dot(D,N)),4.);
return (float3(.004,.028,.024)+(.024+.47*edge)*H)*(1.-.86*F);""",x=420,H=sky,D=view,N=n,F=foam),'EMISSIVE_COLOR')
finish()


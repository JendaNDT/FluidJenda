"""Small, self-contained Cycles materials. All lengths are in object metres."""
import bpy

def node(tree, typ, x, y, **settings):
    n = tree.nodes.new(typ)
    n.location = (x,y)
    for k,v in settings.items():
        setattr(n,k,v)
    return n

def mat(name, rgb, rough=.62):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    m.diffuse_color = (*rgb,1)
    bs = m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value = (*rgb,1)
    bs.inputs['Roughness'].default_value = rough
    return m

def noise(t, coord, scale, at, detail=4):
    n = node(t,'ShaderNodeTexNoise',*at)
    n.inputs['Scale'].default_value = scale
    n.inputs['Detail'].default_value = detail
    n.inputs['Roughness'].default_value = .66
    t.links.new(coord,n.inputs[0])
    return n.outputs[0]

def ramp(t, source, stops, at):
    r = node(t,'ShaderNodeValToRGB',*at)
    t.links.new(source,r.inputs[0])
    e = r.color_ramp.elements
    e.remove(e[1])
    for i,(p,c) in enumerate(stops):
        a = e.new(p) if i else e[0]
        a.position = p
        a.color = (*c,1)
    return r.outputs[0]

def stone(name, rgb, moss=False):
    m = mat(name,rgb,.54)
    t = m.node_tree
    bs = t.nodes.get('Principled BSDF')
    tex = node(t,'ShaderNodeTexCoord',-1390,170).outputs['Object']
    coarse = noise(t,tex,6.2,(-1160,450),6)
    fine = noise(t,tex,155,(-1160,-10),3)
    v = lambda factor: tuple(min(1,a*factor) for a in rgb)
    stops = [(.24,v(.23)),(.43,v(.65)),(.56,v(1.13)),(.72,v(2.4))]
    if moss:
        stops = [(.24,v(.25)),(.43,v(.73)),(.53,v(1.16)),(.55,(.068,.085,.023)),(.68,(.224,.28,.05))]
    color = ramp(t,coarse,stops,(-875,445))
    grit = ramp(t,fine,[(.34,(.22,.19,.16)),(.53,(.70,.68,.64)),(.67,(1.,1.,.96))],(-875,125))
    blend = node(t,'ShaderNodeMixRGB',-500,360,blend_type='MULTIPLY')
    blend.inputs[0].default_value = .72
    t.links.new(color,blend.inputs[1])
    t.links.new(grit,blend.inputs[2])
    t.links.new(blend.outputs[0],bs.inputs['Base Color'])
    bump = node(t,'ShaderNodeBump',-350,-110)
    bump.inputs['Strength'].default_value = .44
    bump.inputs['Distance'].default_value = .003
    t.links.new(fine,bump.inputs['Height'])
    t.links.new(bump.outputs['Normal'],bs.inputs['Normal'])
    return m

def water():
    m = mat('Voda | IOR 1.333 • zelenomodrá absorpce',(.055,.35,.43))
    t = m.node_tree
    t.nodes.clear()
    out = node(t,'ShaderNodeOutputMaterial',660,80)
    glass = node(t,'ShaderNodeBsdfGlass',60,200)
    glass.inputs['IOR'].default_value = 1.333
    glass.inputs['Roughness'].default_value = .026
    v = node(t,'ShaderNodeVolumeAbsorption',250,-260)
    v.inputs['Color'].default_value = (.12,.62,.72,1)
    v.inputs['Density'].default_value = 2.42
    t.links.new(v.outputs[0],out.inputs['Volume'])
    # Use world space, shared by both meshes. Microdetail changes shading only.
    pos = node(t,'ShaderNodeNewGeometry',-1120,350).outputs['Position']
    scale = node(t,'ShaderNodeVectorMath',-900,345,operation='MULTIPLY')
    scale.inputs[1].default_value = (1,2.1,1)
    t.links.new(pos,scale.inputs[0])
    detail = noise(t,scale.outputs[0],9,(-635,340),3)
    bump = node(t,'ShaderNodeBump',-220,260)
    bump.inputs['Strength'].default_value = .49
    bump.inputs['Distance'].default_value = .007
    t.links.new(detail,bump.inputs['Height'])
    t.links.new(bump.outputs['Normal'],glass.inputs['Normal'])
    # Straight shadow rays limit noise. This is not a caustics calculation.
    light = node(t,'ShaderNodeLightPath',-235,670)
    trans = node(t,'ShaderNodeBsdfTransparent',40,-35)
    trans.inputs[0].default_value = (.77,.93,.97,1)
    mix = node(t,'ShaderNodeMixShader',395,140)
    t.links.new(light.outputs['Is Shadow Ray'],mix.inputs[0])
    t.links.new(glass.outputs[0],mix.inputs[1])
    t.links.new(trans.outputs[0],mix.inputs[2])
    t.links.new(mix.outputs[0],out.inputs['Surface'])
    return m

def sky():
    w = bpy.data.worlds.new('Obloha | mezery v korunách')
    w.use_nodes = True
    t = w.node_tree
    tex = node(t,'ShaderNodeTexCoord',-1000,240).outputs['Normal']
    n = noise(t,tex,2.65,(-740,240),5)
    col = ramp(t,n,[(.25,(.015,.035,.023)),(.48,(.075,.115,.085)),
                    (.527,(.52,.83,1.14)),(.72,(2.,2.55,3.1))],(-470,245))
    bg = t.nodes.get('Background')
    t.links.new(col,bg.inputs['Color'])
    bg.inputs[1].default_value = .8
    return w

def gneiss():
    """Weathered inclusions in the granite, in world units."""
    m = stone('Balvan • rula',(.167,.142,.118))
    t = m.node_tree
    bs = t.nodes.get('Principled BSDF')
    link = bs.inputs['Base Color'].links[0]
    original = link.from_socket
    pos = node(t,'ShaderNodeTexCoord',-1390,-430).outputs['Object']
    vector = node(t,'ShaderNodeVectorMath',-1120,-430,operation='DOT_PRODUCT')
    vector.inputs[1].default_value = (.58,.27,1.62)
    t.links.new(pos,vector.inputs[0])
    fault = noise(t,pos,8,(-1120,-690),6)
    deform = node(t,'ShaderNodeMath',-885,-545,operation='MULTIPLY_ADD')
    deform.inputs[1].default_value = .18
    t.links.new(fault,deform.inputs[0])
    t.links.new(vector.outputs['Value'],deform.inputs[2])
    vein = ramp(t,deform.outputs[0],[(.46,(0,0,0)),(.469,(.46,)*3),(.48,(0,)*3),
                  (.725,(0,)*3),(.734,(.82,)*3),(.751,(.25,)*3),(.761,(0,)*3),
                  (.81,(0,)*3),(.815,(.53,)*3),(.821,(0,)*3)],(-635,-440))
    mix = node(t,'ShaderNodeMixRGB',-235,450)
    t.links.new(vein,mix.inputs[0])
    t.links.new(original,mix.inputs[1])
    mix.inputs[2].default_value = (.42,.392,.311,1)
    t.links.new(mix.outputs[0],bs.inputs['Base Color'])
    # Slightly rougher macrostructure on the hero stone.
    old = bs.inputs['Normal'].links[0].from_socket
    relief = node(t,'ShaderNodeBump',-145,-285)
    relief.inputs['Strength'].default_value = .57
    relief.inputs['Distance'].default_value = .027
    t.links.new(fault,relief.inputs['Height'])
    t.links.new(old,relief.inputs['Normal'])
    t.links.new(relief.outputs[0],bs.inputs['Normal'])
    return m

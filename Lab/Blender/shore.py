"""Reproducible visible surroundings. Grains, plants and staff are not colliders."""
from math import sin, cos, pi
from random import Random
import bpy
import bmesh
import numpy as np
from mathutils import Vector
from reach import nx,ny,bed,obj
from materials import stone,mat

def ground(x,y):
    i,j = int((x+2)*nx/4), int((y+1)*ny/2)
    return float(bed[max(0,min(ny-1,j)),max(0,min(nx-1,i))])

def shade(ob):
    ob.data.polygons.foreach_set('use_smooth',np.ones(len(ob.data.polygons),bool))
    return ob

class Batch:
    def __init__(self):
        self.p, self.f, self.ids = [],[],[]

    def add(self, verts, faces, slot):
        idx = len(self.p)
        self.p.extend(verts)
        for face in faces:
            self.f.append(tuple(i+idx for i in face))
            self.ids.append(slot)

    def mesh(self, name, mats, collection):
        ob = obj(name,self.p,self.f,collection)
        for m in mats:
            ob.data.materials.append(m)
        ob.data.polygons.foreach_set('material_index',np.array(self.ids,dtype='i'))
        return ob

def template(level):
    mesh = bmesh.new()
    bmesh.ops.create_icosphere(mesh,subdivisions=level,radius=1)
    mesh.verts.index_update()
    points = [tuple(v.co) for v in mesh.verts]
    faces = [tuple(v.index for v in f.verts) for f in mesh.faces]
    mesh.free()
    return points,faces

def populate(col):
    rng = Random(52347)
    rand, unif = rng.random,rng.uniform
    stones = [stone('Valoun • '+n,c,m) for n,c,m in [
        ('Žula',(.25,.23,.195),False),('Jíl',(.29,.145,.063),False),
        ('Břidlice',(.12,.136,.128),False),('Křemen',(.52,.46,.36),False),
        ('Mech',(.153,.14,.08),True)]]
    ico = [None]+[template(k) for k in range(1,4)]
    def pebble(batch,x,y,z,r,slot,level):
        pts,faces = ico[level]
        phi,b,c = unif(0,2*pi),unif(.58,.98),unif(.43,.88)
        a1,a2 = sin(phi),cos(phi)
        verts = []
        for u,v,w in pts:
            s = r*unif(.915,1.072)
            verts.append((x+s*(u*a1+v*b*a2),y+s*(u*a2-v*b*a1),z+s*(w*c+.12*u)))
        # Mirrored horizontal basis, so reverse winding.
        batch.add(verts,[f[::-1] for f in faces],slot)

    gravel = Batch()
    for _ in range(5600):
        x,y = unif(-1.98,1.98),unif(-.76,.76)
        z = ground(x,y)
        if z>.125: continue
        r = .009+.036*rand()**3
        pebble(gravel,x,y,z-r*.07,r,rng.choice([0,0,1,1,2,2,2,3]),1 if r<.029 else 2)
    shade(gravel.mesh('Štěrk • vizuální vrstva',stones,col))
    rocks = Batch()
    for side in (-1,1):
        for i in range(72):
            x = unif(-2.2,2.2)
            y = side*unif(.69,1.19)+.047*sin(3*x)
            r = unif(.065,.245)
            z = min(.55,ground(x,y))-.041
            pebble(rocks,x,y,z,r,rng.choice([0,2,4,4]),3)
    shade(rocks.mesh('Kameny na břehu',stones,col))
    greens = [mat('Ostřice • '+str(k+1),rgb,.51) for k,rgb in enumerate([
        (.094,.204,.026),(.203,.31,.033),(.27,.39,.068),(.08,.14,.02),(.41,.36,.081)])]
    grass = Batch()
    for i in range(185):
        side = rng.choice([-1,1])
        x = unif(-2,2)
        y = unif(.73,1.18)*side+.047*sin(3*x)
        z = min(.60,ground(x,y))-.049
        size = unif(.135,.39)
        for b in range(22):
            angle = unif(-pi,pi)
            length = size*unif(.6,1.26)
            arc = unif(.14,1.05)
            u,v = cos(angle),sin(angle)
            ox,oy = x+unif(-.033,.033),y+unif(-.033,.033)
            w = unif(.002,.007)
            pts = []
            for t in (0,.25,.5,.75,.98):
                a = t*t*arc*length+.018*t
                h = t*length*(1.-arc*.62*t*t)
                for edge in (-1,1):
                    width = edge*w*(1-t*t)
                    pts.append((ox+u*a-v*width,oy+v*a+u*width,z+h+.3*width))
            grass.add(pts,[(k,k+1,k+3,k+2) for k in (0,2,4,6)],rng.randrange(5))
    shade(grass.mesh('Ostřice • trsy na břehu',greens,col))
    return stones

def staff(col):
    # A thin, visual stage reference, not a velocity probe or a physical obstacle.
    palette = [mat('Lať • smalt',(.84,.80,.65)),mat('Lať • inkoust',(.013,.025,.029)),
               mat('Lať • rumělka',(.66,.039,.012)),mat('Lať • dub',(.21,.081,.027))]
    base = Vector((.59,.43,0))
    u,v = Vector((.886,.464,0)),Vector((.464,-.886,0))
    pieces = Batch()
    def block(x,y,z,w,d,h,slot):
        p = [base+(x+dx*w)*u+(y+dy*d)*v+Vector((0,0,z+dz*h))
             for dz in [0,1] for dy in [0,1] for dx in [0,1]]
        pieces.add(p,[(0,1,3,2),(4,6,7,5),(0,4,5,1),(2,3,7,6),(0,2,6,4),(1,5,7,3)],slot)
    block(-.041,-.028,0,.082,.028,.689,3)
    block(-.039,0,.02,.078,.002,.654,0)
    for k in range(3,68):
        w = .032 if k%5==0 else .015
        block(-.039,.002,k*.01-.0014,w,.0008,.0028,1 if k%10 else 2)
    # Seven-segment decimetre digits, built as mesh for export.
    for number,parts in enumerate(['bc','abdeg','abcdg','bcfg','acdfg','acdefg'],1):
        for code,(x,z) in zip('abcdefg',[(0,2),(1,1),(1,-1),(0,-2),(-1,-1),(-1,1),(0,0)]):
            if code not in parts: continue
            w,h = (.004,.018) if x else (.018,.004)
            block(.016+x*.009-w/2,.0023,.1*number+z*.009-h/2,w,.001,h,2 if number%2 else 1)
    block(-.042,-.028,.689,.084,.032,.009,2)
    return pieces.mesh('Vodočet • dělení 1 cm • čísla v dm',palette,col)

def margins(col):
    """Continue both banks behind the close shot. No additional simulated water."""
    rng = Random(391)
    for side in (-1,1):
        p = []
        for j in range(18):
            for i in range(91):
                x = i*.067-3
                y = side*(.92+j*.068)
                z = .31+.37*min(1,j/3)+.04*sin(x*5+.2*j)+rng.uniform(-.027,.027)
                p.append((x,y,z))
        inds = [(i,i+1,i+92,i+91) for i in range(91*17) if i%91<90]
        if side==-1:
            inds = [f[::-1] for f in inds]
        b = shade(obj('Mech • okraj '+str(side),p,inds,col))
        b.data.materials.append(stone('Lesní půda '+str(side),(.074,.10,.024),True))
    # Broadleaf clumps among the sedges. Model each leaf with a central crease.
    plants = Batch()
    for _ in range(72):
        s = rng.choice([-1,1])
        a = rng.uniform(-2.2,2.2)
        b = s*rng.uniform(.8,1.55)
        z = min(.615,ground(a,b))-.015
        for j in range(rng.randrange(7,14)):
            u = rng.uniform(0,2*pi)
            long = rng.uniform(.09,.24)
            width = long*rng.uniform(.07,.17)
            up = rng.uniform(.24,.93)
            p = []
            for t in (0,.16,.34,.5,.68,.85,1):
                for edge in (-1,0,1):
                    w = width*edge*(sin(pi*t)**.86+.004)
                    p.append((a+long*t*cos(u)-w*sin(u),b+long*t*sin(u)+w*cos(u),
                              z+long*(t*up+.22*sin(t*pi))+w*.22-abs(w)*.28))
            plants.add(p,[(i,i+3,i+4,i+1) for i in range(18) if i%3!=2],rng.randrange(4))
    shade(plants.mesh('Potočnice • listy',
          [mat('List • '+str(k),rgb,.41) for k,rgb in enumerate([
          (.058,.146,.018),(.097,.255,.034),(.181,.323,.032),(.026,.109,.024)])],col))

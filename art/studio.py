"""Build a two-pup animation studio in Blender and bake the display meshes.
Run in a fresh background Blender, via tools/model.ps1.
"""
import bpy, bmesh, sys, struct, math, json, os, argparse
from pathlib import Path
from math import sin, cos, pi, sqrt, copysign, exp, atan2
from mathutils import Vector as V, Matrix, Euler

ROOT = Path(__file__).resolve().parent.parent
args = argparse.ArgumentParser()
args.add_argument('--render', action='store_true')
args.add_argument('--probe', action='store_true')
args.add_argument('--save', action='store_true')
args.add_argument('--party', action='store_true')
args.add_argument('--angle', type=float, default=0)
args.add_argument('--frame', type=int, default=1)
args.add_argument('--demo', action='store_true')
args.add_argument('--standing',action='store_true')
args.add_argument('--size', type=int, default=1180)
args = args.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
if not bpy.app.background or bpy.data.filepath:
    raise RuntimeError("Use blender --background --factory-startup with no file open.")
bpy.ops.wm.read_factory_settings(use_empty=True)
scene = bpy.context.scene
scene.name = "Dandelion • 몰티즈와 리트리버"
scene.render.fps=30
scene.unit_settings.system = 'NONE'
scene.render.film_transparent = True
scene.render.image_settings.file_format='PNG'
scene.render.image_settings.color_mode='RGBA'
scene.view_settings.view_transform='Khronos PBR Neutral'
scene.view_settings.exposure=.025
scene.render.engine='CYCLES'
scene.cycles.samples=16 if args.probe else 64
scene.cycles.use_denoising=True
scene.cycles.max_bounces=5
try:
    devices=bpy.context.preferences.addons["cycles"].preferences
    devices.compute_device_type='OPTIX'
    devices.get_devices_for_type('OPTIX')
    active=False
    for device in devices.devices:
        device.use=(device.type=='OPTIX')
        active |= device.use
    if active: scene.cycles.device='GPU'
except Exception as e: print('Using CPU',e)

def collection(title, parent=None):
    c=bpy.data.collections.new('COL_'+title)
    (parent or scene.collection).children.link(c)
    return c
def force_link(c,o):
    for t in list(o.users_collection): t.objects.unlink(o)
    c.objects.link(o)

def lin(c): return ((c+.055)/1.055)**2.4 if c>.04045 else c/12.92
def rgb(h): return tuple(lin(int(h[i:i+2],16)/255) for i in (0,2,4))
def mat(name, hex, kind=0, rough=.65, metal=0):
    m=bpy.data.materials.new('MAT_'+name)
    m['fabric']=kind
    m['srgb']=list(bytes.fromhex(hex))
    color=(*rgb(hex),1.)
    if not m.node_tree:m.use_nodes=True
    m.diffuse_color=color
    m.roughness=rough
    m.metallic=metal
    nt=m.node_tree
    bs=next(n for n in nt.nodes if n.type=='BSDF_PRINCIPLED')
    def val(n,v):
        if n in bs.inputs: bs.inputs[n].default_value=v
    val('Base Color',color)
    val('Roughness',rough)
    val('Metallic',metal)
    val('Specular IOR Level',.35 if not metal else .5)
    if kind in (1,2,7):
        # Short flocked pile with broad, soft grazing reflection.
        val('Sheen Weight',.31 if kind==1 else .17)
        val('Sheen Roughness',.66)
        val('Sheen Tint',color)
        val('Subsurface Weight',.033)
        val('Subsurface Scale',.045)
        tex=nt.nodes.new('ShaderNodeTexCoord')
        tex.location=(-790,30)
        noise=nt.nodes.new('ShaderNodeTexNoise')
        noise.location=(-560,30)
        noise.inputs['Scale'].default_value=155 if kind==1 else 114
        noise.inputs['Detail'].default_value=2.1
        noise.inputs['Roughness'].default_value=.67
        bump=nt.nodes.new('ShaderNodeBump')
        bump.location=(-260,30)
        bump.inputs['Strength'].default_value=.235 if kind==1 else .165
        bump.inputs['Distance'].default_value=.0038
        nt.links.new(tex.outputs['Object'],noise.inputs['Vector'])
        nt.links.new(noise.outputs[0],bump.inputs['Height'])
        nt.links.new(bump.outputs[0],bs.inputs['Normal'])
    return m

ivory=mat('Milk • fleece','fffaf5',1)
vanilla=mat('Marigold • velour','ffd273',2)
toast=mat('Toast • velvet','ffc96c',2)
exec((ROOT/'art'/'expressions.py').read_text(encoding='utf-8'))
pads=mat('Sakura • toe beans','ffd3aa')
padg=mat('Cinnamon • toe beans','ce8651')
coral=mat('Poppy • webbing','ec4748',7)
gold=mat('Butter • brass','ffbf43',5,.32,.47)
aqua=mat('Mint • paper','73dfdc',0,.5)
butter=mat('Cream','fff1c3',1)
cape=mat('Plum • satin','444363',7,.48)
linen=mat('Snow • seams','fffbe8',0)
ballskin=mat('Wild berry • ball','ff535d',2)
jade=mat('Lagoon • ball','35bdb2',2)
heartmat=mat('Peony • heart','ff5272',0,.38)

def clamp(x,a=0.,b=1.): return max(a,min(b,x))
def cubic(t):
    s=clamp(t)
    return s*s*(3-2*s)
def powr(a,b):return copysign(abs(a)**b,a)
def mix(a,b,t):return a*(1-t)+b*t
def blended(chain,t):
    t=clamp(t,0,len(chain)-1)
    i=min(len(chain)-2,int(t))
    return {chain[i]:1-(t-i),chain[i+1]:t-i}

# Deformation space is right-handed Z-up with the dogs looking down local -Y.
# Each entry is a rest pivot. All runtime matrices are inverse-bind corrected.
pivots={
    'Hip':(0,.52,.765),'Chest':(0,-.34,.81),'Head':(0,-.68,1.43),
    'Tail.1':(0,.86,.80),'Tail.2':(0,1.16,.92),'Tail.3':(0,1.32,1.15),
    'Hat':(0,-.615,2.052),'Pom':(0,-.56,2.59),
    'Collar':(0,-.39,.978),'Charm':(0,-.842,.765),
    'Cape':(0,.05,.88),
}
for side in (-1,1):
    suffix='L' if side<0 else 'R'
    pivots['Ear.'+suffix]=(side*.638,-.625,1.716)
    pivots['Tip.'+suffix]=(side*.817,-.63,1.62)
    for end,y in [('F',-.375),('B',.54)]:
        id=end+suffix
        pivots['Arm.'+id]=(side*.314,y,.742)
        pivots['Bend.'+id]=(side*.328,y+(.033 if end=='F' else -.044),.438)
        pivots['Paw.'+id]=(side*.33,y-(.066 if end=='F' else .025),.164)
pivots.update({'Hairpin':(-.473,-1.059,1.842),'Beret':(-.034,-.643,2.126),
    'Bow':(-.466,-1.1,1.852),'Sprout':(0,-.68,2.152),'Leaf':(.013,-.68,2.407),
    'Belt':(0,.036,.769),'Bag':(.646,.378,.69),
    'Lapel':(0,-.376,.958),'Tie':(0,-.909,.654)})
pivots={k:V(v) for k,v in pivots.items()}

def parent_bone(key):
    name=key.split('.')[0]
    if key=='Hip':return None
    if name in ('Hat','Ear','Hairpin','Beret','Bow','Sprout'): return 'Head'
    if name=='Leaf':return 'Sprout'
    if name=='Belt' or name=='Lapel':return 'Chest'
    if name=='Bag':return 'Belt'
    if name=='Tie':return 'Lapel'
    if key=='Pom':return 'Hat'
    if name=='Tip':return 'Ear.'+key[-1]
    if name=='Bend':return 'Arm.'+key[-2:]
    if name=='Paw':return 'Bend.'+key[-2:]
    if name=='Tail':return 'Hip' if key=='Tail.1' else 'Tail.'+str(int(key[-1])-1)
    if key=='Charm':return 'Collar'
    if name in ('Head','Collar','Cape') or key.startswith('Arm.F'):return 'Chest'
    return 'Hip'

def armature(label):
    arm=bpy.data.armatures.new(label+' • controls')
    rig=bpy.data.objects.new('ARM_'+label,arm)
    main.objects.link(rig)
    bpy.context.view_layer.objects.active=rig
    rig.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT')
    # Kept outside the display skeleton. The editable root carries stage
    # motion and the dog's overall size while the 36 joints stay in bind units.
    root=arm.edit_bones.new('Root')
    root.head=V((0.,0.,0.))
    root.tail=V((0.,.28,0.))
    root.use_deform=False
    for name,p in pivots.items():
        b=arm.edit_bones.new(name)
        b.head=p
        b.tail=p+V((0,0,.108))
        if name=='Head': b.tail=p+V((0,0,.448))
        if name in ('Hip','Chest'): b.tail=p+V((0,-.34,0))
        if name.startswith(('Arm.','Bend.')): b.tail=p+V((0,0,-.22))
        if name.startswith('Tail.'): b.tail=p+V((0,.135,.115))
    for name in pivots:
        p=parent_bone(name)
        arm.edit_bones[name].parent=arm.edit_bones[p] if p else root
    bpy.ops.object.mode_set(mode='OBJECT')
    rig.select_set(False)
    arm.display_type='STICK'
    rig.show_in_front=False
    for b in arm.bones:
        b.color.palette=('THEME03' if b.name.startswith(('Tip','Ear')) else
                         'THEME04' if b.name in ('Chest','Head','Hip') else 'THEME01')
    return rig

def build(name,verts,faces,m,skin,sub=1,weights=None):
    md=bpy.data.meshes.new('SM_'+prefix+'_'+name.replace(' ','_'))
    assert all(0<=ix<len(verts) for f in faces for ix in f),name
    md.from_pydata(verts,[],faces)
    md.update()
    bm=bmesh.new()
    bm.from_mesh(md)
    bmesh.ops.recalc_face_normals(bm,faces=list(bm.faces))
    bm.to_mesh(md)
    bm.free()
    ob=bpy.data.objects.new(md.name,md)
    section.objects.link(ob)
    ob.data.materials.append(m)
    ob.parent=rig
    for f in md.polygons: f.use_smooth=True
    if weights is None and isinstance(skin,str):
        ob.vertex_groups.new(name=skin).add(list(range(len(verts))),1.,'REPLACE')
    else:
        groups={}
        for i,v in enumerate(verts):
            ws=weights[i] if weights else skin(V(v))
            for k,w in ws.items():
                if w<=1.e-6:continue
                if k not in groups: groups[k]=ob.vertex_groups.new(name=k)
                groups[k].add([i],float(w),'REPLACE')
    if sub:
        mod=ob.modifiers.new('Soft edge • Catmull-Clark','SUBSURF')
        mod.levels=sub
        mod.render_levels=max(2,sub)
    mod=ob.modifiers.new('Puppet','ARMATURE')
    mod.object=rig
    return ob

def orb(name,center,r,m,skin,warp=None,n=4,sub=1,rot=None,exponent=1.0):
    """Cube-sphere patch layout avoids the pinching at a UV sphere's apex."""
    verts=[];faces=[];idx={}
    center=V(center)
    rm=Euler(rot).to_matrix() if rot else None
    def vertex(key):
        if key in idx: return idx[key]
        # Equal-angle cube projection. Unique vertices along every shared seam.
        u=V([math.tan(v/n*pi/4) for v in key]).normalized()
        p=V([powr(u[i],exponent)*r[i] for i in range(3)])
        if warp: p=V(warp(*p))
        if rm: p=rm@p
        idx[key]=len(verts)
        verts.append(center+p)
        return idx[key]
    for a in range(3):
        for s in (-1,1):
            def point(i,j):
                key=[0,0,0]
                key[a]=s*n;key[(a+1)%3]=2*i-n;key[(a+2)%3]=2*j-n
                return vertex(tuple(key))
            for i in range(n):
                for j in range(n):
                    faces.append((point(i,j),point(i+1,j),point(i+1,j+1),point(i,j+1)))
    return build(name,verts,faces,m,skin,sub)


def tube(name,centers,radii,m,skin,axis=(1,0,0),steps=12,sub=1,weights=None,cap=True,shape=1.,loop=False):
    """Continuous cross-sections along a path, with round caps and optional ring weights."""
    verts=[];faces=[];ws=[]
    centers=list(map(V,centers))
    t0=V(axis)
    def radius(r):
        return r if isinstance(r,(list,tuple)) else (r,r)
    if isinstance(radii,(float,int,tuple)):radii=[radii]*len(centers)
    assert len(radii)==len(centers),name
    rings=len(centers)
    ends=[]
    for i,(c,r) in enumerate(zip(centers,radii)):
        before=centers[(i-1)%rings] if (loop or i) else c
        after=centers[(i+1)%rings] if (loop or i+1<rings) else c
        d=(after-before).normalized()
        dx=(t0-d*t0.dot(d)).normalized()
        if dx.length<.01: dx=d.orthogonal().normalized()
        if not loop: t0=dx
        dy=d.cross(dx).normalized()
        if i in (0,rings-1): ends.append(d)
        rx,ry=radius(r)
        for j in range(steps):
            a=2*pi*j/steps
            verts.append(c+dx*rx*powr(cos(a),shape)+dy*ry*powr(sin(a),shape))
            if weights: ws.append(weights[i])
            if i or loop:
                b=(i-1)%rings*steps
                ix=i*steps
                k=(j+1)%steps
                faces.append((b+j,b+k,ix+k,ix+j))
    if not loop and cap:
        for i,d,sign in [(0,ends[0],-1),(rings-1,ends[1],1)]:
            pole=len(verts)
            verts.append(centers[i]+d*min(radius(radii[i]))*.27*sign)
            if weights:ws.append(weights[i])
            for j in range(steps):
                faces.append((pole,i*steps+j,i*steps+(j+1)%steps))
    return build(name,verts,faces,m,skin,sub,ws if weights else None)

def loop_ring(name,center,radii,normal,bevel,m,skin,n=28):
    center=V(center)
    rot=V((0,0,1)).rotation_difference(V(normal).normalized())
    points=[center+rot@V((radii[0]*cos(2*pi*i/n),radii[1]*sin(2*pi*i/n),0)) for i in range(n)]
    return tube(name,points,bevel,m,skin,axis=rot@V((0,0,1)),steps=8,loop=True)

def stroke(name,points,r,m,skin,round_ends=True,sub=1):
    points=list(map(V,points))
    if round_ends:
        hd=(points[0]-points[1]).normalized()
        tl=(points[-1]-points[-2]).normalized()
        points=[points[0]+hd*r*.94,points[0]+hd*r*.66]+points+[points[-1]+tl*r*.66,points[-1]+tl*r*.94]
        rs=[r*.38,r*.79]+[r]*(len(points)-4)+[r*.79,r*.38]
    else:rs=[r]*len(points)
    return tube(name,points,rs,m,skin,(0,1,0),steps=8,sub=sub)
def bezier(a,b,c,d,steps=10):
    a,b,c,d=map(V,(a,b,c,d))
    ts=[i/steps for i in range(steps+1)]
    return [a*((1-t)**3)+b*(3*(1-t)**2*t)+c*(3*(1-t)*t**2)+d*(t**3) for t in ts]

def face():
    global section
    section=collection('01 • Face | 얼굴',main)
    H=pivots['Head']
    def cheeks(x,y,z):
        # Full cheeks, a soft bridge, round chin and a lightly flattened front.
        # A continuous curvature profile: broader below the eyes, round at the crown.
        w=1.-.117*z+.049*exp(-((z+.293)/.251)**2)
        x*=w
        if y<0:
            y-=.032*exp(-((z+.178)/.314)**2-(x/.43)**2)*(-y/.69)
        z+=.069*(max(0,-z/.704))**3
        return x,y,z
    skull=orb('Cheeks',H,(.795 if retriever else .763,.682,.736 if retriever else .759),
               fur,'Head',cheeks,26,1,exponent=.947)
    print_face(skull,fur,retriever)
    section=collection('02 • Ears | 귀',main)
    for s in (-1,1):
        side='L' if s<0 else 'R'
        def ear_skin(p):
            t=cubic((1.782-p.z)/.347 if retriever else (p.z-1.735)/.32)
            return blended(['Ear.'+side,'Tip.'+side],t*.91)
        if retriever:
            # Pendulous teardrop flaps tucked just behind the temples.
            def drop(x,y,z):
                return x*(1-.22*z)+s*(.011-.84*z*z), y+.067*z-.24*z*z, z
            orb('Butter ear '+side,(s*.767,-.645,1.699),(.217,.231,.373),toast,ear_skin,
                drop,14,1,(.12,-s*.847,0),exponent=.943)
        else:
            def puff(x,y,z):return x*(1+.417*z),y*(1+.139*z),z
            orb('Cotton ear '+side,(s*.689,-.622,1.885),(.258,.238,.338),ivory,ear_skin,puff,14,1,
                (.043,s*.641,0),exponent=.928)


def anatomy():
    global section
    section=collection('03 • Body & feet | 몸·발',main)
    def spine(p):
        t=cubic((p.y+.325)/.857)
        return {'Hip':t,'Chest':1-t}
    def shape(x,y,z):
        x*=1.-.065*exp(-((y+.001)/.33)**2)+.044*y
        z+=-.032*y+.032*exp(-((y+.405)/.30)**2)
        return x,y,z
    orb('Barrel',(0,.104,.756),(.573,.891,.531),fur,spine,shape,13,1,exponent=.854)
    # Necks remain down inside the large fluffy heads during rotation.
    orb('Neck',(0,-.407,.968),(.458,.438,.414),fur,'Chest',n=7,sub=1)
    for s in (-1,1):
        side='L' if s<0 else 'R'
        for end,y in [('F',-.375),('B',.54)]:
            front=end=='F';key=end+side
            origin=pivots['Arm.'+key]
            pad=pivots['Paw.'+key]
            def leg(p):
                t=clamp((origin.z-p.z)/.578)
                # Quadratic envelope keeps the fold soft through the ankle.
                return {'Arm.'+key:(1-t)**2,'Bend.'+key:2*t*(1-t),'Paw.'+key:t*t}
            # Plush leg, tapered ankle and slightly longer toes form a single surface.
            mult=1. if front else 1.12
            rows=[(.978,.065,.071),(.916,.166,.155),(.765,.216,.226),(.562,.214,.221),(.386,.194,.196),(.268,.201,.217),(.187,.214,.25),(.093,.192,.225),(.043,.164,.173),(.017,.124,.121),(.012,.05,.042)]
            def ctr(z):
                t=cubic((origin.z-z)/.578)
                return (mix(origin.x,pad.x,t),mix(origin.y,pad.y,t)+(.016 if front else -.028)*sin(t*pi)-.037*cubic((.335-z)/.16),z)
            centers=[ctr(z) for z,_,_ in rows]
            tube('Mittens '+key,centers,[(a*mult,b*mult) for _,a,b in rows],
                 fur,leg,steps=16,sub=1,shape=.90)
            # Pads are inset flush into the underside. They're visible when rolling over.
            pm=padg if retriever else pads
            def bean(xx,yy,z,w,h,d,name,angle=0):
                def sole(x,y,z):
                    return x*(1+.99*y),y+.012*exp(-(x/.034)**2)*cubic(y/h),z
                orb(name+' '+key,(pad.x+xx*mult,pad.y-.037+yy*mult,z),
                    (w*mult,h*mult,d),pm,'Paw.'+key,sole if name=='Sole' else None,
                    n=8 if name=='Sole' else 4,sub=0,rot=(0,0,angle),exponent=.822 if name=='Sole' else .935)
            bean(0,.046,.021,.106,.081,.023,'Sole')
            for i in (-1,0,1):
                bean(i*.094,-.105+.030*abs(i),.023,.033,.048,.023,'Toe'+str(i),.17*i)

    section=collection('04 • Tail | 꼬리',main)
    path=([(0,.782,.783,.093),(0,.939,.802,.147),(0,1.105,.853,.164),
           (0,1.248,.938,.153),(0,1.379,1.060,.118),(0,1.432,1.222,.076),(0,1.445,1.281,.036),(0,1.447,1.31,.012)]
          if retriever else [(0,.802,.804,.082),(0,.994,.87,.144),(0,1.148,.977,.197),
             (0,1.236,1.12,.21),(0,1.18,1.26,.182),(0,1.066,1.37,.146),(0,.919,1.386,.088),(0,.862,1.365,.038)])
    tube('Wag',[(x,y,z) for x,y,z,_ in path],[r for *_,r in path],fur,None,
         steps=14,sub=2,weights=[blended(['Tail.1','Tail.2','Tail.3'],v) for v in (0,.14,.70,1.13,1.44,1.74,1.94,2.)])
    if retriever:
        section=collection('05 • Collar | 목걸이',main)
        # Broad red band shaped to the neck and small warm metal bell.
        normal=V((0,-.51,.875)).normalized()
        center=V((0,-.376,.958))
        loop_ring('Collar',center,(.493,.509),normal,(.060,.036),coral,'Collar',40)
        loop_ring('Brass ring',(0,-.841,.698),(.048,.060),(0,-1,0),.014,gold,'Charm',18)
        orb('Bell',(0,-.827,.626),(.092,.053,.092),gold,'Charm',n=6)
        orb('Enamel heart',(0,-.874,.624),(.044,.012,.041),coral,'Charm',n=4)

def party():
    global section
    section=collection('06 • Party | 고깔모자',main)
    C=pivots['Hat']
    rings=[(-.061,.250),(-.048,.277),(-.013,.276),(.018,.259),(.448,.059),(.514,.027)]
    tube('Party hat',[C+V((0,z*.09,z)) for z,_ in rings],[r for _,r in rings],aqua,'Hat',steps=24,sub=1)
    loop_ring('Piping',C+V((0,-.001,-.015)),(.271,.271),(0,0,1),.014,butter,'Hat')
    orb('Pompom',pivots['Pom'],(.142,.142,.142),butter,'Pom',lambda x,y,z:(x*(1+.035*sin(60*y+10*z)),y,z),n=7)
    # Paper stars on the cone.
    for i,theta in enumerate((-1.49,-.84,0,.85,1.49)):
        z=.139 if i%2==0 else .257
        r=.272-.466*z
        orb('Confetti '+str(i),C+V((r*sin(theta),-r*cos(theta)+.09*z,z)),(.031,.015,.031),butter,'Hat',n=3)
    # A short scalloped shoulder cape, cut clear of the swinging tail.
    verts=[]; faces=[]
    count=28
    for j in range(9):
        u=j/8
        for i in range(count+1):
            a=pi*i/count
            es=sin(a)
            rad=.515+u*.157
            x=rad*cos(a)
            y=-.318+u*(.70+.28*es)
            z=.859+.459*es-.105*(1-es)*u+.055*(1-u)+.03*sin(a*7.+.3)*u
            if j==8:y+=.051*cos(8*a)
            verts.append((x,y,z))
            if i*j:
                t=j*(count+1)+i
                faces.append((t-count-2,t-count-1,t,t-1))
    co=build('Cape',verts,faces,cape,'Cape',1)
    solid=co.modifiers.new('Velvet thickness','SOLIDIFY')
    solid.thickness=.032
    solid.offset=0.
    co.modifiers.move(2,1)
    stroke('Hem',verts[-(count+1):],.018,gold,'Cape')


def toy_objects():
    global section
    section=main
    orb('Ball',(0,0,0),(.259,.259,.259),ballskin,'Hip',n=8)
    for s in (-1,1):
        pts=[]
        for i in range(48):
            a=pi*i/24
            t=s*(.589+.341*sin(2*a))
            pts.append((.255*cos(a)*cos(t),.255*sin(a)*cos(t),.255*sin(t)))
        tube('Tennis seam',pts,.014,linen,'Hip',(0,0,1),steps=6,loop=True)
def heart_object():
    global section
    section=main
    vertices=[];faces=[]
    n=40
    for i in range(15):
        v=pi*(i-7)/15
        for j in range(n):
            t=j*2*pi/n
            x=sin(t)**3
            z=(13*cos(t)-5*cos(2*t)-2*cos(3*t)-cos(4*t)+1.5)/16.
            vertices.append((cos(v)*x,.41*sin(v),cos(v)*z))
            if i:
                h=(j+1)%n;b=(i-1)*n
                faces.append((b+j,b+h,b+n+h,b+n+j))
    for m in (0,14):
        faces.append(tuple(range(n*m,n*m+n)))
    build('Heart',vertices,faces,heartmat,'Hip')

def export_mesh(rig,stream):
    bpy.context.view_layer.update()
    g=bpy.context.evaluated_depsgraph_get()
    verts=bytearray()
    indices=[]
    audit=[]
    for ob in sorted(rig.children,key=lambda o:o.name):
        if ob.type!='MESH':continue
        ev=ob.evaluated_get(g)
        mesh=ev.to_mesh(preserve_all_data_layers=True,depsgraph=g)
        try:
            mesh.calc_loop_triangles()
            audit.append(audit_mesh(ob,mesh,rig.name))
            offset=len(verts)//36
            material=ob.data.materials[0]
            rgba=(*material["srgb"],material["fabric"])
            slots={a.index:list(pivots).index(a.name) for a in ob.vertex_groups}
            for v in mesh.vertices:
                pairs=sorted([(z.weight,slots[z.group]) for z in v.groups if z.weight>.00001],reverse=True)[:4]
                assert pairs,ob.name
                while len(pairs)<4:pairs.append((0.,0))
                weights=[round(a[0]*255/sum(b[0] for b in pairs)) for a in pairs]
                weights[0]+=255-sum(weights)
                verts.extend(struct.pack('<6f12B',*v.co,*v.normal,*rgba,*(a[1] for a in pairs),*weights))
            for tri in mesh.loop_triangles:
                indices.extend([offset+k for k in tri.vertices])
        finally:
            ev.to_mesh_clear()
    stream.write(struct.pack('<II',len(verts)//36,len(indices)))
    stream.write(verts)
    stream.write(struct.pack('<%dI'%len(indices),*indices))
    return audit

exec((ROOT/'art'/'audit.py').read_text(encoding='utf-8'))
rigs=[]
def create_dogs():
    global prefix,main,retriever,rig,fur,section
    for retriever,prefix in enumerate(['M','R','Ball','Heart']):
        label=['Maltese • 몰티즈','Retriever • 리트리버','Tennis ball','Heart'][retriever]
        main=collection(label)
        rig=armature(label)
        if retriever<2:
            fur=vanilla if retriever else ivory
            face()
            anatomy()
            party()
        elif retriever==2: toy_objects()
        else:heart_object()
        rigs.append(rig)
create_dogs()
exec((ROOT/'art'/'wardrobe.py').read_text(encoding='utf-8'))
exec((ROOT/'art'/'upright.py').read_text(encoding='utf-8'))
exec((ROOT/'art'/'food.py').read_text(encoding='utf-8'))
full=export_pack(ROOT/'build'/'hero.mesh',rigs,False)
low=export_pack(ROOT/'assets'/'pups.mesh',rigs,True)
(ROOT/'build'/'topology.json').write_text(json.dumps({'original':full,'desktop':low},ensure_ascii=False,indent=2),encoding='utf-8')
if args.save or args.demo:
    exec((ROOT/'art'/'unfold.py').read_text(encoding='utf-8'))
for rig in rigs[2:]:
    rig.users_collection[0].hide_render=True
    rig.users_collection[0].hide_viewport=True

def pose(rig,matrices):
    # Construct local TRS from inverse-bind corrected transforms using the true bone hierarchy.
    desired={}
    for b in rig.data.bones:
        desired[b.name]=matrices.get(b.name,Matrix.Identity(4))@b.matrix_local
    for b in rig.pose.bones:
        base=b.bone.matrix_local
        if b.parent:
            base=desired[b.parent.name]@b.parent.bone.matrix_local.inverted()@base
        b.matrix_basis=base.inverted_safe()@desired[b.name]

def about(p,mat):
    return Matrix.Translation(p)@mat@Matrix.Translation(-p)
for i,rig in enumerate(rigs[:2]):
    rig.location=(1.19 if i else -1.19,0.,0.)
    rig.rotation_euler.z=(1 if not i else -1)*.32
    mats={}
    for b in rig.pose.bones:
        k=b.name
        if k in ('Hat','Pom','Cape') and not args.party:
            mats[k]=about(pivots[k],Matrix.Scale(.0001,4))
        elif k in ('Head','Ear.L','Tip.L','Ear.R','Tip.R','Hat','Pom'):
            mats[k]=about(pivots['Head'],Euler((-.145,-.085 if i else .105,-.12 if not i else .22)).to_matrix().to_4x4())
    pose(rig,mats)

exec((ROOT/'art'/'fleece.py').read_text(encoding='utf-8'))
studio=collection('STUDIO • light & camera')
world=bpy.data.worlds.new('Paper')
if not world.node_tree:world.use_nodes=True
scene.world=world
background=next(n for n in world.node_tree.nodes if n.type=='BACKGROUND')
background.inputs['Color'].default_value=(.93,.94,1,1)
background.inputs['Strength'].default_value=.425
def look(obj,target):
    obj.rotation_euler=(V(target)-obj.location).to_track_quat('-Z','Y').to_euler()
def box(name,where,power,size,color):
    data=bpy.data.lights.new(name,'AREA')
    data.energy=power;data.shape='DISK';data.size=size;data.color=color
    light=bpy.data.objects.new('LGT_'+name,data)
    studio.objects.link(light)
    light.location=where
    look(light,(0,0,1))
    light.hide_set(True)
box('Large softbox',(-3.5,-4.6,6.8),425,5.1,(1,.936,.866))
box('Cool bounce',(4.1,-2.9,3.5),205,4.8,(.78,.88,1.))
box('Warm rim',(2.3,3.8,4.7),574,3.5,(1,.82,.63))
box('Skylight',(-4.,1.8,3.7),175,3.1,(.87,.94,1.))
cam=bpy.data.objects.new('CAM_Portrait',bpy.data.cameras.new('Portrait'))
studio.objects.link(cam)
scene.camera=cam
cam.data.type='ORTHO'
cam.data.ortho_scale=5.43
cam.location=(11*sin(args.angle),-11*cos(args.angle),3.08)
look(cam,(0,0,1.31 if args.party else 1.07))
scene.render.resolution_x=args.size
scene.render.resolution_y=int(args.size*(.64 if args.party else .54))
scene.render.resolution_percentage=100
cam.hide_set(True)
if args.demo:
    exec((ROOT/'art'/'showcase.py').read_text(encoding='utf-8'))
scene.frame_set(args.frame)
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        space=area.spaces.active
        space.region_3d.view_distance=6.6
        space.region_3d.view_location=(0.,0.,1.13)
        space.region_3d.view_rotation=Euler((pi/2-.22,0,.19)).to_quaternion()
        space.region_3d.view_perspective='ORTHO'
        space.shading.type='MATERIAL'
        space.shading.color_type='MATERIAL'
        space.shading.light='STUDIO'
        space.shading.show_cavity=True
        space.shading.cavity_type='WORLD'
        space.shading.show_shadows=True
        space.overlay.show_floor=False
        space.overlay.show_axis_x=False
        space.overlay.show_axis_y=False
        space.overlay.show_extras=False
        space.overlay.show_bones=False
        space.overlay.show_relationship_lines=False
bpy.context.view_layer.objects.active=rigs[13 if args.standing else 0]
bpy.context.preferences.filepaths.save_version=0
bpy.context.preferences.filepaths.file_preview_type='NONE'
# Keep a local file-browser folder and the .blend path out of shared files.
for work_scene in bpy.data.scenes:
    work_scene.render.use_stamp_filename=False
for screen in bpy.data.screens:
    for area in screen.areas:
        for space in area.spaces:
            if space.type=='FILE_BROWSER' and space.params:
                # Blender stores a fixed-size field. Clear bytes left by longer paths.
                space.params.directory=b' ' * min(1023, len(space.params.directory))
                space.params.directory=b'//'
if args.save:
    bpy.ops.wm.save_as_mainfile(filepath=str(ROOT/'art'/'Maltese-Retriever.blend'),compress=True)
if args.render or args.probe:
    scene.render.filepath=str(ROOT/('build' if args.probe else 'preview')/('upright.png' if args.standing else 'party.png' if args.party else 'portrait.png'))
    bpy.ops.render.render(write_still=True)


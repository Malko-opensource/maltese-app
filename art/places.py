"""Build the six little stage sets and their loose props in a clean Blender process.

blender -b --factory-startup --disable-autoexec -P art/places.py -- --save
Distances use the same dog-space units and viewing angle as src/graphics.hpp.
"""
import argparse
import math
from math import pi, sin, cos, tau, sqrt
from pathlib import Path
import random
import sys

import bpy
import bmesh
from mathutils import Vector

if not bpy.app.background or bpy.data.filepath:
    raise RuntimeError('Start a fresh background process with --factory-startup.')
root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--save', action='store_true')
parser.add_argument('--samples', type=int, default=48)
parser.add_argument('--width', type=int, default=1500)
parser.add_argument('--output', default='assets/places')
parser.add_argument('--only', nargs='+')
args = parser.parse_args(sys.argv[sys.argv.index('--')+1:] if '--' in sys.argv else [])
dest = root / args.output
dest.mkdir(parents=True, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
prefs = bpy.context.preferences.addons['cycles'].preferences
device = 'CPU'
try:
    prefs.compute_device_type = 'OPTIX'
    prefs.get_devices_for_type('OPTIX')
    for d in prefs.devices:
        d.use = d.type == 'OPTIX'
        if d.use:
            device = 'GPU'
except (TypeError, RuntimeError):
    pass

C, S = .98642, .16424
rng = random.Random(772)
geometry = {}
materials = {}
cream = 'ffefcf'
white = 'fffbf6'
ink = '482639'
yellow = 'ffb835'
blush = 'fa7f79'
rose = 'ec4862'
jade = '29988b'
green = '69b672'

def linear(code):
    rgb = (int(code[i:i+2], 16)/255 for i in (0, 2, 4))
    return tuple(v/12.92 if v < .04045 else ((v+.055)/1.055)**2.4 for v in rgb)

def mat(code):
    if code not in materials:
        color = linear(code[:6])
        emission = float(code[7:]) if len(code)>6 else 0
        m = bpy.data.materials.new(code)
        if not m.node_tree:
            m.use_nodes = True
        m.diffuse_color = (*color,1)
        bs = m.node_tree.nodes.get('Principled BSDF').inputs
        bs['Base Color'].default_value = (*color,1)
        bs['Roughness'].default_value = .73
        bs['Specular IOR Level'].default_value = .24
        bs['Emission Color'].default_value = (*color,1)
        bs['Emission Strength'].default_value = emission
        materials[code] = m
    return materials[code]

def obj(name, data, pos, color=None, rot=(0,0,0), scale=(1,1,1)):
    ob = bpy.data.objects.new(name, data)
    collection.objects.link(ob)
    ob.location, ob.rotation_euler, ob.scale = pos, rot, scale
    if color:
        if not len(data.materials):
            data.materials.append(mat(color))
        ob.material_slots[0].link = 'OBJECT'
        ob.material_slots[0].material = mat(color)
    return ob

def mesh(name, vertices, faces, smooth=True):
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    if smooth:
        for f in data.polygons:
            f.use_smooth = True
    return data

def group(name):
    global collection
    collection = bpy.data.collections.new(name)
    scene.collection.children.link(collection)

def ball(pos, size, color, rot=0, name='Puff'):
    if 'round' not in geometry:
        data = bpy.data.meshes.new('Smooth orb')
        bm = bmesh.new()
        bmesh.ops.create_uvsphere(bm,u_segments=32,v_segments=20,radius=1)
        bm.to_mesh(data)
        bm.free()
        for p in data.polygons:
            p.use_smooth = True
        geometry['round'] = data
    return obj(name,geometry['round'],pos,color,(0,rot,0),
               size if isinstance(size,tuple) else (size,)*3)

def box(pos, size, r, color, rot=0, name='Rounded block'):
    if size not in geometry:
        bm = bmesh.new()
        bmesh.ops.create_cube(bm,size=1)
        bmesh.ops.scale(bm,vec=size,verts=list(bm.verts))
        data = bpy.data.meshes.new('Block')
        bm.to_mesh(data)
        bm.free()
        for p in data.polygons:
            p.use_smooth = True
        geometry[size] = data
    ob = obj(name,geometry[size],pos,color,(0,rot,0))
    bevel = ob.modifiers.new('Rolled edges','BEVEL')
    bevel.width = min(r,min(size)*.49)
    bevel.segments = 6
    normal = ob.modifiers.new('Broad highlights','WEIGHTED_NORMAL')
    normal.keep_sharp = True
    return ob

def pipe(points, r, color, loop=False, name='Piping', smooth=True):
    data=bpy.data.curves.new(name,'CURVE')
    data.dimensions='3D'
    data.bevel_depth=r
    data.bevel_resolution=3
    data.resolution_u=10
    data.use_fill_caps=True
    line=data.splines.new('BEZIER' if smooth else 'POLY')
    if smooth:
        line.bezier_points.add(len(points)-1)
        for p,co in zip(line.bezier_points,points):
            p.co=co
            p.handle_left_type=p.handle_right_type='AUTO'
    else:
        line.points.add(len(points)-1)
        for p,co in zip(line.points,points):
            p.co=(*co,1)
    line.use_cyclic_u=loop
    return obj(name,data,(0,0,0),color)

def trim(x,y,z,w,h,r,b,color):
    pts=[]
    for i,(a,c) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for j in range(10):
            t=(i+j/9)*pi/2
            pts.append((x+a*(w/2-r)+r*cos(t),y,z+c*(h/2-r)+r*sin(t)))
    pipe(pts,b,color,True,'Rounded trim',False)

def profile(pos, rows, color, name='Turned wood'):
    n=48
    key=('loft',tuple(rows))
    if key not in geometry:
        pts=[(rad*cos(tau*i/n),rad*sin(tau*i/n),z) for z,rad in rows for i in range(n)]
        faces=[(j*n+i,j*n+(i+1)%n,(j+1)*n+(i+1)%n,(j+1)*n+i)
               for i in range(n) for j in range(len(rows)-1)]
        faces.extend([tuple(reversed(range(n))),tuple(range(len(pts)-n,len(pts)))])
        geometry[key]=mesh(name,pts,faces)
    return obj(name,geometry[key],pos,color)

def light(pos, power, size, code='fff0d8', target=(0,0,.6)):
    lamp=bpy.data.lights.new('Softbox','AREA' if size>0 else 'POINT')
    lamp.energy, lamp.color=power,linear(code)
    if size>0:
        lamp.shape='DISK'
        lamp.size=size
    else:
        lamp.shadow_soft_size=-size
    ob=obj('Soft light',lamp,pos)
    if size>0:
        ob.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()

def setup(name,num):
    global scene
    scene=bpy.context.scene if not jobs else bpy.data.scenes.new(name)
    scene.name=f'{num+1:02} · {name.capitalize()}'
    bpy.context.window.scene=scene
    group(name+' · light')
    s=scene
    s.render.engine='CYCLES'
    s.cycles.samples=args.samples
    s.cycles.device=device
    s.cycles.use_denoising=True
    s.cycles.max_bounces=5
    s.cycles.sample_clamp_indirect=2
    s.render.film_transparent=True
    s.render.resolution_percentage=100
    s.render.image_settings.file_format='PNG'
    s.render.image_settings.color_mode='RGBA'
    s.render.image_settings.color_depth='8'
    s.render.use_stamp=False
    for k in dir(s.render):
        if k.startswith('use_stamp_'):
            setattr(s.render,k,False)
    s.view_settings.view_transform='Khronos PBR Neutral'
    s.view_settings.look='None'
    world=bpy.data.worlds.new(name+' · fill')
    if not world.node_tree:
        world.use_nodes=True
    bg=world.node_tree.nodes.get('Background').inputs
    night=name in ('stars','cinema')
    bg[0].default_value=(*linear('bfbde4' if night else 'fffbff'),1)
    bg[1].default_value=.38 if night else .62
    s.world=world
    atlas=name in ('pieces','toys')
    cam=bpy.data.cameras.new('Desktop orthographic')
    cam.type='ORTHO'
    cam.ortho_scale=8 if atlas else 7.5
    s.render.resolution_x=args.width
    s.render.resolution_y=round(args.width*(.25 if name=='toys' else .75 if atlas else .6))
    s.camera=obj('Eye level',cam,(0,-16 if atlas else -C*16,0 if atlas else S*16+1.7/C))
    s.camera.rotation_euler=(pi/2 if atlas else math.acos(S),0,0)
    factor=.48 if night else 1
    light((-3,-4,7),420*factor,5,'ffe9e0' if night else 'fff1de')
    light((4,-2,3.5),180*factor,4,'cfddff')
    light((1,2.8,5),250*factor,3.5,'ffe4d0')
    s.render.filepath='//../assets/places/'+name+'.png'
    return s

def puff_cloud(x,y,z,s,color=white):
    for a,c,r,u in ((-.52,-.11,.46,.29),(-.14,.08,.49,.46),(.32,.016,.39,.33),(.68,-.12,.33,.23),(0,-.2,.73,.19)):
        ball((x+s*a,y,z+s*c),(r*s,.36*s,u*s),color,name='Cloud')

def petal_cluster(x,y,z,r,color,n=5,name='Daisy'):
    for i in range(n):
        a=tau*i/n
        ball((x+sin(a)*r*.59,y,z+cos(a)*r*.59),(.37*r,.26*r,.52*r),color,a,name)
    ball((x,y-.23*r,z),(.34*r,.21*r,.34*r),yellow,name='Pollen')

def stem(x,y,z,s,c):
    pipe([(x,y,z),(x-.06*s,y,z+.29*s),(x+.05*s,y,z+.67*s)],.022*s,'4b9256')
    for a in (-1,1):
        ball((x+.125*a*s,y,z+.26*s+.027*a),(.085*s,.042*s,.202*s),'8cce6e',.87*a,'Leaf')
    petal_cluster(x+.05*s,y-.019,z+.66*s,.204*s,c)

def garden():
    group('Orchard · turf and path')
    ball((0,.01,-.13),(3.46,1.93,.172),'99cc6e',name='Spring lawn')
    ball((-.1,.45,-.07),(3.54,1.51,.164),'afd779',name='Clover lawn')
    for x in (-2.7,2.72):
        for a in range(5):
            ball((x+(a-2)*.285,.74,.15+rng.random()*.15),
                 (.385,.46,.31+rng.random()*.31),rng.choice(['8dc561','6db863','79c772']),name='Hedge')
    group('Orchard · picket fence')
    for sign in (-1,1):
        for j in range(6):
            x=sign*(.52+j*.402)
            box((x,1.15,.61),(.32,.136,1.27+sin(j)*.07),.068,cream,.029*sin(j),'Picket')
            ball((x,1.15,1.21+.035*sin(j)),(.159,.066,.155),cream,name='Picket cap')
        for h in (.32,.896):
            box((1.56*sign,1.261,h),(2.83,.12,.14),.04,'e7b077')
    group('Orchard · old cherry tree')
    pipe([(-2.95,1.35,0),(-2.987,1.32,1.3),(-2.66,1.28,2.49)],.138,'995a47')
    for pts in [[(-2.95,1.36,1.12),(-2.36,1.34,1.71),(-1.74,1.34,2.28)],
                [(-2.79,1.33,1.62),(-3.18,1.31,1.96),(-3.24,1.3,2.23)]]:
        pipe(pts,.081,'a36750')
    clouds=[(-3.04,2.16,.628),(-2.94,2.63,.575),(-2.41,2.91,.653),
            (-1.85,2.71,.644),(-1.359,2.37,.446),(-1.91,2.15,.528),(-2.49,2.37,.65)]
    for k,(x,z,r) in enumerate(clouds):
        ball((x,1.41-.075*k,z),(r,r*.87,r*.893),['ff9aaa','ffbcc3','ffd1ce','ffb8cb','ffaaba','fa93ad','ffb2be'][k],name='Blossom canopy')
    for i,(x,z,s) in enumerate([(-3.35,2.46,.132),(-2.18,2.33,.163),(-1.59,2.75,.133),
                               (-2.67,2.85,.189),(-1.23,2.34,.14),(-3.04,2.15,.157)]):
        petal_cluster(x,.304,z,s,'fff0db' if i%2 else 'ff698e')
    group('Orchard · tulips and clover')
    for i,(x,y,s) in enumerate([(-3.21,0,.94),(-2.87,-.18,.692),(-2.97,-.68,.502),
                               (2.81,-.377,1.076),(3.22,-.08,1.32),(3.086,-.73,.72),(2.52,-.82,.527)]):
        stem(x,y,.006,s,[white,'ff7390','ffdd78'][i%3])
    for i in range(21):
        x=rng.uniform(-2.84,2.84)
        r=rng.uniform(.042,.099)
        ball((x,-1.36+.062*x*x,.01),(r,.054,.014),rng.choice([white,'ffa6c3','fff2ad']),name='Fallen blossom')
    puff_cloud(2.21,1.91,2.717,.744,'fffbf2')
    puff_cloud(3.02,1.78,2.04,.412,'fff5eb')

def rain():
    group('Shower · puddles and reeds')
    ball((0,0,-.127),(3.442,1.89,.154),'75c5d8',name='Pool')
    ball((0,0,-.107),(3.226,1.742,.15),'9bdfeb',name='Water')
    for sign in (-1,1):
        for x,y,s in ((2.92,.473,1.05),(3.21,-.021,.712),(2.72,-.391,.52)):
            a=x*sign
            ball((a,y,.037),(.41*s,.421*s,.066*s),'54b091',name='Lily pad')
            pipe([(a,y,0),(a+.036,y,.46*s),(a+.12*sign,y,.92*s)],.023,'48886d')
            ball((a+.1*sign,y,.931*s),(.404*s,.328*s,.067*s),'64c68a',sign*.28,'Lotus leaf')
        for j in range(4):
            a=sign*(2.77+.184*j)
            ball((a,.75,.52),(.125,.109,.823-.157*j),'469b89',.22*sign,'Rush')
    group('Shower · hydrangeas')
    for x,y,z in ((2.824,.576,.65),(-3.062,.612,.787)):
        for j in range(10):
            a=j*2.4
            r=.36*sqrt(j/9)
            petal_cluster(x+r*cos(a),y+.024*j,z+r*sin(a),.171,['8584dc','b59bef','85aff2','ffc4e9'][j%4],4)
    group('Shower · little ducks')
    for i,(x,y,s) in enumerate([(-3.02,-.742,.93),(3.06,-.587,.668)]):
        ball((x,y,.22*s),(.318*s,.245*s,.2*s),yellow,name='Duckling')
        a=1 if not i else -1
        ball((x-.245*s*a,y,.283*s),(.135*s,.099*s,.084*s),yellow,.58*a)
        ball((x+.068*s*a,y,.474*s),.223*s,'ffcf47')
        ball((x+.184*s*a,y-.198*s,.432*s),(.104*s,.08*s,.054*s),'f67432')
        ball((x+.073*s*a,y-.217*s,.504*s),.025*s,ink)
        ball((x-.072*s*a,y-.228*s,.237*s),(.135*s,.061*s,.093*s),'ffac29',.13*a)
    for x,y in [(-1.651,-1.33),(.067,-1.577),(1.924,-1.211)]:
        ball((x,y,.004),(.291,.084,.022),'d1f4fc',name='Reflection')
    group('Shower · passing clouds')
    puff_cloud(-2.24,1.608,2.914,1.006,'adc3e4')
    puff_cloud(2.61,1.44,2.56,.936,'b8ceeb')
    puff_cloud(2.89,1.81,3.113,.57,'cedff3')

def pine(x,y,h):
    pine_colors=('306577','378384','47a396')
    profile((x,y,0),[(0,h*.043),(.4*h,h*.039)],'915542','Trunk')
    for i in range(3):
        z=h*(.164+.227*i)
        r=h*(.225-.036*i)
        for j in range(2):
            a=r*(1-.085*j)
            b=h*(.377-.053*j)
            rows=[(0,a*.87),(.026*h,a),(.048*h,a*.98),(.57*b,a*.57),(.94*b,a*.22),(b,a*.104),(b+.012*h,a*.012)]
            profile((x,y,z+h*.058*j),rows,pine_colors[i] if not j else 'e8f8ff','Snow pine')
            if j:
                for k in range(7):
                    t=tau*k/7+.42*i
                    ball((x+a*.76*cos(t),y+a*.76*sin(t),z+h*(.073+.008*sin(k*7))),
                         (a*.27,a*.269,h*.038),'e8f8ff',name='Snow cap')

def snow():
    group('Snow · first flakes')
    ball((0,0,-.123),(3.524,1.882,.168),'cae9f6',name='Ice')
    ball((0,.08,-.067),(3.5,1.762,.138),'effaff',name='Fresh snow')
    for i in range(13):
        x=i*.518-3.1
        ball((x,1.21,.146),(.546,.51,.28+.061*cos(x*4)),'d4eafe',name='Snow bank')
    for x,y,h in ((-2.946,1,3.165),(-2.19,1.306,2.23),(2.942,1.277,2.354)):
        pine(x,y,h)
    group('Snow · lantern')
    for x in [-3.011,3.086]:
        for i in [-.26,.07,.31]:
            ball((x+i,-.1-i,.042),(.287,.324,.16+.091*cos(i*7)),'f5fcff',name='Snow drift')
    x,y=3.007,-.438
    ball((x,y,.014),(.424,.405,.13),'f4faff',name='Snow under lantern')
    box((x,y,.422),(.424,.372,.545),.071,'ffbf4d:1.35')
    for a in (-1,1):
        box((x+a*.202,y-.178,.432),(.051,.065,.612),.021,'803c45')
    for z in (.159,.73):
        box((x,y,z),(.58,.542,.14),.07,'a54048')
    ball((x,y,.831),(.32,.33,.12),'e4eeff')
    pipe([(x-.144,y,.823),(x,y,1.122),(x+.144,y,.823)],.026,'70383c')
    light((x-.212,y-.252,.442),8,-.22,'ffa544')
    for x in (-3.135,-2.87):
        pipe([(x,0,.042),(x-.077,0,.579),(x+.04,0,.93)],.022,'874f34')
        for i in range(3):
            ball((x+.085*cos(tau*i/3),-.02,.911+.09*sin(tau*i/3)),.084,'e33750')
    for j in range(7):
        x=rng.uniform(-2.43,2.46)
        ball((x,-1.326+.083*x*x,.029),(.059,.055,.041),'ffffff')


def star(x,y,z,r,color,angle=0):
    pts=[]
    for i in range(10):
        a=angle+tau*i/10
        rad=r*(.535 if i%2 else 1)
        pts.append((x+sin(a)*rad,y,z+cos(a)*rad))
    # A plump, bevelled star. Subdivide the crown but keep its five points.
    pts.extend([(x,y-.32*r,z),(x,y+.32*r,z)])
    faces=[]
    for j in range(10):
        faces.extend([(j,(j+1)%10,10),((j+1)%10,j,11)])
    ob=obj('Starlight',mesh('Puffy star',pts,faces),(0,0,0),color)
    bevel=ob.modifiers.new('Soft points','BEVEL')
    bevel.width=r*.088
    bevel.segments=4
    return ob

def cinema():
    group('Movie · cherry velvet')
    box((0,-.048,-.15),(6.91,2.865,.293),.143,'b82a40',name='Velvet seat')
    box((0,1.04,.835),(6.76,.732,1.983),.343,'852439',name='Seat back')
    for i in range(9):
        x=.719*(i-4)
        box((x,.702,.904),(.73,.457,1.86),.217,'c02e52',name='Quilted velvet')
        ball((x,.473,1.263),(.067,.038,.067),'ed7644')
    for sign in (-1,1):
        x=3.141*sign
        box((x,-.292,.281),(.651,2.34,.895),.304,'a12743',name='Armrest')
        box((x,-.304,.596),(.678,2.396,.358),.177,'ee4562')
        ball((x,-1.457,.239),(.128,.037,.13),'ffbf65')
        group('Movie · velvet wing')
        for j in range(4):
            a=3.394-j*.217
            pipe([(sign*(a+.08),1.12,.125),(sign*3.176,1.139,1.483),
                  (sign*(a-.061),1.078,2.69),(sign*(a-.18),1.08,3.052)],
                 .178,['af203e','cb2641','b52143','e42745'][j])
        for h in (1.416,1.48):
            ball((3.176*sign,.995,h),(.252,.26,.081),'ffb04d')
        group('Movie · golden braid')
        ball((sign*3.157,.772,1.355),(.113,.093,.14),'ffc459')
        for i in range(3):
            pipe([(3.157*sign,.768,1.336),((3.15+.046*(i-1))*sign,.736,1.095)],.028,'ffa842')
    group('Movie · marquee')
    box((0,1.501,2.331),(6.34,.31,1.393),.148,'3a2040',name='Movie screen glow')
    for s in (-1,1):
        ball((s*1.527,.952,2.869),(1.671,.42,.517),'b72344',name='Draped velvet')
        pipe([(s*.053,.539,2.89),(s*.94,.621,2.448),(s*1.807,.604,2.392),(s*2.96,.672,2.701)],.037,'ffbb50')
    box((0,.875,3.179),(6.673,.413,.501),.194,'ff9846',name='Light box')
    box((0,.648,3.175),(6.48,.146,.383),.07,'ef3c42')
    for i in range(18):
        x=(i-8.5)*.351
        ball((x,.558,3.175),(.091,.073,.092),'ffe39c:1.83',name='Marquee bulb')
    for x,r in ((-.337,.233),(.337,.233),(0,.386)):
        star(x,.253,3.13,r,'ffcf4b:.44',x*1.17)
    light((0,-3,2.165),99,3.2,'ffcca3')
    light((.1,.22,3.221),17,-.344,'ffad45')

def stars():
    group('Bedtime · twilight')
    ball((0,1.338,1.437),(3.337,.326,1.913),'352d69:.13',name='Blue hour')
    ball((-1.687,1.377,1.339),(1.675,.391,1.526),'423782:.11',name='Blue hour')
    ball((1.745,1.397,1.36),(1.663,.364,1.365),'49418b:.1',name='Blue hour')
    group('Bedtime · cloud bed')
    ball((0,-.02,-.141),(3.416,1.864,.199),'9b9ddd',name='Cloud bed')
    for i in range(11):
        x=(i-5)*.579
        ball((x,.907,.154),(.719,.694,.582+.093*sin(i*4)),'8e8cd3',name='Evening mist')
        ball((x,-1.012+.075*x*x,-.087),(.551,.592,.189+.018*sin(i*3)),'cdc9ff',name='Pillow')
    for s in (-1,1):
        puff_cloud(2.672*s,.585,.827,.86,'b6b2f8')
        puff_cloud(2.91*s,.013,.384,.711,'e1d9ff')
    group('Bedtime · honey moon')
    # Two arcs close into a crescent, with softly rounded edges.
    outline=[]
    for j in range(51):
        a=(.296+1.408*j/50)*pi
        outline.append((.62*cos(a),.62*sin(a)))
    for j in range(1,50):
        a=(-.5-j/50)*pi
        outline.append((.371+.571*cos(a),.498*sin(a)))
    curve=bpy.data.curves.new('Waxing moon','CURVE')
    curve.dimensions='2D'
    curve.fill_mode='BOTH'
    curve.bevel_depth=.046
    curve.bevel_resolution=4
    curve.extrude=.061
    line=curve.splines.new('POLY')
    line.points.add(len(outline)-1)
    for p,(x,z) in zip(line.points,outline):
        p.co=(x,z,0,1)
    line.use_cyclic_u=True
    obj('Moon',curve,(-2.431,.416,2.534),'ffd465:.76',(pi/2,-.392,0))
    light((-2.374,.137,2.591),11,-.452,'ffcb6e')
    for x,z,r in [(-2.079,2.766,.137),(-1.24,2.959,.095),(2.246,2.82,.23),
                  (2.779,2.123,.172),(-2.965,1.514,.138),(.911,3.166,.062)]:
        star(x,.28,z,r,'ffcd65:1.45',.19*x)
    for i in range(29):
        a=i*2.398
        x=cos(a)*rng.uniform(2.18,3.236)
        z=1.435+sin(a)*rng.uniform(1.118,1.8)
        ball((x,.931,z),rng.uniform(.014,.042),'fff1ad:1.67',name='Twinkle')
    puff_cloud(2.539,.783,1.59,.53,'8b79bf')

def train():
    group('Railcar · brass and mint')
    # Leave the glass open so the moving hills can be drawn behind the frame.
    box((0,1.398,.355),(6.843,.49,1.076),.236,'27968d',name='Body')
    box((0,1.28,3.228),(6.75,.556,.461),.228,'289587',name='Enamel roof')
    box((0,1.19,3.427),(6.477,.442,.236),.115,cream,name='Roof trim')
    for sign in (-1,1):
        box((3.192*sign,1.401,1.757),(.416,.488,3.148),.206,'269084',name='Corner post')
    trim(0,1.184,1.912,6.168,2.428,.376,.137,'ffe2b1')
    trim(0,1.149,1.912,5.943,2.173,.249,.06,'884c38')
    box((0,1.222,1.907),(.163,.204,2.126),.069,'fff0c5',name='Window bar')
    box((0,1.025,1.03),(6.153,.489,.176),.084,'c58150',name='Wood trim')
    group('Railcar · bench')
    box((0,-.051,-.134),(6.65,2.736,.294),.153,'dc7548',name='Cushion')
    box((0,.701,.557),(6.49,.573,1.112),.246,'f99b4a',name='Backrest')
    for j in range(11):
        x=(j-5)*.549
        box((x,.451,.587),(.567,.265,1.063),.124,'ffad59')
        if j%2==0:
            ball((x,.318,.654),(.051,.028,.051),'d6703c')
    for s in (-1,1):
        pipe([(3.253*s,-1.283,-.112),(3.253*s,-1.217,.544),(3.253*s,.506,.521),(3.253*s,.806,2.806)],
             .053,'ffd285',smooth=False)
        box((3.253*s,-.366,.562),(.259,1.991,.148),.074,'fff1bd',name='Armrest')
    group('Railcar · overhead lights')
    for x in (-2.85,-1.637,1.637,2.85):
        ball((x,.955,3.222),(.067,.051,.067),'ffc259:1')
    box((0,.94,3.193),(1.346,.277,.431),.136,'23635d')
    box((0,.824,3.193),(1.192,.123,.334),.057,'183e47')
    for j in range(3):
        x=(j-1)*.271
        pipe([(x-.049,.741,3.296),(x+.039,.741,3.207),(x-.049,.741,3.121)],
             .028,'ffde80:1.15',smooth=False)


def kernel(x,y,z,r):
    for i,(a,b,s) in enumerate([(-.52,.109,.55),(.38,.032,.64),(0,.549,.616),(-.076,-.386,.667)]):
        ball((x+r*a,y+i*.018*r,z+r*b),r*s,['fff0c8','ffe087','ffedc3','ffc34b'][i],name='Popcorn')

def pieces():
    # The atlas uses two-unit cells, plus a four-cell canopy across the top.
    group('Traveling props · duck umbrella')
    for k in range(10):
        pts=[]
        for j in range(17):
            a=pi*.495*(.002+.998*j/16)
            for i in range(17):
                u=i/16
                b=tau*(k+u)/10+pi/5
                k1=1+.026*sin(pi*u)*sin(a)
                pts.append((3.04*k1*cos(b)*sin(a),1.243*k1*sin(b)*sin(a),
                            1.448+.932*cos(a)-.11*sin(pi*u)*sin(a)**4))
        faces=[(j*17+i,j*17+i+1,j*17+i+18,j*17+i+17) for j in range(16) for i in range(16)]
        ob=obj('Canvas',mesh('Panel',pts,faces),(0,0,0),'ffbd27' if k%2 else 'ffe368')
        ob.modifiers.new('Hem','SOLIDIFY').thickness=.027
        pipe(pts[-17:],.022,cream)
        pipe(pts[::17],.016,'fff1a9')
        ball(pts[-17],.051,'d47534')
    ball((0,-.01,2.465),(.363,.279,.332),'ffdc53',name='Ducky')
    for s in (-1,1):
        ball((.136*s,-.256,2.516),(.033,.026,.044),ink)
        ball((.23*s,-.215,2.453),(.048,.024,.028),blush)
    ball((0,-.331,2.424),(.141,.116,.066),'ff8131')
    ball((.044,.016,2.793),(.063,.075,.102),'ffbb23',.51)
    group('Traveling props · snow pup')
    ball((-3,0,-.36),(.593,.474,.526),'d8f1fe',name='Snow')
    ball((-3,0,.194),(.641,.51,.548),'f3fbff',name='Snow')
    for sign in (-1,1):
        ball((-3+.486*sign,-.016,.562),(.212,.163,.237),'d0e6fe',name='Floppy ear')
        ball((-3+.237*sign,-.463,.245),.046,ink)
        ball((-3+.337*sign,-.434,.155),(.089,.047,.044),'ff958c')
        ball((-3+.46*sign,-.141,-.396),(.19,.222,.17),white)
        pipe([(-3,-.519,.126),(-3+.056*sign,-.521,.062),(-3+.127*sign,-.517,.087)],.018,ink)
    ball((-3,-.511,.168),(.068,.055,.046),ink)
    ball((-3,-.057,-.197),(.551,.534,.115),rose,name='Scarf')
    box((-2.721,-.492,-.427),(.153,.117,.441),.056,'ff4059',-.23,'Scarf end')
    box((-2.68,-.556,-.54),(.161,.025,.061),.01,cream,-.23)
    for z in (-.427,-.623):
        ball((-3,-.461 if z>-.6 else -.422,z),.051,'734135')
    group('Traveling props · popcorn tub')
    for j in range(18):
        pts=[]
        for z,r in ((-.845,.483),(.256,.732)):
            for i in range(7):
                a=tau*(j+i/6)/18
                pts.append((-1+r*cos(a),r*sin(a),z))
        obj('Candy stripe',mesh('Stripe',pts,[(i,i+1,i+8,i+7) for i in range(6)]),(0,0,0),cream if j%2 else 'f93845')
    for z,r in ((-.831,.487),(.254,.734)):
        pipe([(-1+r*cos(a*pi/8),r*sin(a*pi/8),z) for a in range(16)],.056,cream,True)
    ball((-1,-.655,-.239),(.366,.091,.356),'ef2d43')
    star(-1,-.74,-.236,.301,'ffc75a',.14)
    for i in range(25):
        a=2.393*i
        r=.617*sqrt(i/24)
        kernel(-1+r*cos(a),r*sin(a),.591-.414*r+rng.uniform(-.041,.047),.182)
    group('Traveling props · corn and petals')
    kernel(1,0,-.058,.68)
    for s in (-1,1):
        ball((3+.148*s,0,0),(.402,.182,.732),'ff8fad',.32*s,'Cherry petal')
    for s in (-1,0,1):
        pipe([(3,-.071,-.63),(3+s*.097,-.185,-.308),(3+s*.234,-.196,.047)],.018,'ffd1ce')
    group('Traveling props · rolling snow')
    ball((-3,0,-2),.812,'e4f6ff',name='Snowball')
    for i in range(13):
        a=i*2.39
        r=.682*sqrt(i/12)
        ball((-3+r*cos(a),-sqrt(.806**2-r*r),-2+r*sin(a)),rng.uniform(.047,.091),'f3fbff')
    group('Traveling props · shooting star')
    star(-1,0,-2,.92,'ffc846:.42',.036)
    for s in (-1,1):
        ball((-1+.147*s,-.257,-1.968),(.042,.043,.058),ink)
        ball((-1+.237*s,-.196,-2.05),(.068,.04,.035),blush)
    pipe([(-1.078,-.263,-2.05),(-1,-.278,-2.098),(-.922,-.263,-2.05)],.021,ink)
    group('Traveling props · train straps')
    box((1,0,-1.532),(.211,.116,.907),.051,'b36844')
    trim(1,-.027,-2.276,.898,.784,.314,.112,cream)
    box((1,-.095,-1.805),(.273,.137,.266),.051,'91503a')
    ball((1,-.169,-1.793),.054,yellow)
    group('Traveling props · flower')
    petal_cluster(3,0,-2,.741,'ff8fbc')

def toys():
    # Four isolated tiles for the parts that follow a solved bone or the mouse.
    group('Tug · cotton handle')
    for j,code in enumerate(('13c4ae', 'fff4cf', '02968e')):
        pts=[]
        for k in range(168):
            a=tau*k/168
            phase=10*a+tau*j/3
            r=.665+.092*cos(phase)
            pts.append((-3+r*cos(a),.092*sin(phase),r*sin(a)))
        pipe(pts,.118,code,True,'Twisted yarn')
    box((-3.672,-.01,0),(.462,.466,.617),.127,'ff615d',name='Coral binding')
    for z in (-.243,.243):
        box((-3.676,-.014,z),(.474,.481,.063),.032,'ffcf74',name='Whipped seam')
    group('Tug · monkey fist')
    for layer in range(3):
        for j in range(3):
            side=.323*(j-1)
            pts=[]
            for k in range(44):
                a=tau*k/44
                rad=.697-.29*side**2+.077*cos(2*a)
                coords=(side,rad*sin(a),rad*cos(a))
                pts.append(tuple(q+x for q,x in zip(coords[layer:]+coords[:layer],(-1,0,0))))
            pipe(pts,.181,('ff6c55','f8ba49','ffefc9')[layer],True,'Wrapped knot')
    def biscuit(name,x,profile,depth,shade):
        # Counterclockwise outline on the front face and a rounded baked edge.
        n=len(profile)
        vertices=[(u,y,v) for y in (-depth,depth) for u,v in profile]
        faces=[tuple(range(n)),tuple(reversed(range(n,n*2)))]
        faces += [(j,j+n,(j+1)%n+n,(j+1)%n) for j in range(n)]
        item=obj(name,mesh(name,vertices,faces),(x,0,0),shade)
        b=item.modifiers.new('Baked edges','BEVEL')
        b.segments=5
        b.width=.064
        b.limit_method='ANGLE'
        b.angle_limit=.6
        b.use_clamp_overlap=True
        item.modifiers.new('Cookie normals','WEIGHTED_NORMAL').keep_sharp=True
    group('Reward · bone biscuit')
    outline=[]
    for side in (1,-1):
        def add(x,z):
            outline.append((x*side,z*side))
        add(0,-.219)
        add(.312,-.247)
        for j in range(19):
            a=-3*pi/4+1.03*pi*j/18
            add(.57+.307*cos(a),-.251+.307*sin(a))
        add(.733,0)
        for j in range(19):
            a=-.28*pi+1.03*pi*j/18
            add(.57+.307*cos(a),.251+.307*sin(a))
        add(.312,.247)
    biscuit('Milk biscuit',1,outline,.184,'e7963c')
    for side in (-1,1):
        for s in (-1,1):
            ball((1+side*.599,-.184,s*.261),(.056,.022,.06),'a25a29')
    pipe([(.67,-.189,0),(1,-.189,0),(1.33,-.189,0)],.053,'ffe9b4')
    group('Reward · strawberry heart')
    heart=[]
    for k in range(40):
        a=-tau*(k+.5)/40
        heart.append((.747*sin(a)**3+.126*sin(a),.049*(13*cos(a)-5*cos(2*a)-2*cos(3*a)-cos(4*a))+.075))
    biscuit('Heart biscuit',3,heart,.19,'efad51')
    for side in (-1,1):
        ball((3+side*.207,-.186,.028),(.367,.083,.588),'ff5366',.67*side,'Yogurt glaze')
    ball((2.706,-.264,.282),(.112,.018,.061),'ffb7af',-.22)

scenes=[garden,rain,snow,cinema,stars,train,pieces,toys]
jobs=[]
for num,fn in enumerate(scenes):
    # Each scene starts from its own seed, including single-set test renders.
    if args.only and fn.__name__ not in args.only and not args.save:
        continue
    rng.seed(703+91*num)
    s=setup(fn.__name__,num)
    fn()
    jobs.append((s,fn.__name__))

if args.save:
    bpy.context.window.scene=jobs[0][0]
    bpy.context.preferences.filepaths.save_version=0
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                space=area.spaces.active
                space.overlay.show_overlays=False
                space.region_3d.view_perspective='CAMERA'
                space.shading.color_type='MATERIAL'
            for space in area.spaces:
                if space.type=='FILE_BROWSER' and space.params:
                    p=space.params
                    p.directory=b' '*min(1023,len(p.directory))
                    p.directory=b'//'
    bpy.context.preferences.filepaths.file_preview_type='NONE'
    bpy.ops.wm.save_as_mainfile(filepath=str(root/'art'/'Places.blend'),compress=True,relative_remap=False)
for s,name in jobs:
    if args.only and name not in args.only:
        continue
    bpy.context.window.scene=s
    print('Stage:',name,device,len(s.objects),'objects',flush=True)
    s.render.filepath=str(dest/(name+'.png'))
    bpy.ops.render.render(write_still=True,scene=s.name)

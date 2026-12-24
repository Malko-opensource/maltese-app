"""Second sculpt and bind skeleton for standing, in its own rest coordinates.

Both sculpts use corresponding cage vertices. A paired skinning pass can then
join fully animated surfaces through a short crouch, including the ear tips.
No change of camera, ghosted fades, or scaling the quadruped onto its end.
"""
from mathutils import Matrix as M4
quad=pivots
upright={k:p.copy() for k,p in quad.items()}
ground_head=quad['Head']
upright['Head']=V((0,-.046,1.693))
upright['Hip']=V((0,.027,.485))
upright['Chest']=V((0,-.011,.926))
upright['Collar']=V((0,-.011,.959))
upright['Charm']=V((0,-.437,.918))
def turn(center,old,basis):
    return M4.Translation(center)@basis.to_4x4()@M4.Translation(-old)
def dims(x,y,z):
    return M4.Diagonal(V((x,y,z)))
def relative(origin,dest,transform):
    return turn(upright[dest],quad[origin],transform)

head_bind=relative('Head','Head',dims(1.054,1.02,1.016))
collar_bind=relative('Collar','Collar',M4.Rotation(-.529,3,'X')@dims(.941,.895,.704))
cape_bind=relative('Chest','Chest',M4.Rotation(-pi/2,3,'X')@dims(.925,.613,.874))
tail_bind=turn(V((0,.354,.497)),quad['Tail.1'],M4.Rotation(-.255,3,'X')@dims(.86,.856,.813))
for key in ['Ear.L','Tip.L','Ear.R','Tip.R','Hat','Pom','Hairpin','Bow','Sprout','Leaf','Beret']:
    upright[key]=head_bind@quad[key]
for key in ['Tail.1','Tail.2','Tail.3']:upright[key]=tail_bind@quad[key]
upright['Cape']=cape_bind@quad['Cape']
for side,letter in [(-1,'L'),(1,'R')]:
    for part,loc in zip(['Arm.','Bend.','Paw.'],[(.388,.023,.911),(.552,-.003,.794),(.682,-.054,.662)]):
        upright[part+'F'+letter]=V((loc[0]*side,*loc[1:]))
    for part,loc in zip(['Arm.','Bend.','Paw.'],[(.232,.015,.459),(.261,-.010,.291),(.273,-.043,.164)]):
        upright[part+'B'+letter]=V((loc[0]*side,*loc[1:]))

def remap_limb(ob,key,s):
    # Loft smooth elliptical sections over a curved centreline. The two
    # downward mittens are a different length, taper and cross-section from
    # either kind of walking foot. Their palms turn a little toward the lens.
    arm=key[0]=='F'
    if arm:
        sections=[
          (.285,.018,1.047,.05,.061),(.321,.024,1.018,.134,.138),
          (.392,.024,.945,.172,.162),(.53,.018,.867,.166,.158),
          (.649,-.008,.769,.158,.152),(.711,-.031,.691,.164,.166),
          (.764,-.054,.635,.169,.168),(.796,-.072,.578,.152,.151),
          (.831,-.083,.531,.118,.102),(.849,-.089,.506,.073,.072),
          (.856,-.093,.499,.033,.027)]
    else:
        sections=[
          (.21,.017,.652,.08,.075),(.209,.022,.578,.187,.186),
          (.22,.026,.465,.236,.239),(.256,.009,.361,.228,.225),
          (.27,-.024,.265,.219,.224),(.272,-.051,.211,.221,.242),
          (.272,-.074,.169,.224,.265),(.274,-.078,.103,.209,.243),
          (.274,-.079,.044,.173,.187),(.274,-.079,.018,.131,.138),
          (.274,-.079,.012,.053,.049)]
    for v in ob.data.vertices:
        i,j=divmod(v.index,16)
        pole=i>=len(sections)
        if pole:i=0 if j==0 else len(sections)-1
        a,b,c,rx,ry=sections[i]
        center=V((s*a,b,c))
        angle=j*(2*pi/16)
        # Original tube runs from shoulder to toe, so the second axis is -Y.
        cross=V((rx*powr(cos(angle),.931),-ry*powr(sin(angle),.931),0))
        if pole:cross=V((0,0,(1 if i==0 else -1)*.27*min(rx,ry)))
        if arm:
            k=cubic((i-1)/9)
            center.x-=s*.083*k
            center.z+=-.039+.069*k
            center.y-=.037*sin(k*pi)
            cross.x*=1.06-.034*k
            cross.y*=1.047-.027*k
            r=M4.Rotation(-s*(.969-.469*cubic((i-2)/7)),3,'Y')@M4.Rotation(-.286*cubic(i/7),3,'X')
            cross=r@cross
        v.co=center+cross
        # Shift the bending loop independently of the original leg's length.
        t=[0,0,.03,.259,.58,.81,.957,1,1,1,1][i] if arm else [0,0,.03,.26,.57,.78,.956,1,1,1,1][i]
        for label,w in zip(['Arm.','Bend.','Paw.'],[(1-t)**2,2*t*(1-t),t*t]):
            ob.vertex_groups[label+key].add([v.index],w,'REPLACE')

def sculpt(ob,source):
    name=source.name[5:]
    mesh=ob.data
    g=source.vertex_groups[0].name
    if name.startswith('Barrel'):
        # Round tummy with a low centre of gravity, shallow back and a
        # tapered shoulder line. Height and depth use independent profiles.
        for v in mesh.vertices:
            x,y,z=v.co
            # Undo the quadruped's rib-cage contour and re-loft its rings.
            y-=.104
            z-=.756-.032*y+.032*exp(-((y+.405)/.30)**2)
            x/=1.-.065*exp(-((y+.001)/.33)**2)+.044*y
            u=-y/.891
            w=.946-.143*u+.04*exp(-((u+.26)/.37)**2)
            depth=.866-.127*u
            v.co=V((x*w,.008+z*depth-.048*exp(-((u+.19)/.62)**2),.695+u*.532))
            t=cubic((u+.47)/.939)
            ob.vertex_groups['Chest'].add([v.index],t,'REPLACE')
            ob.vertex_groups['Hip'].add([v.index],1-t,'REPLACE')
    elif name=='Neck':
        mesh.transform(turn(V((0,0,1.016)),V((0,-.407,.968)),dims(.824,.82,.593)))
    elif name.startswith('Mittens'):
        key=name[-2:]
        remap_limb(ob,key,-1 if key[-1]=='L' else 1)
    elif name.startswith(('Toe','Sole')):
        key=name[-2:];s=-1 if key[-1]=='L' else 1
        old=quad['Paw.'+key]+V((0,-.037,.022-.164))
        if key[0]=='F':
            rm=M4.Rotation(-s*.49,3,'Y')@M4.Rotation(-.236,3,'X')
            center=V((s*.772,-.094,.526))
            mesh.transform(turn(center,old,rm@dims(.703,.634,.616)))
        else:
            mesh.transform(turn(V((s*.274,-.079,.022)),old,dims(.928,.911,.91)))
    elif g in ('Head','Hat','Pom') or g.startswith(('Ear','Tip')):
        mesh.transform(head_bind)
        if g=='Head':
            for v in mesh.vertices:
                v.co.x*=1.+.029*cubic((v.co.z-1.52)/.52)
        if g.startswith(('Ear','Tip')):
            # Rounder crown and a soft, high ear attachment for the standing pose.
            e=upright['Ear.'+g[-1]]
            s=-1 if g[-1]=='L' else 1
            mesh.transform(turn(e+V((-.041*s,0,.017)),e,dims(.902,.921,.922)))
    elif g.startswith('Tail'):mesh.transform(tail_bind)
    elif g=='Collar':mesh.transform(collar_bind)
    elif g=='Charm':mesh.transform(relative('Charm','Charm',dims(.88,.9,.835)))
    elif g=='Cape':mesh.transform(cape_bind)
    else:raise RuntimeError(f'Unassigned standing component {name} ({g})')
    mesh.update()

for canine,label in enumerate(('Maltese','Retriever')):
    main=collection('Standing • '+label+' | 직립')
    pivots=upright
    rig=armature(label+' • Standing')
    # The bind axes of the shoulders and hips follow the actual joints.
    # Leave the bind pose independent from the meandering four-paw rigs.
    rig['reference']='Upright, neutral A-pose, arms clear of belly'
    bpy.context.view_layer.objects.active=rig
    bpy.ops.object.mode_set(mode='EDIT')
    for bone in rig.data.edit_bones:
        k=bone.name
        if k.startswith(('Arm.','Bend.')):
            bone.tail=upright[('Bend.' if k.startswith('Arm.') else 'Paw.')+k[-2:]]
        elif k in ('Hip','Chest'):
            bone.tail=bone.head+V((0,0,.264))
    bpy.ops.object.mode_set(mode='OBJECT')
    groups={}
    for source in sorted(rigs[canine].children,key=lambda o:o.name):
        key=source.users_collection[0].name
        if key not in groups:groups[key]=collection('U'+str(canine)+' • '+key[4:].split('.')[0],main)
        copy=source.copy()
        copy.data=source.data.copy()
        copy.name='SM_U'+('R' if canine else 'M')+'_'+source.name[5:]
        copy.data.name=copy.name
        groups[key].objects.link(copy)
        copy.parent=rig
        for mod in copy.modifiers:
            if mod.type=='ARMATURE':mod.object=rig
        sculpt(copy,source)
    rigs.append(rig)
pivots=quad


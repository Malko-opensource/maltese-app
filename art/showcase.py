"""Bake the native motion into two editable Blender scenes."""
from mathutils import Quaternion
def install_wardrobe(target,source,label):
    dest=collection(label,target.users_collection[0])
    for src in source.children:
        new=src.copy()
        new.data=src.data
        new.name='SM_Worn_'+src.name[7:]
        dest.objects.link(new)
        new.parent=target
        for mod in new.modifiers:
            if mod.type=='ARMATURE':mod.object=target

def tracks(file):
    data=memoryview((ROOT/'build'/file).read_bytes())
    frames,joints,count=struct.unpack_from('<3i',data,0)
    assert joints==len(pivots) and count==17
    cursor=12
    layout=struct.Struct('<%df'%(4+count+12*joints))
    assert len(data)-12==layout.size*2*frames
    for f in range(1,frames+1):
        for i in range(2):
            values=layout.unpack_from(data,cursor)
            cursor+=layout.size
            x,y,scale,clock=values[:4]
            controls=values[4:4+count]
            offset=4+count
            matrices={}
            for joint in pivots.keys():
                a=values[offset:offset+12]
                matrices[joint]=Matrix((a[0:4],a[4:8],a[8:12],(0.,0.,0.,1.)))
                offset+=12
            yield f,i,x,y,scale,controls,matrices

def keys(dest,dogs,faces,file,tag,marks):
    last={}
    for i,dog in enumerate(dogs):
        dog.location=(0,0,0)
        dog.rotation_euler=(0,0,0)
        dog.scale=(1,1,1)
        for bone in dog.pose.bones:
            bone.rotation_mode='QUATERNION'
        for ob in dog.children:
            if any(v.name in ('Hat','Pom','Cape','Charm') for v in ob.vertex_groups):
                ob.hide_viewport=not args.party
                ob.hide_render=not args.party
    labels=['Blink','Smile','Happy','Surprise','Blush','Tongue','Drowsy','Gaze','Wink',
            'Worry','Sulk','Squeeze','Yawn','Lick','Shine']
    for f,i,x,y,scale,controls,matrices in tracks(file):
        dog,face=dogs[i],faces[i]
        stage=Matrix.Translation((x,y,0.))@Matrix.Scale(scale,4)
        matrices={k:stage@matrix for k,matrix in matrices.items()}
        matrices['Root']=stage
        pose(dog,matrices)
        for bone in dog.pose.bones:
            key=(i,bone.name)
            q=bone.rotation_quaternion
            if key in last and last[key].dot(q)<0:
                q.negate()
                bone.rotation_quaternion=q
            last[key]=q.copy()
            for attr in ('location','rotation_quaternion','scale'):
                bone.keyframe_insert(data_path=attr,frame=f,group=bone.name)
        for name,value in zip(labels,controls):
            socket=face.inputs[name]
            socket.default_value=value
            socket.keyframe_insert('default_value',frame=f,group='Expression')
    for dog,face in zip(dogs,faces):
        dog.animation_data.action.name='AN_'+tag+' • '+dog.name[4:]
        face.id_data.animation_data.action.name='AN_Ink • '+dog.name[4:]
    dest.frame_start=1
    dest.frame_end=f
    dest.render.fps=30
    for frame,label in marks:dest.timeline_markers.new(label,frame=frame)
    print('Baked',tag,f,'frames')

scene.name='01 • 반가워, 졸려 | Four paws'
standing_scene=scene.copy()
standing_scene.use_fake_user=True
scene.use_fake_user=True
standing_scene.name='02 • 활짝 인사 | Upright'
for rg in rigs[:2]:
    standing_scene.collection.children.unlink(rg.users_collection[0])
for rg in rigs[13:15]:
    c=rg.users_collection[0]
    scene.collection.children.unlink(c)
    c.hide_viewport=c.hide_render=False
stand_faces=[]
for i,rg in enumerate(rigs[13:15]):
    ob=next(o for o in rg.children if o.name.endswith('Cheeks'))
    ink=ob.data.materials[0].copy()
    ink.name+=' • Upright'
    ob.data.materials[0]=ink
    stand_faces.append(ink.node_tree.nodes['Face'])
install_wardrobe(rigs[13],rigs[8],'Aqua • 소풍 가방')
keys(scene,rigs[:2],expressions,'snooze.take','Greetings',[
    (1,'네 발로'),(39,'앞발 들기'),(62,'반가워'),(130,'서로 다가가기'),(189,'꾸벅'),
    (242,'한 번 더'),(310,'기대기'),(370,'새근새근')])
keys(standing_scene,rigs[13:15],stand_faces,'upright.take','Wave',[
    (1,'돌아보기'),(21,'어라'),(49,'양옆으로 활짝'),(88,'손 인사'),(106,'윙크'),(160,'걱정'),(178,'삐침')])
for dest in [scene,standing_scene]:
    dest.render.resolution_x=args.size
    dest.render.resolution_y=round(args.size*(.682 if args.party else .595))
    dest.render.image_settings.color_mode='RGBA'
    dest['notes']='30 fps. Face material > Face group for animation. Fleece enabled at render time.'
cam.data.ortho_scale=5.89
cam.location=(11*sin(args.angle),-11*cos(args.angle),3.14)
look(cam,(0,0,1.55 if args.party else 1.261))
standing_scene.frame_set(98)
scene.frame_set(args.frame)
if args.standing:
    scene=standing_scene
    bpy.context.window.scene=scene


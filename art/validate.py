"""Offline Blender verification. Evaluate both animated cameras at every frame."""
from pathlib import Path
import json
import bpy
import numpy as np

if not bpy.app.background:
    raise RuntimeError("Open the saved project in background Blender.")
root=Path(__file__).resolve().parent.parent
scenes=sorted(bpy.data.scenes,key=lambda s:s.name)
assert len(scenes)==2
report=[]
for index,scene in enumerate(scenes):
    bpy.context.window.scene=scene
    assert scene.render.fps==30 and scene.frame_end==(432,222)[index]
    assert scene.camera and scene.camera.data.type=='ORTHO'
    actors=[o for o in scene.objects if o.type=='ARMATURE' and o.name.startswith(('ARM_Maltese','ARM_Retriever'))]
    assert len(actors)==2,[o.name for o in actors]
    objects=[]
    for dog in actors:
        assert len(dog.pose.bones)==37 and not dog.data.bones['Root'].use_deform
        assert np.allclose(np.asarray(dog.matrix_world),np.eye(4),atol=1.e-5),dog.name
        assert dog.animation_data.action is not None
        head=next(o for o in dog.children if o.name.endswith('Cheeks'))
        ink=head.data.materials[0].node_tree
        assert ink.animation_data.action is not None
        assert all(ink.nodes['Face'].inputs.get(k) for k in ('Blink','Smile','Lick','Sulk','Worry','Yawn'))
        visible=[o for o in dog.children if o.type=='MESH' and not o.hide_render]
        assert len(visible)>=24
        for ob in visible:
            assert len(ob.data.uv_layers)>0,ob.name
            assert any(m.type=='ARMATURE' and m.object==dog for m in ob.modifiers),ob.name
            objects.append(ob)
    limits=np.array([1.,1.,0.,0.])
    feet=[[100.,-100.],[100.,-100.]]
    start=scene.frame_current
    for frame in range(1,scene.frame_end+1):
        scene.frame_set(frame)
        deps=bpy.context.evaluated_depsgraph_get()
        lens=scene.camera.evaluated_get(deps)
        proj=lens.calc_matrix_camera(deps,x=scene.render.resolution_x,y=scene.render.resolution_y)
        view=proj@lens.matrix_world.inverted()
        ground=[100.,100.]
        for obj in objects:
            ev=obj.evaluated_get(deps)
            verts=ev.data.vertices
            xyz=np.empty(len(verts)*3,dtype=np.float32)
            verts.foreach_get('co',xyz)
            xyz=xyz.reshape(-1,3)
            matrix=np.asarray(view@ev.matrix_world,dtype=np.float32)
            uv=(xyz@matrix[:2,:3].T+matrix[:2,3])*.5+.5
            assert np.isfinite(uv).all(),(frame,obj.name)
            x,y=uv.min(axis=0)
            u,v=uv.max(axis=0)
            if min(x,y,1-u,1-v)<.025:
                raise RuntimeError(f'Edge clearance {frame} {obj.name} {x,y,u,v}')
            limits[0]=min(limits[0],x)
            limits[1]=min(limits[1],y)
            limits[2]=max(limits[2],u)
            limits[3]=max(limits[3],v)
            i=actors.index(obj.parent)
            z=np.asarray(ev.matrix_world[2],dtype=np.float32)
            ground[i]=min(ground[i],float(np.min(xyz@z[:3]+z[3])))
        for f,g in zip(feet,ground):
            f[0]=min(f[0],g)
            f[1]=max(f[1],g)
    scene.frame_set(start)
    row=dict(scene=scene.name,frames=scene.frame_end,meshes=len(objects),
             uv_bounds=limits.tolist(),floor_range=feet)
    print('CAMERA CHECK',row)
    report.append(row)
    assert min(a[0] for a in feet)>-.04 and max(a[1] for a in feet)<.065,feet
(root/'build'/'shot-check.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),'utf-8')
print("Both animated scenes verified")

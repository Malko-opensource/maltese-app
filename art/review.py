"""Render either animated scene from the saved file. Does not save changes."""
from pathlib import Path
import sys
import bpy
import argparse
if not bpy.app.background:raise RuntimeError('Use --background.')
args=argparse.ArgumentParser()
args.add_argument('--scene',type=int,choices=[1,2],default=1)
args.add_argument('--frame',type=int,default=62)
args.add_argument('--size',type=int,default=1300)
args.add_argument('--samples',type=int,default=24)
args.add_argument('--file',type=str,default='build/check.png')
args.add_argument('--no-fur',action='store_true')
a=args.parse_args(sys.argv[sys.argv.index('--')+1:])
scene=sorted(bpy.data.scenes,key=lambda s:s.name)[a.scene-1]
bpy.context.window.scene=scene
assert scene.frame_start<=a.frame<=scene.frame_end
scene.frame_set(a.frame)
devices=bpy.context.preferences.addons['cycles'].preferences
try:
    devices.compute_device_type='OPTIX'
    devices.get_devices_for_type('OPTIX')
    for d in devices.devices:d.use=(d.type=='OPTIX')
    scene.cycles.device='GPU' if any(d.use for d in devices.devices) else 'CPU'
except Exception:scene.cycles.device='CPU'
if a.no_fur:
    for ob in scene.objects:
        for mod in ob.modifiers:
            if mod.type=='NODES':mod.show_render=False
            if mod.type=='SUBSURF':mod.render_levels=min(1,mod.render_levels)
scene.render.resolution_y=round(a.size*scene.render.resolution_y/scene.render.resolution_x)
scene.render.resolution_x=a.size
scene.render.resolution_percentage=100
scene.cycles.samples=a.samples
scene.render.use_stamp_filename=False
scene.render.filepath=str(Path(a.file).resolve())
print("Sampling",scene.name,scene.frame_current,"using",scene.cycles.device)
bpy.ops.render.render(scene=scene.name,write_still=True)


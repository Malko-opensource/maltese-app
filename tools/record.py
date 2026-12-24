"""Pass the companion renderer's native frames directly to FFmpeg."""
from subprocess import run, Popen
import sys
from pathlib import Path
root = Path(__file__).resolve().parent.parent
encoder = sys.argv[1]
name = sys.argv[2]
if name not in ('rise','intro','together','watch','playmates','sounds','natural','places','mouse'):
    raise ValueError(name)
with Popen([root/'build/reel.exe',name], cwd=root, stdout=-1) as render:
    result=run([encoder,'-y','-hide_banner','-loglevel','error','-f','rawvideo',
                '-pixel_format','bgra','-video_size','1280x720','-framerate','30','-i','pipe:0',
                '-an','-pix_fmt','yuv420p','-c:v',sys.argv[3] if len(sys.argv)>3 else 'libopenh264',
                '-b:v','8500k','-g','60',f'build/frames-{name}.mp4'], cwd=root,
                stdin=render.stdout)
    render.stdout.close()
    if render.wait() or result.returncode: raise RuntimeError('Preview encoding failed')

# The audio is emitted by the same render pass and has exactly 800 samples per frame.
run([encoder,'-y','-hide_banner','-loglevel','error','-nostdin',
     '-i',f'build/frames-{name}.mp4','-i',f'build/{name}.wav',
     '-map','0:v','-map','1:a','-c:v','copy','-c:a','aac','-b:a','144k',
     '-movflags','+faststart',f'preview/{name}.mp4'],cwd=root,check=True)


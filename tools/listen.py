"""Make an offline, self-contained A/B listening page after tools/previews.ps1."""
from base64 import b64encode
from html import escape
from pathlib import Path
from subprocess import run
import array
import sys
import wave

root = Path(__file__).resolve().parent.parent
build = root / 'build'
encoder = sys.argv[1] if len(sys.argv) > 1 else 'ffmpeg'
recordings = [
    ('floor', '사뿐사뿐 걷기', '비닐 바닥', 'Anthousai', 398731),
    ('run', '우다다 달리기', '나무 바닥', '15GPanskaBokstefflova_Nicola', 461521),
    ('nose', '킁킁, 냄새 맡기', '마이크 가까이', 'ritaclare', 353107),
    ('breath', '놀고 난 뒤', '작은 개의 숨소리', 'RavenWolfProds', 476900),
    ('maltese', '몰티즈의 짖음', '겹쳐 편집한 녹음 중 일부', 'ibrizie', 620104),
    ('retriever', '리트리버의 짖음', '산책을 가고 싶을 때', 'RafaStone', 264332),
]

def encode(path):
    return b64encode(path.read_bytes()).decode('ascii')

def field_card(key, label, note, credit, source):
    path = root / 'docs' / 'field' / (key + '.wav')
    with wave.open(str(path), 'rb') as audio:
        assert (audio.getnchannels(),audio.getsampwidth(),audio.getframerate()) == (1,2,24000)
        samples = array.array('h', audio.readframes(audio.getnframes()))
    if sys.byteorder != 'little':
        samples.byteswap()
    bars = []
    peak = max(map(abs,samples))
    for b in range(46):
        part = samples[len(samples)*b//46:len(samples)*(b+1)//46]
        height = 1 + round(12 * (max(map(abs,part))/peak)**.6)
        bars.append(f'M{b*4+2} {15-height}v{2*height}')
    url = f'https://freesound.org/people/{credit}/sounds/{source}/'
    return f'''<article class="clip">
      <button class="take" aria-pressed="false" aria-label="{escape(label)} 듣기">
        <span class="listenIcon"><svg><use href="#play"/></svg></span>
        <span class="sampleInfo"><strong>{label}</strong><span>{note}</span></span>
        <svg class="peaks" viewBox="0 0 184 30" preserveAspectRatio="none" aria-hidden="true"><path d="{''.join(bars)}"/></svg>
      </button>
      <div class="credit"><span>{len(samples)/24000:.1f}초</span>
      <a href="{url}" target="_blank" rel="noopener noreferrer" aria-label="{label} 원본 · {credit}">{credit} ↗</a></div>
      <audio preload="none" src="data:audio/wav;base64,{encode(path)}"></audio>
    </article>'''

def main():
    video = build / 'foley-silent.webm'
    shot = build / 'frames-sounds.mp4'
    if not video.exists() or shot.stat().st_mtime > video.stat().st_mtime:
        run([encoder,'-hide_banner','-y','-nostdin','-loglevel','error','-i',str(shot.relative_to(root)),
            '-vf','scale=960:540:flags=lanczos','-an','-c:v','libvpx-vp9','-row-mt','1','-threads','5',
            '-deadline','good','-cpu-used','3','-g','30','-crf','27','-b:v','0','-pix_fmt','yuv420p',
            str(video.relative_to(root))],cwd=root,check=True)
    cards = '\n'.join(field_card(*item) for item in recordings)
    template = (root/'tools/listen.html').read_text(encoding='utf-8')
    for mark,value in [('CARDS',cards), ('FILM',encode(video))]:
        assert template.count('@@'+mark+'@@')==1
        template=template.replace('@@'+mark+'@@',value)
    for name in ['sounds','natural']:
        path = build/(name+'.wav')
        with wave.open(str(path),'rb') as movie:
            assert (movie.getframerate(),movie.getnframes(),movie.getnchannels()) == (24000,28*24000,2)
        template=template.replace('@@'+name.upper()+'@@',encode(path))
    assert '@@' not in template
    dest=root/'preview'/'listen.html'
    dest.write_text(template,encoding='utf-8',newline='\n')
    print(f'Offline listening page {dest.stat().st_size:,} bytes, {len(recordings)} recordings, 2 stereo mixes')

if __name__ == '__main__':
    main()

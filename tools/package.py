"""Build two self-contained local archives and test the exact packaged app."""
from pathlib import Path
from subprocess import run
from zipfile import ZipFile, ZIP_DEFLATED
from tempfile import mkdtemp
import re

root = Path(__file__).resolve().parent.parent
build = root / 'build'
build.mkdir(exist_ok=True)
exe = root / 'MaltesePals.exe'
guide = root / '사용법.txt'
if not exe.is_file() or not guide.is_file():
    raise SystemExit("Run build.ps1 first.")

def bundle(label, files):
    path = root / f'MaltesePals-{label}.zip'
    names = {}
    for file in files:
        if not file.is_file() or file.is_symlink() or not file.resolve().is_relative_to(root):
            raise RuntimeError(f'Unexpected archive member {file}')
        names[file.relative_to(root).as_posix()] = file
    temporary = build / (path.name + '.next')
    with ZipFile(temporary, 'w', compression=ZIP_DEFLATED, compresslevel=8) as z:
        for name, file in sorted(names.items()):
            z.write(file, name)
    with ZipFile(temporary, 'r') as z:
        if z.testzip() or set(z.namelist()) != set(names):
            raise RuntimeError(f'Invalid archive {path.name}')
        for name, file in names.items():
            if z.read(name) != file.read_bytes():
                raise RuntimeError(f'Archive changed {name}')
    temporary.replace(path)
    print(f'{path.name}  {len(names)} files  {path.stat().st_size:,} bytes')
    return path

# The app has no status inspector and no interface for previewing a decision.
binary = exe.read_bytes()
for phrase in ['다음 행동', '상태 지도', '마음 지도', '수치 보기', '친밀도', '행동 확률', '지금 결정한다면']:
    if phrase.encode('utf-16le') in binary or phrase.encode('utf-8') in binary:
        raise RuntimeError('An obsolete menu survived in the release')

portable = bundle('Windows', [exe, guide])
probe = Path(mkdtemp(prefix='portable-', dir=build))
with ZipFile(portable, 'r') as z:
    if set(z.namelist()) != {exe.name, guide.name}:
        raise RuntimeError('Unexpected release contents')
    z.extractall(probe)
run([probe / exe.name, '--check'], cwd=probe, check=True, timeout=35)
print('Packaged application passed the offline desktop check')

files = [root / name for name in ('.gitignore', '.gitattributes', 'README.md', 'build.ps1',
    'assets/app.ico', 'assets/pups.mesh', 'art/Maltese-Retriever.blend', 'art/Places.blend')]
files.append(guide)
for name in ('garden', 'rain', 'snow', 'cinema', 'stars', 'train', 'pieces', 'toys'):
    files.append(root / 'assets' / 'places' / (name + '.png'))
# Only package the WAVs that the resource compiler consumes. Private takes and
# listening copies must never be included by a broad directory glob.
declarations=(root/'src/sounds.inc').read_text(encoding='utf-8').splitlines()
sounds=[]
for line in declarations:
    if not line.strip() or line.lstrip().startswith('//'):
        continue
    item=re.fullmatch(r'PUP_SOUND\(\d+,\s*\w+,\s*"(assets/sounds/[a-z0-9_]+\.wav)"\)',line.strip())
    if not item:
        raise RuntimeError('Unrecognized sound declaration')
    sounds.append(root/item.group(1))
if not sounds or len(set(sounds))!=len(sounds):
    raise RuntimeError('Invalid sound list')
files.extend(sounds)
listening = root / 'preview/listen.html'
if listening.is_file():
    files.append(listening)
for pattern in ('src/*.cpp', 'src/*.hpp', 'src/*.inl', 'src/*.hlsl', 'src/*.manifest',
                'src/*.rc', 'src/*.inc', 'art/*.py', 'tools/*.cpp', 'tools/*.hpp', 'tools/*.py', 'tools/*.ps1',
                'tools/*.html', 'tests/*.cpp', 'tests/*.py', 'docs/*.md', 'docs/field/*.wav', 'preview/*.png'):
    files.extend(root.glob(pattern))
bundle('Source', files)


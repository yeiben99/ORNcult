"""Install the game offline from the verified disk pair in the launcher's folder."""
from pathlib import Path
import shutil
import hashlib
import os
import subprocess
import sys
import zipfile

work = Path(__file__).resolve().parent
home = work.parent
kit = work/'kit.zip'
files = ('ThunderForceII.exe','SDL2.dll','press.bgr','how-to-play.webp')
def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f, 'sha256').hexdigest()

def install():
    if digest(kit) != sys.argv[1]:
        raise ValueError('Setup archive checksum mismatch')
    with zipfile.ZipFile(kit) as z:
        z.extractall(work)
    target=work/'game'
    log=home/'build.log'
    with log.open('wb') as out:
        subprocess.run([sys.executable,'-I','-B','-X','utf8','build.py',
                        '../disks.bin','game','compiler/bin'],cwd=work,
                       stdout=out,stderr=subprocess.STDOUT,check=True)
    (target/'installed.sha256').write_text('\n'.join([sys.argv[1]]+
        [digest(target/p) for p in files])+'\n',encoding='ascii')
    previous=work/'previous'
    previous.mkdir()
    moved=[]
    try:
        for name in (*files,'installed.sha256'):
            if (home/name).exists():
                os.replace(home/name,previous/name)
            moved.append(name)
            os.replace(target/name,home/name)
    except Exception:
        for name in reversed(moved):
            if (previous/name).exists():
                os.replace(previous/name,home/name)
            else:
                (home/name).unlink(missing_ok=True)
        previous.rmdir()
        raise
    shutil.rmtree(previous,ignore_errors=True)

if __name__=='__main__':
    try:
        install()
    except Exception as e:
        with (home/'build.log').open('a',encoding='utf8') as f:
            print(e,file=f)
        sys.exit(1)


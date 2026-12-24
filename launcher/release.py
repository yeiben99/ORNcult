"""Build the portable Windows launcher without opening any game disk or ROM."""
from pathlib import Path
import hashlib, os, shutil, subprocess, sys, zipfile

root = Path(__file__).resolve().parents[1]
os.chdir(root)
prefix = Path(os.environ.get('MINGW_BIN') or Path(shutil.which('g++')).parent).resolve().parent
os.environ['PATH']=str(prefix/'bin')+os.pathsep+os.environ['PATH']
stage=Path('build/setup')
out=Path('build/release')
stamp=(2020,1,1,0,0,0)
def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()

def put(z,name,data,store=False):
    item=zipfile.ZipInfo(name,stamp)
    item.create_system=0
    z.writestr(item,data,compress_type=zipfile.ZIP_STORED if store else zipfile.ZIP_DEFLATED)

def tool(id):
    row=next(s for s in Path('launcher/tools.lock').read_text().splitlines() if s.startswith(id+'|'))
    _,url,expected=row.split('|')
    archive=Path('build/offline')/(id+'.zip')
    if not archive.exists() or digest(archive)!=expected:
        raise ValueError(f'Provide {archive} from {url} with SHA256 {expected}')
    return zipfile.ZipFile(archive)

def compiler_file(name):
    if name.startswith(('include/','x86_64-w64-mingw32/lib/','lib/clang/23/include/')):
        return True
    if name=='lib/clang/23/lib/windows/libclang_rt.builtins-x86_64.a':
        return True
    if not name.startswith('bin/'):
        return False
    return name[4:] in (
        'clang-23.exe','clang++.exe','clang.exe','g++.exe','x86_64-w64-mingw32-clang.exe',
        'x86_64-w64-mingw32-clang++.exe','ld.lld.exe','lld.exe','windres.exe','llvm-windres.exe',
        'llvm-rc.exe','llvm-cvtres.exe','libLLVM-23.dll','libclang-cpp.dll','libc++.dll',
        'libwinpthread-1.dll','libunwind.dll','mingw32-common.cfg','x86_64-w64-windows-gnu.cfg')

def kit():
    target=stage/'kit.zip'
    with zipfile.ZipFile(target,'w') as z, tool('compiler') as comp:
        for item in sorted(comp.namelist()):
            name=item.partition('/')[2]
            if not name.endswith('/') and (name=='LICENSE.TXT' or compiler_file(name)):
                put(z,'compiler/'+name,comp.read(item))
        for pattern in ['src/*.h','src/*.cpp','src/*.rc','src/press.inc','src/press.bgr','tools/howto.cpp','tests/base.txt',
                        'vendor/*.h','vendor/*.cpp','vendor/*.ipp','vendor/LICENSE','build.py','decode68.py',
                        'art/controls/*.webp','art/game.ico','i18n/local.bin']:
            for path in sorted(root.glob(pattern)):
                if path.name in ('launcher.cpp','launcher_disks.h','setup_art.h'):
                    continue
                put(z,path.relative_to(root).as_posix(),path.read_bytes())
        for pattern in ('include/SDL2/*.h','include/webp/*.h','lib/libSDL2.dll.a',
                        'lib/libwebp.a','lib/libwebpdemux.a','lib/libwebpmux.a','lib/libsharpyuv.a'):
            for path in sorted(prefix.glob(pattern)):
                put(z,'sdk/'+path.relative_to(prefix).as_posix(),path.read_bytes())
        put(z,'sdk/SDL2.dll',(prefix/'bin/SDL2.dll').read_bytes())
    return target

def resources():
    stage.mkdir(exist_ok=True,parents=True)
    subprocess.run([sys.executable,'-B','i18n/pack.py'],check=True)
    target=kit()
    blobs=[target,Path('launcher/install.py')]
    with tool('python') as py:
        for name in ('python.exe','python313.dll','python3.dll','python313.zip','python313._pth',
                     'vcruntime140.dll','vcruntime140_1.dll','_wmi.pyd','_overlapped.pyd','_socket.pyd',
                     'select.pyd','_bz2.pyd','_lzma.pyd','unicodedata.pyd'):
            path=stage/name
            path.write_bytes(py.read(name))
            blobs.append(path)
    rc=['#define LAUNCHER','#include "src/orncult.rc"']
    header=['constexpr auto revision="'+digest(target)+'";','constexpr const wchar_t *names[]={']
    for i,p in enumerate(blobs,200):
        rc.append(f'{i} RCDATA "{p.as_posix()}"')
        header.append(f'L"{p.name}",')
    (stage/'offline.rc').write_text('\n'.join(rc)+'\n',encoding='ascii')
    (stage/'payload.h').write_text('\n'.join(header+['};'])+'\n',encoding='ascii')
    subprocess.run(['windres','-I.','build/setup/offline.rc','-O','coff','-o',stage/'art.o'],check=True)

def launcher():
    run=subprocess.run
    exe=stage/'Launcher.exe'
    run(['g++','-std=c++20','-O2','-fwrapv','src/launcher.cpp','src/md.cpp',
         'vendor/ymfm_opn.cpp','vendor/ymfm_adpcm.cpp','vendor/ymfm_ssg.cpp',stage/'art.o',
         '-s','-Wl,--no-insert-timestamp','-static','-lbcrypt','-lcomdlg32','-lgdi32','-lshell32',
         '-municode','-mwindows','-o',exe],check=True)
    out.mkdir(exist_ok=True,parents=True)
    target=out/'ORNcult-Windows-x64.zip'
    with zipfile.ZipFile(target,'w') as z:
        put(z,'ORNcult/Launcher.exe',exe.read_bytes())
        for name in ['SDL2/LICENSE.txt','libwinpthread/COPYING','libwebp/COPYING']:
            put(z,'ORNcult/runtime/LICENSE-'+name.split('/')[0],(prefix/'share/licenses'/name).read_bytes())
        with tool('python') as py,tool('compiler') as comp:
            put(z,'ORNcult/runtime/LICENSE-Python',py.read('LICENSE.txt'))
            put(z,'ORNcult/runtime/LICENSE-LLVM',comp.read(comp.namelist()[0].split('/')[0]+'/LICENSE.TXT'))
        put(z,'ORNcult/runtime/LICENSE-ymfm',Path('vendor/LICENSE').read_bytes())
        put(z,'ORNcult/runtime/LICENSE-Fusion-Pixel',Path('i18n/Fusion-Pixel-LICENSE.txt').read_bytes())
        text=Path('vendor/z80.h').read_bytes().split(b'zlib/libpng license')[1].split(b'*/')[0]
        put(z,'ORNcult/runtime/LICENSE-Z80',b'zlib/libpng license'+text)
    (out/'SHA256SUMS.txt').write_text(digest(target)+'  '+target.name+'\n',encoding='ascii')
    print(target,target.stat().st_size,digest(target))

if __name__=='__main__':
    if '--link' not in sys.argv: resources()
    if '--prepare' not in sys.argv: launcher()


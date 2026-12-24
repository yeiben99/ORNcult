"""Compile the two verified X68000 program modules into native x64 code."""
from pathlib import Path
from hashlib import sha256
import os, shutil, subprocess, sys
sys.path.insert(0,str(Path(__file__).resolve().parent))
from decode68 import decode

ROOT = Path(__file__).resolve().parent
# ID, guest address, drive, first 1024-byte sector (zero-based), count
MODULES = [
    ("Boot", 0x2000, 0, 0, 1),
    ("Main", 0x50000, 0, 16, 144),
]

def translate(images):
    ops=set()
    declarations, modules = [], []
    with open('build/native.s','w') as f:
        out = lambda s: f.write(s+'\n')
        for name,base,drive,sector,count in MODULES:
            v=images[drive][sector*1024:(sector+count)*1024]+bytes(16)
            n=count*512
            sizes = bytearray(n)
            declarations.append(f'extern "C" const unsigned char sizes{name}[];')
            declarations.append(f'extern "C" Native table{name}[];')
            modules.append(f'{{"{name}",{base},{2*n},{drive},{sector},table{name},sizes{name}}},')
            out(f'.section .rdata,"dr"\n.globl table{name}\ntable{name}:')
            for i in range(n):out(f'.quad L{name}{i}')
            out('.text')
            for i in range(n):
                out(f'L{name}{i}:')
                try:fn,a,b,c,d=decode(v,base,i*2)
                except ValueError:
                    out('jmp invalid')
                    continue
                sizes[i]=d-base-i*2
                ops.add(fn)
                for x,r in zip([a,b,c,d],['ecx','edx','r8d','r9d']):
                    out(f'movl ${x&0xffffffff},%{r}' if x else f'xorl %{r},%{r}')
                out('jmp '+fn)
            out(f'.section .rdata,"dr"\n.globl sizes{name}\nsizes{name}:')
            for i in range(0,n,64):
                out('.byte '+','.join(map(str,sizes[i:i+64])))
    Path('build/functions.inc').write_text(''.join(f'OP({fn[:-1]},{fn[-1]})\n' for fn in sorted(ops)))
    Path('build/map.inc').write_text('\n'.join(declarations+['Module modules[]={']+modules+['};']))


def build(source, target, tool):
    from concurrent.futures import ThreadPoolExecutor
    os.chdir(ROOT)
    target.mkdir(exist_ok=True)
    Path('build').mkdir(exist_ok=True)
    data = source.read_bytes()
    size = 77*16*1024
    if len(data) != 2*size+0x38000:
        raise ValueError('Missing X68000 disks')
    images = [data[:size],data[size:size*2]]
    for image, digest in zip(images, [
            'a5f7a494a7ae6eab1aa133187b07e926932e0fd16fc63557319a11559acd60b3',
            'e3ff5c08b4a193ac4d80cda5ea6fdb57f76384427de16c1bf92fa8cf3c06e822']):
        if sha256(image).hexdigest() != digest:
            raise ValueError('Unsupported disk')
    (target/'disks.bin').write_bytes(data)
    shutil.copyfile('sdk/SDL2.dll', target/'SDL2.dll')
    shutil.copyfile('src/press.bgr', target/'press.bgr')
    os.environ['PATH'] = str(tool)+os.pathsep+str(Path(os.environ['SystemRoot'])/'System32')
    def run(*cmd, **kwargs):
        subprocess.run(cmd, check=True, **kwargs)
    def cc(*args):
        run(tool/'g++.exe','-std=c++20','-O2','-fwrapv','-Isdk/include','-Wno-c23-extensions', *args)
    print('Translating the boot and main modules',flush=True)
    translate(images)
    run(tool/'windres.exe','src/orncult.rc','-O','coff','-o','build/program.res.o')
    units = ['src/ops.cpp','src/opm.cpp','src/md.cpp','vendor/ymfm_opn.cpp',
             'vendor/ymfm_adpcm.cpp','vendor/ymfm_ssg.cpp','build/native.s','tools/howto.cpp']
    def compile_unit(name):
        obj = Path('build')/(Path(name).stem+'.o')
        print(name,flush=True)
        if name.endswith('.s'):
            run(tool/'g++.exe','-c',name,'-o',obj)
        else:
            cc('-c',name,'-o',obj)
        return obj
    with ThreadPoolExecutor(max_workers=min(3,os.cpu_count() or 1)) as workers:
        objects=list(workers.map(compile_unit,units))
    flags = ['-static','-s','-Wl,--no-insert-timestamp','-lbcrypt','sdk/lib/libSDL2.dll.a',
             'sdk/lib/libwebpdemux.a','sdk/lib/libwebpmux.a','sdk/lib/libwebp.a','sdk/lib/libsharpyuv.a']
    game = target/'ThunderForceII.exe'
    cc(*objects,'build/program.res.o', *flags, '-mwindows','-o',game)
    print('Recording both tutorials',flush=True)
    shutil.copyfile('tests/base.txt',target/'opening.keys')
    run(game,'--make-tutorial','opening.keys',cwd=target,timeout=240)
    if (target/'how-to-play.webp').read_bytes()[:4]!=b'RIFF':
        raise ValueError('Missing tutorials')
    print('Ready',flush=True)

if __name__=='__main__':
    build(*(Path(p).resolve() for p in sys.argv[1:]))


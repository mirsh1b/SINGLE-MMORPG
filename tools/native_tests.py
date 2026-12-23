#!/usr/bin/env python3
"""Build the native library once and run independent tests; cache stays in build/."""
import argparse, concurrent.futures, hashlib, os, shlex, subprocess, sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'build/native-tests'
CXX=shlex.split(os.environ.get('CXX','g++'))
BASE=['-std=c++17','-O2','-Wall','-Wextra','-Wpedantic','-I','native/combat']
def run(cmd): subprocess.run(cmd,check=True)
def compile_one(source,flags):
    key='_'.join(source.relative_to(ROOT).with_suffix('').parts)
    obj=OUT/(key+'.o'); dep=OUT/(key+'.d'); stamp=OUT/(key+'.flags')
    args=CXX+BASE+flags
    signature=hashlib.sha256(repr(args).encode()).hexdigest()
    valid=obj.is_file() and dep.is_file() and stamp.is_file() and stamp.read_text()==signature
    if valid:
        parts=dep.read_text().replace('\\\n',' ').partition(':')[2]
        for name in shlex.split(parts):
            ref=Path(name)
            if not ref.is_file() or ref.stat().st_mtime_ns>obj.stat().st_mtime_ns:valid=False;break
    if not valid:
        run(args+['-MMD','-MF',str(dep),'-c',str(source.relative_to(ROOT)),'-o',str(obj)])
        stamp.write_text(signature)
    return obj,not valid
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('tests',nargs='*')
    parser.add_argument('-j',type=int,default=4);cfg=parser.parse_args()
    os.chdir(ROOT);OUT.mkdir(exist_ok=True,parents=True)
    lib=OUT/'libsingle.a'
    src=sorted(p for p in (ROOT/'native').glob('*/*.cpp') if p.parent.name!='extension')
    with concurrent.futures.ThreadPoolExecutor(max(1,min(8,cfg.j))) as pool:
        objs=list(pool.map(lambda p:compile_one(p,['-Werror']),src))
        sources=sorted(ROOT.glob('tests/**/*_test.cpp')) if not cfg.tests else [ROOT/t for t in cfg.tests]
        jobs=list(pool.map(lambda p:compile_one(p,[]),sources))
    inventory='\n'.join(str(p) for p,_ in objs)
    manifest=OUT/'members';changed=not manifest.exists() or manifest.read_text()!=inventory
    if changed or not lib.exists() or any(b for _,b in objs):
        if lib.exists():lib.unlink()
        run(['ar','rcs',str(lib),*[str(p) for p,_ in objs]]);manifest.write_text(inventory)
    for (obj,changed),source in zip(jobs,sources):
        exe=obj.with_suffix('.test')
        if changed or not exe.exists() or exe.stat().st_mtime_ns<lib.stat().st_mtime_ns:run(CXX+[str(obj),str(lib),'-o',str(exe)])
        print(source.relative_to(ROOT),flush=True);run([str(exe)])
    print(f'{len(jobs)} independent native executables passed')
if __name__=='__main__':main()

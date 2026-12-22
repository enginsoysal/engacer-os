"""Consume freshly generated H10 Makefiles using separate Windows host tools."""
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

from h10_guest import (load, save, digest, disk, require, fresh, catalog, read, sha, OUTPUT,
                       SOURCE, MAKE, EXE, PIN, generation, project_files, check_trace)


def verify(folder):
    receipt=load(folder/'verified.json')
    token=generation(receipt)
    src=folder/'CMakeLists.txt'
    require(receipt['project'].encode()==src.read_bytes() and receipt['media']==PIN,'project')
    require(receipt['installed']['executable']==EXE and digest(folder/'serial.log')==receipt['serial'],
            'runtime')
    lines=(folder/'serial.log').read_text(errors='replace').splitlines()
    pid=check_trace('generate',lines,[s for s in lines if s.startswith(
        ('M7_DESKTOP_READY','M8_CPL3_CREATED','M8_JOB_'))],PIN['build'],[3],child=True)
    require(pid==receipt['child'],'pid')
    tree=folder/'tree'
    hashes={p.relative_to(tree).as_posix():digest(p) for p in tree.rglob('*') if p.is_file()}
    require(hashes==receipt['exported'],'tree changed')
    project_files(token,(tree/'Makefile').read_bytes(),(tree/'CMakeCache.txt').read_bytes())
    require(digest(disk(folder))==receipt['final_sha256'],'disk identity')
    with disk(folder).open('rb') as f:
        _,entries=catalog(f)
        require(read(f,entries[SOURCE+'/CMakeLists.txt'])==src.read_bytes(),'source')
        require({k[len(OUTPUT)+1:]:sha(read(f,v)) for k,v in entries.items()
                 if k.startswith(OUTPUT+'/') and v[3]==1}==hashes,'disk export')
        try:
            fresh(entries)
        except ValueError as exc:
            require(str(exc)=='existing output directory','wrong refusal')
        else:
            raise RuntimeError('accepted existing output')
    return token


def build(folder,cmake,make):
    token=verify(folder)
    require(digest(cmake)==EXE and digest(make)==MAKE,'wrong independent tools')
    tree=folder/'tree'
    report=dict(token=token,old_output_rejected=True,cmake=digest(cmake),make=digest(make))
    with tempfile.TemporaryDirectory(dir=folder.parent) as tmp:
        base=Path(tmp).resolve()
        src=base/'fixture'
        out=base/'result'
        require(' ' not in str(base),'use a working path without spaces')
        src.mkdir()
        shutil.copyfile(folder/'CMakeLists.txt',src/'CMakeLists.txt')
        mapping={'C:'+SOURCE:src,'C:'+OUTPUT:out,
                 'C:/Program Files/CMake/mingw32-make.exe':make,
                 'C:/Program Files/CMake':cmake.parent.parent}
        report['path_mapping']={k:str(v) for k,v in mapping.items()}
        for p in tree.rglob('*'):
            q=out/p.relative_to(tree)
            if p.is_dir():
                q.mkdir(parents=True,exist_ok=True)
                continue
            q.parent.mkdir(parents=True,exist_ok=True)
            data=p.read_bytes()
            for old,new in mapping.items():
                for sep in ('/','\\'):
                    pattern=re.escape(old.replace('/',sep).encode())
                    data=re.sub(pattern,lambda m:new.as_posix().replace('/',sep).encode(),data,flags=re.I)
            q.write_bytes(data)
        project_files(token,(out/'Makefile').read_bytes(),(out/'CMakeCache.txt').read_bytes(),
                      source=src,binary=out,command=cmake,tool=make)
        # Reconstruct export order: build system outputs must be newer than their inputs.
        for name in ('Makefile','CMakeFiles/cmake.check_cache'):
            (out/name).touch()
        recipe=out/'CMakeFiles'/(token+'Target.dir')/'build.make'
        original=recipe.read_bytes()
        step=b' -E echo '+token.encode()
        require(original.count(step)==1,'target command')
        def execute(label,target,broken):
            core=[out/'Makefile',out/'CMakeCache.txt',out/'CMakeFiles/Makefile2',
                  out/'CMakeFiles/Makefile.cmake',out/'CMakeFiles/cmake.check_cache',recipe]
            def identity():
                return [(digest(p),p.stat().st_mtime_ns) for p in core]
            before=identity()
            env={k:v for k,v in os.environ.items() if k.upper() not in
                 ('MAKEFLAGS','MAKEFILES','MFLAGS','GNUMAKEFLAGS','MAKELEVEL')}
            result=subprocess.run([str(make),'--trace',target],cwd=out,env=env,timeout=120,
                                  stdout=subprocess.PIPE,stderr=subprocess.STDOUT,
                                  creationflags=subprocess.CREATE_NO_WINDOW)
            (folder/(label+'.log')).write_bytes(result.stdout)
            lines=result.stdout.decode(errors='replace').splitlines()
            report[label]=dict(target=target,exit=result.returncode,output_count=lines.count(token),
                               no_regeneration=identity()==before)
            save(folder/'use.json',report)
            require(identity()==before,'host regenerated build files')
            require(any('Makefile2' in s for s in lines) and any('build.make' in s for s in lines),
                    'missing recursive Make trace')
            if broken:
                require(result.returncode!=0 and token not in lines and
                        b'H10-invalid-operation' in result.stdout,'broken target accepted')
            else:
                require(result.returncode==0 and lines.count(token)==1,'target did not run once')
        execute('named',token+'Target',False)
        recipe.write_bytes(original.replace(step,b' -E H10-invalid-operation '+token.encode()))
        execute('broken',token+'Target',True)
        recipe.write_bytes(original)
        execute('restored','all',False)
    require(verify(folder)==token,'changed source')
    save(folder/'accepted.json',report)
    print(token,report['named'],report['broken'],report['restored'])


if __name__=='__main__':
    build(*(Path(a).resolve(strict=True) for a in sys.argv[1:]))

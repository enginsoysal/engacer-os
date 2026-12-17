"""Read back both sparse images before injecting any probe inputs."""
from helper261204_baseline_qemu import ui
from local_build import require

def copy_sparse(source,suite):
    """Hash holes as zeroes without reading unallocated host regions."""
    import hashlib
    import re
    import subprocess
    size=source.stat().st_size
    folder=ui.q.new_work(suite)
    target=ui.q.sparse_disk(folder/"owned.img",size)
    def transfer(path,output=None):
        ranges=subprocess.check_output(["fsutil","sparse","queryrange",str(path)],
                                        creationflags=subprocess.CREATE_NO_WINDOW)
        spans=re.findall(rb"0x([0-9a-fA-F]+)\s+[^0\r\n]*0x([0-9a-fA-F]+)",ranges)
        require(spans,"No allocated ranges")
        h=hashlib.sha256()
        zeros=bytes(1024**2)
        pos=0
        with path.open("rb") as stream:
            for start,n in [(int(a,16),int(b,16)) for a,b in spans]+[(size,0)]:
                require(pos<=start<=size and n<=size-start,"Invalid sparse ranges")
                while pos<start:
                    length=min(start-pos,len(zeros))
                    h.update(zeros[:length])
                    pos+=length
                stream.seek(start)
                if output:output.seek(start)
                while n:
                    data=stream.read(min(n,len(zeros)))
                    require(data,"short read")
                    h.update(data)
                    if output:output.write(data)
                    n-=len(data)
                    pos+=len(data)
        return h.hexdigest()
    with target.open("r+b") as dst:
        original=transfer(source,dst)
    copied=transfer(target)
    require(original==copied,"clone changed")
    return folder,target,dict(source_sha256=original,clone_sha256=copied,logical_bytes=size,
                              allocated_bytes=ui.module('work9',ui.ROOT/'tests/m6/workspace.py').allocated(target))

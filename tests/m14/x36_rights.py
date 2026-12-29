"""Build the real volume code in temporary storage and challenge each check."""
from pathlib import Path
import tempfile, subprocess
root=Path(__file__).resolve().parents[2]
src=(root/'kernel/storage/volume6.c').read_text('utf8')
cases=[
 ('','',''),
 ('if(denied36(v,n,V6_DENY_WRITE))','if(0)','writes==before'),
 ('if(denied36(v,n,V6_DENY_READ))','if(0)','v6_read(v,"/z"'),
 ('if(denied36(v,i,V6_DENY_WRITE)&&','if(0&&','v6_remove_tree11'),
 ('if(!b->kind)set_bits36','if(0)set_bits36','v6_remove(v,"/z"'),
 ('if(mask&~3u)','if(0)','v6_set_denied36(v,"/y"'),
 ('if(changed>=0)set_bits36','if(0)set_bits36','v6_put(v,"/a/x"'),
]
with tempfile.TemporaryDirectory() as d:
    p=Path(d)
    for i,(old,new,needle) in enumerate(cases):
        if old and old not in src:
            raise ValueError(old)
        (p/'volume.c').write_text(src.replace(old,new,1))
        subprocess.run(['clang','-DENGINE_M14','-DENGINE_M11','-DENGINE_M8','-DENGINE_M7',
                        '-I',root/'include','-O1',root/'tests/m14/x36_rights.c',
                        'volume.c','-o','test.exe'],cwd=p,check=True)
        r=subprocess.run([p/'test.exe'],capture_output=True,text=True,timeout=60)
        if r.returncode != int(i!=0) or needle not in r.stdout:
            raise RuntimeError(i,r)
        print(i,r.stdout.strip(),flush=True)

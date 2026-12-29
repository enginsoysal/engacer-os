"""Exercise the actual private module name conversion with independent inputs."""
import hashlib, tempfile, subprocess, random
from pathlib import Path
src=Path('include/engine/winmodtemp36.h').read_text()
rng=random.Random(3611)
trial=['#include "subject.h"', '#include <string.h>', 'int main(void){ char out[512];']
for i in range(12):
    user='/Users/U'+rng.randbytes(5).hex()
    prod='/Applications/Windows/'+rng.randbytes(12).hex()
    directory=prod+'/.Engacer/Temp/'+hashlib.sha256(user.encode()).hexdigest()[:32]
    suffix='/'+rng.randbytes(8).hex()+'/lib.dll'
    path=directory+suffix
    expected=('C:'+user+'/AppData/Temp'+suffix).replace('/','\\\\')
    n=len(expected.replace('\\\\','\\'))
    for p,r,u,c,code in [(path,prod,user,n+1,1),(path,prod,user,n,206),(path,prod,user,0,206),
                        (path,prod,user+'x',512,0),(path,prod[:-1],user,512,0),
                        (directory+'0'+suffix,prod,user,512,0),(directory,prod,user,512,0),
                        (path.replace('/Temp/','/TempOther/'),prod,user,512,0)]:
        trial.append(f'if(module_temp_alias36("{p}","{r}","{u}",out,{c})!={code})return 1;')
        if code==1:trial.append(f'if(strcmp(out,"{expected}"))return 1;')
trial.append('return 0;}')
with tempfile.TemporaryDirectory() as work:
    w=Path(work)
    (w/'host.c').write_text('\n'.join(trial))
    for before,after in [('', ''),('return 206','return 0'),('if(*p!=','if(0&&*p!='),('>>4','>>3')]:
        if before and src.count(before)!=1:raise ValueError(before)
        (w/'subject.h').write_text(src.replace(before,after))
        exe=w/'trial.exe'
        subprocess.run(['clang','-Iinclude','-O1',w/'host.c','runtime/sha256.c','-o',exe],check=True)
        result=subprocess.run([exe])
        if result.returncode!=int(bool(before)):raise RuntimeError(before,result)
        print('Rejected '+before if before else '96 cases passed')

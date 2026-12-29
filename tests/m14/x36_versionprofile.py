"""Check profile selection and version encoding. QEMU must verify the live guest."""
from pathlib import Path
import tempfile,sys,json,subprocess
sys.path.insert(0,str(Path('tools/build').resolve()))
import distro
root=Path('distros')
def load(p):
    return distro.load(p,desktop=True,standard_apps=True,windows=True)
base=root/'engacer-desktop-m14-stage14.json'
new=root/'engacer-m14-api10.json'
p=json.loads(new.read_bytes())
default=json.loads(base.read_bytes())
if p!={**default,'windows_api_profile':'10.0'}:raise ValueError('profile drift')
if 'windows_api_profile' in load(base) or load(new)['windows_api_profile']!='10.0':raise ValueError('selection')
with tempfile.TemporaryDirectory(dir=root) as work:
    f=Path(work)/'test.json'
    for value in (None,True,10,{},['10.0'],'10.0 ','99.0','6.1'):
        f.write_text(json.dumps({**default,'windows_api_profile':value}))
        try:load(f)
        except ValueError as exc:
            if value=='6.1' or 'Windows API profile' not in str(exc):raise
        else:
            if value!='6.1':raise RuntimeError('invalid profile accepted')
    print('Legacy default, two explicit profiles and seven invalid inputs checked')
with tempfile.TemporaryDirectory() as work:
    exe=Path(work)/'check.exe'
    src=Path(work)/'check.c'
    src.write_text('''#include <stdint.h>
#include <stdio.h>
#include <engine/winshared36.h>
int main(void){
 uint32_t buf[72]={284};
 version_profile148(buf,284,284);
 printf("%u %u %u %u %u",buf[1],buf[2],buf[3],buf[4],win_version36());
 return 0;
}
''')
    for flags,(major,minor,build) in (([],(6,1,7601)),(['-DENGINE_WIN_API_10'],(10,0,19045))):
        subprocess.run(['clang','-Iinclude',*flags,src,'-o',exe],check=True)
        words=list(map(int,subprocess.check_output([exe]).split()))
        if words!=[major,minor,build,2,(build<<16)+(minor<<8)+major]:raise ValueError(words)
        print(words)

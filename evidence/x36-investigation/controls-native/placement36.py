from pathlib import Path
import tempfile,subprocess
fixture=Path(__file__).with_name('place36.c')
src=Path('kernel/desktop/window.c').read_bytes()
with tempfile.TemporaryDirectory() as work:
    for mutant in (False,True):
        c=Path(work)/'window.c'
        key=b'return place_window(m,token,r,1);'
        if src.count(key)!=1:raise RuntimeError('unexpected placement implementation')
        c.write_bytes(src.replace(key,key.replace(b',1);',b',0);')) if mutant else src)
        exe=Path(work)/'placement.exe'
        subprocess.run(['clang','-DENGINE_M9','-DENGINE_M92','-std=c17','-Wall','-Wextra','-Werror','-Iinclude',c,fixture,'-o',exe],check=True)
        result=subprocess.run([exe],timeout=10)
        if result.returncode!=(3 if mutant else 0):raise RuntimeError(result.returncode)
        print('lost short window rejected' if mutant else '1100 heights and stale handle verified')


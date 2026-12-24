"""Run from the X17 checkout after preparing inputs and recording the exact ISO pin."""
from pathlib import Path
import sys,json,subprocess,concurrent.futures
w=Path(__file__).resolve().parent
if not __debug__:raise RuntimeError('No -O')
def run(*a):subprocess.run([sys.executable,'-u','-B',*a],check=True)
fixtures=json.loads((w/'fixtures.json').read_bytes())
def trial(name):
    if name=='seven':
        f=Path('third_party/7zip/7z2606-x64.msi')
        digest='6dc822569e777d9a3ecd5ffcbc22b55600af87e6c5d9810a64e8566cf5a4af9f'
    else:
        f=w/'inputs'/(name+'.msi')
        digest=fixtures[name]['sha256']
    run(w/'trial.py',f,digest,name)
if __name__=='__main__':
    if len(sys.argv)>1:
        selected=sys.argv[1:]
    else:
        run(w/'base.py')
        selected=['ordered', 'unresolved', 'seven', 'firefox', 'none', 'path', 'invalid', 'name', 'extract', 'late', 'thunderbird']
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        list(pool.map(trial,selected))
    if len(sys.argv)==1:run(w/'compare.py')

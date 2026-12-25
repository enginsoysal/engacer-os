from pathlib import Path
import subprocess as sp,sys,concurrent.futures
w=Path(__file__).resolve().parent
def run(script,*args):
    sp.run([sys.executable,'-u','-B',w/script,*args],check=True)
if __name__=='__main__':
    run('media.py')
    if len(sys.argv)==1: run('base.py')
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        list(pool.map(lambda name: run('trial.py',name),sys.argv[1:] or ['a','b']))

"""Run from X20 checkout, after generating test inputs and pinning the media."""
from pathlib import Path
import sys,json,subprocess,concurrent.futures
w=Path(__file__).resolve().parent
if not __debug__:raise RuntimeError('No -O')
def run(*a):subprocess.run([sys.executable,'-u','-B',*a],check=True)
trials=['alpha','beta','truncated','overlap','badimport','badreloc','alpha-plain','beta-plain']
def trial(name):run(w/'trial.py',name)
if __name__=='__main__':
    if len(sys.argv)>1:selected=sys.argv[1:]
    else:
        run(w/'base.py')
        selected=trials
    with concurrent.futures.ThreadPoolExecutor(2) as pool:
        list(pool.map(trial,selected))

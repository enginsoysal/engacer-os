"""Mutate copies of actual H09a observations. Never change a guest disk."""
import sys
import tempfile
from pathlib import Path
from shutil import copyfile
from h09a_check import get,save,latency,recovery,require


def run(root):
    errors={}
    with tempfile.TemporaryDirectory() as tmp:
        tmp=Path(tmp)
        for name in ('baseline','recover','again'):
            (tmp/name).mkdir()
            for f in (root/name).iterdir():
                if f.name=='disk' or f.suffix in ('.json','.jsonl','.log'):
                    copyfile(f,tmp/name/f.name)
        def reject(name,relative,change,reason):
            path=tmp/relative
            obj=get(path)
            change(obj)
            save(path,obj)
            try:
                if relative.startswith('baseline/'):
                    latency(tmp/'baseline')
                else:
                    recovery(tmp)
            except ValueError as exc:
                require(str(exc)==reason,'unexpected rejection '+str(exc))
                errors[name]=reason
            else:
                raise RuntimeError('accepted '+name)
            finally:
                copyfile(root/relative,path)
        def miss(row):
            target,=[x['stats'] for x in row['devices'] if x.get('device')=='target']
            target['wr_operations']+=1
        reject('missing write','baseline/after-stats.json',miss,'coverage wr')
        reject('injection','baseline/args.json',lambda row:row.append('blkdebug'),'media')
        reject('wrong result','baseline/observation.json',
               lambda row:row['serial_terminal'].update(code=1117),'terminal')
        reject('missing recovery action','recover/actions.json',
               lambda row:row['selected'].remove(12002),'recovery path')
        reject('changed cache','recover/pre.json',lambda row:row['items'].clear(),'H09 source')
        reject('changed disk','recover/post.json',lambda row:row.update(disk='0'*64),'disk')
        reject('retry possible','again/actions.json',lambda row:row['selected'].append(12001),
               'retry available')
        require(latency(tmp/'baseline')==get(root/'baseline-checked.json'),'latency replay')
        require(recovery(tmp)==get(root/'recover-checked.json'),'recovery replay')
    save(root/'negative.json',errors)
    print(errors)


if __name__=='__main__':
    run(Path(sys.argv[1]))

"""Measure real guest block requests, without blkdebug, on X10."""
import sys
import json
from pathlib import Path
from h08_trial import require, save, run, now
from h09_ahci import Probe


class Latency(Probe):
    def __init__(self):
        self.options={}

    def configure(self,vm):
        i,=[i for i,arg in enumerate(vm.args) if arg.startswith('ide-hd,') and 'drive=target' in arg]
        vm.args[i]+=',id=measure'

    def sample(self,g,out,elapsed):
        device,=[d for d in g.qmp('query-blockstats') if d.get('device')=='target']
        with (out/'stats.jsonl').open('a') as f:
            print(json.dumps(dict(utc=now(),elapsed=elapsed,stats=device['stats'])),file=f)

    def capture(self,g,out,label):
        require(not any('blkdebug' in a for a in g.args),'unexpected injection')
        if label=='before':
            cuts=[us*1000 for us in (10,25,50,100,250,500,1000,2000,5000,10000,
                                     20000,50000,100000,250000,500000,900000,990000,
                                     1000000,1100000,1500000,2000000,3000000)]
            g.qmp('block-latency-histogram-set',{'id':'measure','boundaries':cuts})
        save(out/(label+'-stats.json'),dict(utc=now(),devices=g.qmp('query-blockstats')))
        super().capture(g,out,label)


if __name__=='__main__':
    require(__debug__,'enable assertions')
    run(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[3:],Latency())

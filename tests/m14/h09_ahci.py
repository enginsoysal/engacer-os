"""Observe the installed X10 kernel under a single delayed QEMU write."""
import struct
import sys
from pathlib import Path
from h08_trial import run, now, require, save, ui


class Probe:
    def __init__(self,sector,delay):
        self.options=dict(fault={'event':'write_aio','iotype':'write','errno':0,
                                 'sector':sector,'delay-ns':delay,'once':True})
        link=Path('dist/EngacerOS-M14LOCAL-installed-kernel.map').read_text()
        require('59ef40           59ef40       e0     1                 controllers' in link
                and '59d528           59d528        8     1                 ticks' in link,'map')

    def capture(self,g,out,label):
        raw=ui.memory(g,0x59ef40,56)
        hba,_,_,table,_,bdf,irq,dead=struct.unpack('<5QIII4x',raw)
        require(hba and 0<table<512*1024**2 and irq in (0,1),'controller layout')
        fis=ui.memory(g,table,20)
        save(out/(label+'.json'),dict(utc=now(),raw=raw.hex(),fis=fis.hex(),table=table,
            bdf=bdf,irq=irq,dead=dead,ticks=int.from_bytes(ui.memory(g,0x59d528,8),'little'),
            opcode=fis[2],sector=int.from_bytes(fis[4:7]+fis[8:11],'little'),count=fis[12],
            options=self.options))


if __name__=='__main__':
    require(__debug__,'enable assertions')
    run(Path(sys.argv[1]).resolve(),Path(sys.argv[2]).resolve(),sys.argv[5:],
        Probe(int(sys.argv[3]),int(sys.argv[4])))

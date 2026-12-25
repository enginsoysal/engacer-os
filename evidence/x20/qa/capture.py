"""Read-only page table walk and complete mapped-image snapshots via QMP."""
import re
def capture(g,ui,at,out,log):
    status=g.qmp('query-status')
    assert status['status']=='debug' and not status['running'],status
    regs=g.qmp('human-monitor-command',{'command-line':'info registers -a'})
    rip=[int(x,16) for x in re.findall('RIP=([a-fA-F0-9]+)',regs)]
    cr3s=[int(x,16) for x in re.findall('CR3=([a-fA-F0-9]+)',regs)]
    assert at in rip
    meta={'breakpoint':at,'rip':rip,'cr3s':cr3s,'status':status}
    rows=[line.split() for line in log.splitlines() if line.startswith('PE32_MAP ')]
    if not rows:return meta
    _,pid,base,preferred,entry,size,root=rows[0]
    root=int(root,16)
    def readphys(address,length):
        assert address>0 and address+length<=512*1024**2
        data=ui.memory(g,address,length)
        assert len(data)==length
        return data
    tables={}
    for va in [0x40000000,*range(int(base,16),int(base,16)+int(size,16),4096)]:
        table=root
        entries=[]
        for shift in (39,30,21,12):
            slot=table+8*((va>>shift)&511)
            val=int.from_bytes(readphys(slot,8),'little')
            entries.append([slot,val])
            assert val&1 and not val&128
            table=val&0xffffffffff000
        target=f'page-{va:08x}.bin'
        (out/target).write_bytes(readphys(table,4096))
        tables[target]=entries
    meta['tables']=tables
    return meta

"""Correlate serial, independent disk observations and physical RAM on X10."""
import json
from pathlib import Path
import struct
import sys
from h08_trial import sha, terminal, require, save, BUILD, CMAKE_SHA


def check(folder):
    def get(name):
        return json.loads((folder/(name+'.json')).read_bytes())
    row,obs=get('result'),get('observation')
    before,after=get('before'),get('after')
    args=get('args')
    fault=json.loads(args[args.index('-blockdev')+1])['file']['inject-error']
    require(fault==[before['options']['fault']]==[after['options']['fault']],'QEMU rule')
    rule=fault[0]
    require(rule['errno']==0 and rule['event']=='write_aio' and rule['iotype']=='write'
            and rule['once'] and rule['delay-ns']>0,'delay only')
    require(row['inputs']['iso']=='6cb0daf72802204b7c4645ac38a4b5ea45ab0536749f051b6011ca60fa9713ff'
            and row['inputs']['msi']==CMAKE_SHA and row['inputs']['disk']==row['clone']['clone_sha256']
            and not row.get('observer_error'),'input')
    raw=(folder/'serial.log').read_bytes()
    log=raw[row['install_offset']:].decode(errors='replace')
    require(sha(raw)==obs['log_sha256'] and ('M7_DESKTOP_READY build='+BUILD).encode() in raw
            and terminal(log)==row['result']==obs['serial_terminal'] and row['result']['code']==1117,
            'guest did not report 1117')
    marker='M45_AHCI_CONTROLLER_QUARANTINED status=0x0000000000000004'
    require(obs['quarantine']==[4] and log.count(marker)==1
            and log.index('M8_CPL3_CREATED')<log.index(marker)<log.index('M142_ROOT_EXIT'),'sequence')
    for data,dead in ((before,0),(after,1)):
        c=struct.unpack('<5QIII4x',bytes.fromhex(data['raw']))
        require(c[3]==data['table']==before['table'] and c[5]==before['bdf'] and c[6:]==(1,dead),
                'AHCI state')
    fis=bytes.fromhex(after['fis'])
    lba=int.from_bytes(fis[4:7]+fis[8:11],'little')
    require(fis[:3]==b'\x27\x80\x35' and lba<=rule['sector']<lba+fis[12],'wrong ATA command')
    require(obs['msi_unchanged'] and not obs['controls']['product.bin'] and
            not obs['present_at_target'] and not obs['bad_crc'],'disk state')
    return dict(code=row['result']['code'],status=4,irq=1,sector=lba,sectors=fis[12],
                delay_ns=rule['delay-ns'],staged=obs['staged'],controls=obs['controls'])


if __name__=='__main__':
    folder=Path(sys.argv[1])
    result=check(folder)
    save(folder/'checked.json',result)
    print(result)

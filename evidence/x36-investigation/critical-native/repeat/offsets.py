from pathlib import Path
import subprocess,re,sys,json,hashlib
w=Path(__file__).parent
repo=Path(sys.argv[1])
obj=repo/'build/m14-native/kernel_windows8_process-kernel.o'
def dwarf(*args):return subprocess.check_output(['llvm-dwarfdump',*args,obj],text=True)
def shape(typ,*fields):
    offset=re.search(r'DW_AT_type\s*\((0x[0-9a-f]+)',dwarf('--name='+typ))[1]
    raw=dwarf('--debug-info='+offset,'--show-children')
    result={'size':int(re.search(r'DW_AT_byte_size\s*\((0x[0-9a-f]+)',raw)[1],16)}
    for f in fields:result[f]=int(re.search(r'DW_AT_name\s*\("'+f+r'"\).*?DW_AT_data_member_location\s*\((0x[0-9a-f]+)',raw,re.S)[1],16)
    return result
t=shape('thread142','state','generation')
space=shape('private_space142','threads')
assert t==dict(size=0x630,state=0x2e0,generation=0x2e4) and space['threads']==0xb900
s=(repo/'kernel/windows8/process.c').read_text()
assert 'enum {T142_FREE,T142_READY,T142_SLEEP,T142_PARK,' in s
record=dict(thread=t,space=space,park=3,objectSHA=hashlib.sha256(obj.read_bytes()).hexdigest())
print(record)
if '--save' in sys.argv:(w/'offsets.json').write_text(json.dumps(record,indent=2))
else:assert json.loads((w/'offsets.json').read_bytes())==record

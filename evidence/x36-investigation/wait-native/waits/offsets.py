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
t=shape('thread142','state','generation','wait_count')
space=shape('private_space142','threads')

s=(repo/'kernel/windows8/process.c').read_text()
assert 'enum {T142_FREE,T142_READY,T142_SLEEP,T142_PARK,T142_SUSPENDED,T142_EXITED,T142_OBJECT,' in s
record=dict(thread=t,space=space,object_wait=6,objectSHA=hashlib.sha256(obj.read_bytes()).hexdigest())
print(record)
if '--save' in sys.argv:(w/'offsets.json').write_text(json.dumps(record,indent=2))
else:assert json.loads((w/'offsets.json').read_bytes())==record

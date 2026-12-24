"""Run from X17 source root. Exercise production capture on independent MSI observations.
Only the sequence frame is synthesized here. QEMU separately reads, sorts and checks the real MSI tables.
"""
from pathlib import Path
import tempfile,subprocess,sys,ctypes as c,os,json,re,hashlib
source=Path('user/windows8/msi-plan147.c').read_text(encoding='utf8')
fixtures=json.loads(Path(sys.argv[1]).read_bytes())
adapter=r'''
static w8_mailbox mailbox={.command=W8_PREVIEW};
w8_mailbox *const job8=&mailbox;
void print8(const char*s){fail8(s);}
__declspec(dllexport) unsigned snapshot(msia_action147 *rows,unsigned n,const char**pairs,unsigned np,
 void (*observe)(unsigned,const char*,const char*)){
 msia_plan147 p={0};
 p.actions=rows;p.action_count=n;
 p.properties=(msip_session147){.alloc=allocate_plan147,.release=release_plan147};
 active_plan147=&p;
 for(unsigned i=0;i<np;i++)if(msip_set147(&p.properties,pairs[2*i],pairs[2*i+1]))fail8("property setup");
 exe_step147 *steps=calloc8(n,sizeof(*steps));
 if(!steps)fail8("allocation");
 unsigned count=capture_exes147(&p,steps);
 for(unsigned i=0;i<count;i++){
  const msia_action147 *a=steps[i].action;
  observe(a->sequence,a->name,steps[i].arguments);
  free8(steps[i].arguments);
 }
 free8(steps);msip_destroy147(&p.properties);active_plan147=0;
 return count;
}
'''
adapter+='\n'+next(x for x in Path('user/windows8/runtime.c').read_text().splitlines() if x.startswith('int case8('))+'\n'
class Row(c.Structure):
 _fields_=[(s,c.c_char_p) for s in ('name','condition','source','target')]+[('kind',c.c_uint),('sequence',c.c_uint)]
live={}
@c.CFUNCTYPE(c.c_void_p,c.c_void_p,c.c_size_t)
def alloc(_,n):
 b=c.create_string_buffer(n)
 live[c.addressof(b)]=b
 return c.addressof(b)
@c.CFUNCTYPE(None,c.c_void_p,c.c_void_p)
def free(_,p):
 if p not in live:os._exit(5)
 del live[p]
@c.CFUNCTYPE(None,c.c_char_p)
def fail(msg):
 print(msg,flush=True)
 os._exit(2)
@c.CFUNCTYPE(None,c.c_uint,c.c_char_p,c.c_char_p)
def observe(seq,name,args):actual.append((seq,name.decode(),args.decode()))
def trial(lib,key):
 f=fixtures[key]
 props=f['properties']
 pairs=[s.encode() for k,v in props.items() for s in (k,v)]
 rows=[Row(b'InstallInitialize',b'',b'',b'',0,1500)]
 for name,cond,seq in f['sequence']:
  kind,src,target=f['actions'][name][:3]
  rows.append(Row(name.encode(),cond.encode(),src.encode(),target.encode(),int(kind),int(seq)))
 rows.append(Row(b'InstallFinalize',b'',b'',b'',0,6600))
 actual.clear()
 n=lib.snapshot((Row*len(rows))(*rows),len(rows),(c.c_char_p*len(pairs))(*pairs),len(props),observe)
 if n!=len(actual) or live:raise RuntimeError('observation or cleanup')
 expected=[]
 if key!='none':
  seq,name={'path':(1603,'RunInstallDirPath'),'name':(1602,'RunInstallDirName'),'extract':(1601,'RunExtractOnly'),'late':(1601,'RunExtractOnly'),'ordered':(1601,'RunExtractOnly')}.get(key,(1604,'RunInstallNoDir'))
  expected.append((seq,name,re.sub(r'\[([A-Z_]+)\]',lambda m:props[m[1]],f['actions'][name][2])))
 if key=='ordered':expected.append((1606,'CheckAfterCapture','/check=__DEFAULT__'))
 return actual==expected
actual=[]
changes=[
 ('original','','',None),
 ('ignore false','if(condition==MSIC_FALSE147)continue;','if(0)continue;','none'),
 ('skip assignment','require147(!msip_set147(&plan->properties,a->source,formatted),','require147(1,','ordered'),
 ('overwrite capture','memcpy(copy,formatted,bytes);','memset(copy,0,bytes);','path'),
 ('wrong sequence','steps[count++]=(exe_step147){a,copy};','steps[count++]=(exe_step147){plan->actions,copy};','ordered')]
with tempfile.TemporaryDirectory() as d:
 d=Path(d)
 def compile_obj(path):
  obj=d/(path.stem+'.obj')
  subprocess.run(['clang','--target=x86_64-pc-windows-msvc','-O2','-Wall','-Wextra','-Werror','-ffreestanding','-fno-builtin','-fno-stack-protector','-mno-stack-arg-probe','-Iinclude','-Iuser/windows8','-c',path,'-o',obj],check=True)
  return obj
 common=[compile_obj(Path(p)) for p in ['user/windows8/msi_db.c','user/windows8/msi-cost147.c','runtime/sha256.c','tests/m14/plan147_host.c']]
 for i,(label,old,new,bad) in enumerate(changes):
  if old and source.count(old)!=1:raise ValueError(label)
  src=d/f'capture{i}.c'
  src.write_text((source.replace(old,new) if old else source)+'\n'+adapter)
  dll=src.with_suffix('.dll')
  subprocess.run(['lld-link','/dll','/noentry','/nodefaultlib','/out:'+str(dll),*common,compile_obj(src)],check=True)
  lib=c.CDLL(str(dll))
  lib.init147(alloc,free,fail)
  try:
   for key in ([bad] if bad else ['firefox','thunderbird','path','name','extract','late','ordered','none']):
    match=trial(lib,key)
    if match==bool(bad):raise ValueError((label,key))
    print(label,key,[(n,a,len(v),hashlib.sha256(v.encode()).hexdigest()) for n,a,v in actual] if not bad else 'rejected')
  finally:
   import _ctypes
   _ctypes.FreeLibrary(lib._handle)


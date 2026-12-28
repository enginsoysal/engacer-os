"""Test the production buffer contract in isolation. No guest or loader simulated."""
from pathlib import Path
import tempfile,subprocess
header=Path('include/engine/winmodule36.h').read_text('utf8')
trial=r'''
#include <stdio.h>
#include <string.h>
int main(void){
 unsigned checks=0;
 for(unsigned wide=0;wide<2;wide++)for(unsigned n=1;n<512;n++){
  unsigned sizes[]={0,1,n-1,n,n+1,n+2,UINT32_MAX};
  for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++){
   uint16_t data[516],expected[516];
   memset(data,0x63,sizeof(data));memset(expected,0x63,sizeof(expected));
   unsigned cap=sizes[i],size=wide?2:1,bytes=999;
   memset((char*)data+size*n,0,size);
   memset((char*)expected+size*n,0,size);
   if(cap&&cap<=n)memset((char*)expected+size*(cap-1),0,size);
   unsigned got=module_result36(data,wide,n,cap,&bytes);
   if(got!=(cap>n?n:cap)||bytes!=size*(cap>n?n+1:cap)||memcmp(data,expected,sizeof(data))){
    puts("mismatch");return 1;
   }
   checks++;
  }
 }
 printf("%u\n",checks);
 return 0;
}
'''
mutations=[
 ('truncate result','length:capacity;', 'length:capacity-1;'),
 ('zero length','*bytes=0;', '*bytes=1;'),
 ('wide stride','wide?2u:1u','wide?1u:1u'),
 ('byte stride','wide?2u:1u','wide?2u:2u'),
 ('missing NUL','length+1:capacity','length:capacity'),
 ('wide overwrite','uint16_t*)text)[used-1]','uint16_t*)text)[used]'),
 ('narrow overwrite','char*)text)[used-1]','char*)text)[used]'),
]
with tempfile.TemporaryDirectory() as work:
 for i,(label,old,new) in enumerate([('reference',None,None)]+mutations):
  if old and header.count(old)!=1:raise ValueError(old)
  source=header.replace(old,new) if old else header
  (Path(work)/'trial.c').write_text('#include <stdint.h>\n'+source+trial)
  exe=Path(work)/'trial.exe'
  subprocess.run(['clang','-O2','-Wall','-Wextra','-Werror','trial.c','-o',exe],cwd=work,check=True)
  result=subprocess.run([exe],capture_output=True,text=True)
  if (result.returncode,result.stdout.strip())!=((1,'mismatch') if i else (0,'7154')):
   raise RuntimeError(label,result)
  print('rejected' if i else 'original',label,result.stdout.strip())

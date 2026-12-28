"""Compile the PE32 adapter against a request recorder. No guest or disk."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
calls = (root / "kernel/windows8/pe32_calls1410.inc").read_text()
adapter = calls[calls.index("static uint32_t pe32_registry1410("):calls.index('#include "pe32_exception1410.inc"')]
types = "\n".join(line for line in (root / "include/engine/windows8.h").read_text().splitlines()
                  if line.endswith((" w8_registry_request143;", " w8_registry_result143;")))
prefix = """
#include <stdint.h>
#include <string.h>
enum {X86_REG_OPEN1410,X86_REG_CREATE1410,X86_REG_QUERY1410,X86_REG_SET1410,
      X86_REG_CLOSE1410,X86_DELKEY36,X86_DELVALUE36,X86_ENUMKEY36,X86_ENUMVALUE36};
static unsigned words[16], op, access, closes, calls, failure;
static w8_registry_request143 req;
static int user8(uint64_t a,void *v,unsigned n,int write){
 if(a>=16||!a||n!=4)return 1;
 if(write)memcpy(words+a,v,4);else memcpy(v,words+a,4);
 return 0;
}
static unsigned registry_close143(uint64_t h){closes+=h==91;return 0;}
static int64_t registry_request1410(unsigned code,w8_registry_request143 r,w8_registry_result143 *out){
 ++calls;req=r;op=code;
 if(code==1){access=r.access;out->handle=91;return 0;}
 if(code==7){out->name_units=9;out->type=3;out->bytes=35;}
 return -(int64_t)failure;
}
"""
checks = """
#define EXPECT(id,x) if(!(x))return id
int main(void){
 uint32_t a[]={13,71,2,3,0,5,6,7};
 words[3]=11;words[7]=19;failure=234;
 EXPECT(1,pe32_registry1410(X86_ENUMVALUE36,a)==234&&op==7&&req.index==71&&req.root==13);
 EXPECT(2,req.name_capacity==11&&req.name_output==2&&req.bytes==19&&req.data==6);
 EXPECT(3,words[3]==9&&words[5]==3&&words[7]==35&&!closes);
 calls=0;a[4]=1;
 EXPECT(4,pe32_registry1410(X86_ENUMVALUE36,a)==87&&!calls);
 a[4]=0;a[7]=0;
 EXPECT(5,pe32_registry1410(X86_ENUMVALUE36,a)==87&&!calls);
 a[7]=17;
 EXPECT(6,pe32_registry1410(X86_ENUMVALUE36,a)==998&&!calls);
 failure=259;a[0]=0x80000001u;
 EXPECT(7,pe32_registry1410(X86_ENUMKEY36,a)==259&&op==9&&req.root==91&&access==8);
 EXPECT(8,req.name_capacity==3&&req.index==71&&req.name_output==2&&closes==1);
 failure=5;
 EXPECT(9,pe32_registry1410(X86_DELVALUE36,a)==5&&op==6&&access==2&&req.name==71&&closes==2);
 EXPECT(10,pe32_registry1410(X86_DELKEY36,a)==5&&op==10&&req.root==a[0]);
 a[1]=0;
 EXPECT(11,pe32_registry1410(X86_DELKEY36,a)==87);
 a[0]=0x80000002u;a[6]=0;a[7]=0;failure=0;
 EXPECT(12,!pe32_registry1410(X86_ENUMVALUE36,a)&&op==7&&access==1&&closes==3);
 return 0;
}
"""
mutations = [
 ("", "", 0),
 ("request.index=args[1]", "request.index=0", 1),
 ("request.data=args[6]", "request.data=0", 2),
 ("status==-234", "status==-235", 3),
 ("!args[3]||args[4]||", "!args[3]||0||", 4),
 ("(args[6]&&!args[7])", "0", 5),
 ("&request.bytes,4,0)))return 998", "&request.bytes,4,0)))return 87", 6),
 ("values?7:9", "values?7:6", 7),
 ("request.name_capacity=args[3]", "request.name_capacity=0", 8),
 ("remove?6:", "remove?9:", 9),
 ("registry_request1410(10,", "registry_request1410(6,", 10),
 ("if(!request.name)return 87;", "", 11),
 ("values?1u:8u", "values?8u:8u", 12),
]
with tempfile.TemporaryDirectory() as work:
    for old, new, expected in mutations:
        if old and adapter.count(old)!=1:
            raise ValueError(old)
        source = "#include <stdint.h>\n"+types+"\n"+prefix+adapter.replace(old,new)+checks
        Path(work,"probe.c").write_text(source)
        subprocess.run(["clang","-Werror","-std=c11","probe.c","-o","probe.exe"],cwd=work,check=True)
        status = subprocess.run([str(Path(work,"probe.exe"))],timeout=10).returncode
        if status != expected:
            raise ValueError((old,expected,status))
        print("detected" if expected else "production",status,old)
print("Actual adapter, recorded operations with simulated user memory and registry responses.")

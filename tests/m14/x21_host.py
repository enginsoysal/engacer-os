"""X21 host checks, from source root with Python 3 and clang.
Uses actual FS descriptor, dispatch hooks, PE32 start and TID initialization
code. Simulates CPU instructions, scheduling, address spaces, ASCII command
conversion and preceding PE load (including thunk and SEH installation). Does NOT enter ring 3 or prove isolation.
"""
from pathlib import Path
import tempfile, hashlib, subprocess

def read(name):
    p = Path("kernel")/name
    print(name, hashlib.sha256(p.read_bytes()).hexdigest())
    return p.read_text()

def replace(s,old,new):
    if s.count(old)!=1:
        raise ValueError("snippet mismatch: "+old)
    return s.replace(old,new)

def portion(s,start,end):
    return s[s.index(start):s.index(end,s.index(start))]

api = read("windows8/pe32_apis1410.inc")
fs = read("windows8/pe32_thread21.inc")
proc = read("windows8/process.c")
intr = read("arch/x86_64/interrupts.c")
for old,new in [
 ('__asm__ volatile("sgdt %0":"=m"(table));','table.base=(uintptr_t)gdt;'),
 ('__asm__ volatile("movw %%fs,%0":"=rm"(saved->selector));','saved->selector=selector;'),
 ('__asm__ volatile("rdmsr":"=a"(saved->low),"=d"(saved->high):"c"(0xc0000100u));','saved->low=(uint32_t)fsbase;saved->high=(uint32_t)(fsbase>>32);'),
 ('__asm__ volatile("movw %0,%%fs"::"r"((uint16_t)0x43):"memory");','selector=0x43;fsbase=decode(gdt[8]);'),
 ('__asm__ volatile("movw %0,%%fs"::"rm"(saved->selector):"memory");','selector=saved->selector;fsbase=0;'),
 ('__asm__ volatile("wrmsr"::"a"(saved->low),"d"(saved->high),"c"(0xc0000100u):"memory");','fsbase=((uint64_t)saved->high<<32)|saved->low;')]:
    fs=replace(fs,old,new)
prefix = r"""
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define ENGINE_M14
#include <engine/windows8.h>
#include <engine/winpe32_1410.h>
#define W8_PE32_IMAGE1410 0x41000000u
#define serial_text(x) ((void)(x))
#define serial_hex(x) ((void)(x))
#define CHECK(c,label) do { if(!(c)){puts(label);return 1;} } while(0)
static uint64_t gdt[CPU_GDT_SLOTS],fsbase;
static uint16_t selector;
static uint32_t decode(uint64_t e){
 return ((e>>16)&65535u)|(((e>>32)&255)<<16)|((e>>56)<<24);
}
static struct {unsigned generation;uint64_t teb,low,top,committed_stack_low;} threads142[3];
static struct space {unsigned compat_x86,compat_image36,compat_size36,compat_headers36,seal_mask36;struct {unsigned start,end;} compat_data36[32];} space,*spaces142[]={&space};
typedef struct space private_space142;
static unsigned current142,active_space142;
static struct {unsigned process_id;char startup_command[64];} input8;
static uint8_t stackbytes[65536],tebbytes[4096],pebbytes[4096],cmdbytes[4096],argbytes[8192];
static unsigned maps,writes,failmap,failwrite;
static uint64_t lo,hi,teb_start;
static unsigned map8(uint64_t base,uint64_t size,unsigned flags){
 if(++maps==failmap||flags!=3)return 1;
 if(maps==1&&size<=sizeof(stackbytes)){lo=base;hi=lo+size;return 0;}
 if(maps==2&&size==4096){teb_start=base;return 0;}
 if(maps==3&&size==4096&&base==0x5fe01000)return 0;
 if(maps==4&&size==4096&&base==0x5fc00000)return 0;
 if(maps==5&&size==8192&&base==0x5fa00000)return 0;
 return 1;
}
static unsigned user8(uint64_t va,void *src,unsigned n,unsigned write){
 if(++writes==failwrite||!write)return 1;
 if(va>=lo&&va+n<=hi)memcpy(stackbytes+(va-lo),src,n);
 else if(va>=teb_start&&va+n<=teb_start+4096)memcpy(tebbytes+(va-teb_start),src,n);
 else if(va>=0x5fe01000&&va+n<=0x5fe02000)memcpy(pebbytes+(va-0x5fe01000),src,n);
 else if(va>=0x5fc00000&&va+n<=0x5fc01000)memcpy(cmdbytes+(va-0x5fc00000),src,n);
 else if(va>=0x5fa00000&&va+n<=0x5fa02000)memcpy(argbytes+(va-0x5fa00000),src,n);
 else return 1;
 return 0;
}
static uint32_t word(uint8_t *p){uint32_t x;memcpy(&x,p,4);return x;}
""" + portion(read("windows8/pe32_1410.inc"),"static inline uint32_t pe32_base36","static inline unsigned pe32_map1410") + r"""
static unsigned pe32_reviewed36(const char*s,win_pe32_image1410*i){(void)s;(void)i;return 0;}
static unsigned pe32_parse_file1410(const char*s,win_pe32_image1410*i){
 memset(i,0,sizeof(*i));i->entry=0x1234;i->bytes=0x3000;i->preferred=0x400000;i->directories[5].bytes=12;return *s=='x';
}
#define length8(s) ((unsigned)strlen(s))
static unsigned decode_utf8_143(const char*s,unsigned length,unsigned*at,uint32_t*c){
 if(*at>=length)return 0;
 *c=(uint8_t)s[(*at)++];return *c<128;
}
static unsigned encode_utf16_143(uint32_t c,uint16_t*out,unsigned n,unsigned*used){
 if(*used>=n||c>127)return 0;
 out[(*used)++]=(uint16_t)c;return 1;
}
"""
setup = """
static uint64_t start_ip,start_sp,teb_address,stack_top,stack_low;
static unsigned code_selector;
static unsigned start(int parent){
 int compat_x86=1;unsigned reviewed36=0;const char *source="x";
 maps=writes=0;
 memset(stackbytes,0,sizeof(stackbytes));memset(tebbytes,0,sizeof(tebbytes));
""" + portion(proc," if(pe32_start1410"," }else") + portion(proc," threads142[0].teb=teb_address"," current142=cursor142=0;") + portion(proc," if(compat_x86){\n  uint32_t tid=","#endif") + """
 return 0;
failure:return 1;
}
static int dispatch(unsigned compat,unsigned slot,uint32_t address){
 space.compat_x86=compat;current142=slot;threads142[slot].teb=address;
 selector=0x10;fsbase=UINT64_C(0xabcdeffc01234567);
""" + portion(proc," fs_state21 saved_fs=","#endif") + """
 if(compat){
  CHECK(selector==0x43 && fsbase==address,"dispatch FS");
  CHECK((gdt[8]&UINT64_C(0x00ffff000000ffff))==UINT64_C(0x0040f30000000fff),"descriptor");
 }else CHECK(selector==0x10&&!gdt[8]&&fsbase==UINT64_C(0xabcdeffc01234567),"x64 peer");
""" + portion(proc," if(i386)leave_fs21"," #endif" if " if(i386)leave_fs21(&saved_fs);\n #endif" in proc else "#endif") + """
 CHECK(!gdt[8],"slot cleanup");
 CHECK(selector==0x10&&fsbase==UINT64_C(0xabcdeffc01234567),"FS restore");
 return 0;
}
"""
trials = """
int main(void){
 input8.process_id=517;
 strcpy(input8.startup_command,"demo 739");
 threads142[0].generation=87;
 CHECK(!start(0)&&writes==15&&start_ip==0x41001234,"standalone");
 for(failmap=1;failmap<=5;failmap++)CHECK(start(1)!=0,"failed mapping");
 failmap=0;
 for(failwrite=1;failwrite<=15;failwrite++)CHECK(start(1)!=0,"failed write");
 failwrite=0;
 CHECK(!start(1),"start");
 CHECK(maps==5&&writes==15&&teb_start==0x5fe00000&&hi==0x5ff00000&&lo==hi-65536,"backing");
 CHECK(threads142[0].committed_stack_low==lo&&threads142[0].low==lo&&threads142[0].top==hi,"committed");
 CHECK(start_ip==0x41001234&&start_sp==hi-4&&code_selector==0x3b&&word(stackbytes+65532)==0x40000ff0,"entry");
 CHECK(word(tebbytes)==UINT32_MAX&&word(tebbytes+4)==hi&&word(tebbytes+8)==lo,"stack bounds");
 CHECK(word(tebbytes+24)==teb_start&&word(tebbytes+32)==517,"self and PID");
 CHECK(word(tebbytes+48)==0x5fe01000&&word(pebbytes+8)==0x41000000,"PEB link");
 CHECK(word(pebbytes+0xa4)==6&&word(pebbytes+0xa8)==1&&word(pebbytes+0xac)==7601&&word(pebbytes+0xb0)==2,"PEB version");
 CHECK(!strcmp((char*)cmdbytes,"demo 739")&&word(argbytes+4)==2&&word(argbytes+16)==0,"arguments");
 CHECK(word(tebbytes+36)==0x40005700,"thread ID");
 for(unsigned i=0;i<9;i++)CHECK(tebbytes[1024+2*i]==input8.startup_command[i]&&!tebbytes[1025+2*i],"command");
 uint32_t v=1;
 CHECK(!user8(lo,&v,4,1)&&user8(lo-4,&v,4,1)&&user8(hi,&v,4,1),"edge");
 gdt[7]=UINT64_C(0x00cffa000000ffff);
 for(unsigned i=0;i<128;i++){
  uint32_t address=i?((i*2654435761u)&~4095u):0x5fe00000;
  if(dispatch(1,i%3,address)||dispatch(0,0,address))return 1;
  CHECK(gdt[7]==UINT64_C(0x00cffa000000ffff),"code slot");
 }
 puts("matched");return 0;
}
"""
# Take the post-load memory setup directly. Image loading, return stubs
# and SEH mappings are tested by guest boots and are outside this model.
start_after_load=(portion(api,"static __attribute__((noinline)) unsigned pe32_command36",
                          " if(pe32_map1410(source,&image)")+
                  " if("+api[api.index("map8(PE32_STACK1410-PE32_STACK_BYTES1410"):])
source=(portion(intr,"#define CPU_GDT_SLOTS","#define USER_COMPAT_CODE32")+prefix+fs+
        portion(proc,"static uint64_t thread_token142(","\n")+"\n"+
        portion(api,"#define PE32_THUNKS1410","enum {")+start_after_load+portion(read("windows8/pe32_args36.inc"),"#include","static unsigned args_environment36")+setup+trials)
mutants=[
 ("PEB link","teb[12]=PE32_PEB36","teb[12]=PE32_PEB36+4"),
 ("PEB version","peb_version36(PE32_PEB36+0xa4)","peb_version36(PE32_PEB36+0xa8)"),
 ("backing","PE32_STACK1410-PE32_STACK_BYTES1410,PE32_STACK_BYTES1410,3","PE32_STACK1410-16384,16384,3"),
 ("committed","threads142[0].committed_stack_low=stack_low;","threads142[0].committed_stack_low=stack_top-16384;"),
 ("thread ID","teb_address+0x24","teb_address+0x28"),
 ("stack bounds","teb[2]=PE32_STACK1410-PE32_STACK_BYTES1410","teb[2]=PE32_STACK1410-16384"),
 ("entry","code_selector=0x3b","code_selector=0x1b"),
 ("dispatch FS","(teb>>24)","(teb>>25)"),
 ("dispatch FS","threads142[current142].teb","threads142[0].teb"),
 ("descriptor","*saved->entry=UINT64_C(0x0040f30000000fff)","*saved->entry=UINT64_C(0x0040f30000000ffe)"),
 ("slot cleanup","*saved->entry=0;","*saved->entry=1;"),
 ("FS restore","(uint64_t)saved->high<<32","(uint64_t)saved->high<<31"),
 ("failed write","return user8(*stack,&returning,sizeof(returning),1);","user8(*stack,&returning,sizeof(returning),1);return 0;"),
]
with tempfile.TemporaryDirectory() as tmp:
    d=Path(tmp)
    for i,(wanted,old,new) in enumerate([("matched",None,None)]+mutants):
        (d/"host.c").write_text(replace(source[:-len(trials)],old,new)+trials if old else source)
        subprocess.run(["clang","-I",str(Path("include").resolve()),"-Wall","-Wextra","-Werror","-O2","-D_CRT_SECURE_NO_WARNINGS","host.c","-o",f"trial{i}.exe"],cwd=d,check=True)
        result=subprocess.run([str(d/f"trial{i}.exe")],cwd=d,text=True,capture_output=True)
        if result.returncode!=int(bool(i)) or result.stdout.strip()!=wanted:
            raise RuntimeError((i,wanted,result))
        if i:
            print("detected",i,wanted,old)
        else:
            print("entry, stack, command, identity, standalone launch, two map and four write errors checked")
            print("128 simulated i386 and 128 x64 dispatches matched")
print("CPU, OS mappings, PE preflight, ASCII conversion and scheduling simulated. No guest executed.")

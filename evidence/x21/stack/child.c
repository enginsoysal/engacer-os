typedef unsigned short Wide;
__declspec(dllimport) void __stdcall ExitProcess(unsigned);
__declspec(dllimport) unsigned __stdcall GetCurrentProcessId(void);
__declspec(dllimport) const Wide* __stdcall GetCommandLineW(void);
__declspec(dllimport) unsigned __stdcall GetStdHandle(int);
__declspec(dllimport) int __stdcall WriteFile(unsigned,const void*,unsigned,unsigned*,void*);
#if KIND!=3
static volatile unsigned key=0x9e3779b9u;
#endif
/* Keep calculation and entry separate so a debugger can distinguish image entry points. */
__declspec(noinline) __declspec(code_seg(".text$a")) static unsigned calculate(unsigned input){
  unsigned result=input;
#if KIND==1
  for(unsigned i=1;i<=29;i++)result=(result*1664525u+1013904223u)^(key+i);
#elif KIND==2
  for(unsigned i=1;i<=19;i++)result=((result<<7)|(result>>25))+(i^key);
#endif
  return result;
}
__declspec(code_seg(".text$b")) void entry(void){
  unsigned teb,pid,tid,sp,top,limit;
  __asm__ volatile("movl %%fs:0x18,%0":"=r"(teb));
  __asm__ volatile("movl %%fs:0x20,%0":"=r"(pid));
  __asm__ volatile("movl %%fs:0x24,%0":"=r"(tid));
  __asm__ volatile("movl %%fs:0x04,%0":"=r"(top));
  __asm__ volatile("movl %%fs:0x08,%0":"=r"(limit));
  __asm__ volatile("movl %%esp,%0":"=r"(sp));
  unsigned input=0;
  const Wide* cmd=GetCommandLineW();
  while(*cmd && *cmd!=' ')++cmd;
  if(!*cmd)ExitProcess(81);
  ++cmd;
  for(unsigned i=0;i<8;i++){
    unsigned x=cmd[i];
    if(x>='0'&&x<='9')x-='0';
    else if(x>='a'&&x<='f')x=x-'a'+10;
    else ExitProcess(82);
    input=input*16+x;
  }
  unsigned result=calculate(input);
  unsigned values[]={GetCurrentProcessId(),teb,pid,tid,sp,top,limit,input,result};
  char text[84];text[0]='X';
  for(unsigned i=0;i<9;i++){
    text[1+9*i]=' ';
    for(unsigned j=0;j<8;j++)text[2+i*9+j]="0123456789abcdef"[(values[i]>>(28-4*j))&15];
  }
  text[82]='\n';
  unsigned n=0;
  if(!WriteFile(GetStdHandle(-11),text,83,&n,0)||n!=83)ExitProcess(83);
#if KIND==3
  __asm__ volatile("movl $1,%%esp; pushl %%eax" ::: "memory");
#endif
  ExitProcess(result);
}



typedef unsigned short W;
typedef unsigned long long Handle;
__declspec(dllimport) unsigned GetCurrentDirectoryA(unsigned,char *);
__declspec(dllimport) unsigned GetCurrentDirectoryW(unsigned,W *);
__declspec(dllimport) unsigned GetSystemWindowsDirectoryA(char *,unsigned);
__declspec(dllimport) unsigned GetSystemWindowsDirectoryW(W *,unsigned);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(Handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) void ExitProcess(unsigned);
static int exact(const char *n,const W *w,unsigned count){
 for(unsigned i=0;i<=count;++i)if((unsigned char)n[i]!=w[i])return 0;
 return 1;
}
void entry(void);
void *volatile relocation=&entry;
void entry(void){
 char b[512]; W w[512]; unsigned wrote=0;
 unsigned x=GetCurrentDirectoryW(512,w), size=GetCurrentDirectoryA(0,0);
 if(!x||size!=x+1||GetCurrentDirectoryA(size,b)!=x||!exact(b,w,x))ExitProcess(81);
 b[0]='G';
 if(GetCurrentDirectoryA(size-1,b)!=size||b[0]!='G')ExitProcess(82);
 x=GetSystemWindowsDirectoryW(w,512);
 if(!x||GetSystemWindowsDirectoryA(b,512)!=x||!exact(b,w,x))ExitProcess(83);
 static const char message[]="M14_ANSI_DIRECTORY_PASS\n";
 if(!WriteFile(GetStdHandle((unsigned)-11),message,sizeof(message)-1,&wrote,0)||
    wrote!=sizeof(message)-1)ExitProcess(84);
 ExitProcess(0);
}

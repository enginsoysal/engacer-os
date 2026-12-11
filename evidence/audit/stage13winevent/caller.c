typedef unsigned long long Handle;
typedef unsigned short Wide;
typedef int (*Initialize)(Handle,Handle *);
typedef int (*Release)(Handle);
__declspec(dllimport) Handle LoadLibraryW(const Wide *);
__declspec(dllimport) void *GetProcAddress(Handle,const char *);
__declspec(dllimport) unsigned GetModuleFileNameW(Handle,Wide *,unsigned);
__declspec(dllimport) Handle CreateFileW(const Wide *,unsigned,unsigned,void *,unsigned,unsigned,Handle);
__declspec(dllimport) int CloseHandle(Handle);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(Handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
static void report(const char *label,unsigned value) {
 char line[]="WINUSB_INIT_?=00000000\n";
 line[12]=*label;
 const char *digits="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[14+i]=digits[(value>>(28-4*i))&15];
 unsigned written;
 WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0);
}
void entry(void) {
 Handle module=LoadLibraryW(L"winusb.dll");
 if(!module)ExitProcess(1);
 Initialize init=(Initialize)GetProcAddress(module,"WinUsb_Initialize");
 Release release=(Release)GetProcAddress(module,"WinUsb_Free");
 if(!init||!release)ExitProcess(2);
 Wide image[512];
 if(!GetModuleFileNameW(0,image,512))ExitProcess(3);
 Handle invalid=0;
 report("I",init(~0ull,&invalid)?0:GetLastError());
 for(unsigned i=0;i<2;++i){
  Handle file=CreateFileW(image,0x80000000u,1,0,3,i?0x40000080u:128u,0);
  if(file==~0ull)ExitProcess(4);
  Handle usb=0;
  if(init(file,&usb)){release(usb);ExitProcess(5);}
  report(i?"A":"S",GetLastError());
  CloseHandle(file);
 }
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;

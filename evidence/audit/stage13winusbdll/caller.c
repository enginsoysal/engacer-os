typedef unsigned long long Handle;
__declspec(dllimport) Handle LoadLibraryW(const wchar_t *);
__declspec(dllimport) void *GetProcAddress(Handle,const char *);
__declspec(dllimport) unsigned GetLastError(void);
__declspec(dllimport) Handle GetStdHandle(unsigned);
__declspec(dllimport) int WriteFile(Handle,const void *,unsigned,unsigned *,void *);
__declspec(dllimport) __declspec(noreturn) void ExitProcess(unsigned);
void entry(void) {
 Handle module=LoadLibraryW(L"winusb.dll");
 unsigned status=module?0:GetLastError();
 if(module&&(!GetProcAddress(module,"WinUsb_Initialize")||
             !GetProcAddress(module,"WinUsb_ReadPipe")||
             !GetProcAddress(module,"WinUsb_WritePipe"))) status=127;
 char line[]="WINUSB_DLL_STATUS=00000000\n";
 const char *digits="0123456789abcdef";
 for(unsigned i=0;i<8;i++)line[18+i]=digits[(status>>(28-4*i))&15];
 unsigned written;
 WriteFile(GetStdHandle((unsigned)-11),line,sizeof(line)-1,&written,0);
 ExitProcess(0);
}
void *volatile relocation_anchor=(void*)entry;

/* ANSI and Unicode entry points share kernel objects and process state. */
static HANDLE MS f_CreateMutexA(void *security,int owned,const char *name){
 WCHAR wide[96];
 if(name&&!sync_name_a142(name,wide))return 0;
 return f_CreateMutexW(security,owned,name?wide:0);
}
static HANDLE MS f_OpenEventA(unsigned access,int inherit,const char *name){
 WCHAR wide[96];
 if(name&&!sync_name_a142(name,wide))return 0;
 return f_OpenEventW(access,inherit,name?wide:0);
}
static HANDLE MS f_OpenFileMappingA(unsigned access,int inherit,const char *name){
 WCHAR wide[96];
 if(name&&!sync_name_a142(name,wide))return 0;
 return f_OpenFileMappingW(access,inherit,name?wide:0);
}
static int MS f_WaitNamedPipeA(const char *name,unsigned timeout){
 if(!name){last8(87);return 0;}
 int n=f_MultiByteToWideChar(0,0,name,-1,0,0);
 if(!n)return 0;
 WCHAR *wide=alloc8((size_t)n*sizeof(WCHAR));
 if(!wide){last8(8);return 0;}
 int ok=f_MultiByteToWideChar(0,0,name,-1,wide,n)&&f_WaitNamedPipeW(wide,timeout);
 unsigned error=f_GetLastError();free8(wide);last8(error);
 return ok;
}
static int MS f_GetComputerNameW(WCHAR *out,unsigned *cap){
 int ok=f_GetComputerNameExW(0,out,cap);
 if(!ok&&f_GetLastError()==234)last8(111);
 return ok;
}
static int ansi_result36(const WCHAR *text,char *out,unsigned *cap,unsigned short_error){
 int n=f_WideCharToMultiByte(0,0,text,-1,0,0,0,0);
 if(n<=0)return 0;
 if((unsigned)n>*cap){
  if(short_error==234)*cap=(unsigned)n;
  last8(short_error);return 0;
 }
 if(!out){last8(87);return 0;}
 if(!f_WideCharToMultiByte(0,0,text,-1,out,n,0,0))return 0;
 *cap=(unsigned)n-1;return 1;
}
static int MS f_GetComputerNameExA(unsigned kind,char *out,unsigned *cap){
 WCHAR text[256];unsigned units=256;
 if(!cap){last8(87);return 0;}
 return f_GetComputerNameExW(kind,text,&units)&&ansi_result36(text,out,cap,234);
}
static int MS f_QueryFullProcessImageNameA(HANDLE process,unsigned flags,char *out,unsigned *cap){
 WCHAR text[512];unsigned units=512;
 if(!cap||!out){last8(87);return 0;}
 return f_QueryFullProcessImageNameW(process,flags,text,&units)&&ansi_result36(text,out,cap,122);
}

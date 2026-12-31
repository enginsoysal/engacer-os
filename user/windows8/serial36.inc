static int serial_name36(const WCHAR*s){
 if(!s)return 0;
 if(s[0]=='\\'&&s[1]=='\\'&&s[2]=='.'&&s[3]=='\\')s+=4;
 return (s[0]|32)=='c'&&(s[1]|32)=='o'&&(s[2]|32)=='m'&&s[3]=='2'&&!s[4];
}
static int serial_control36(HANDLE h,unsigned op,void*value){
 if(!serial_handle36(h)){last8(6);return 0;}
 int64_t r=(int64_t)sys8(W8_SYS_UART36,op,h,(uintptr_t)value,0,0);
 if(r<0){last8((unsigned)-r);return 0;}return 1;
}
static int MS f_GetCommState(HANDLE h,void*p){return serial_control36(h,2,p);}
static int MS f_SetCommState(HANDLE h,void*p){return serial_control36(h,3,p);}
static int MS f_GetCommTimeouts(HANDLE h,void*p){return serial_control36(h,4,p);}
static int MS f_SetCommTimeouts(HANDLE h,void*p){return serial_control36(h,5,p);}
static int serial_transfer36(HANDLE h,void*buffer,unsigned bytes,unsigned*done,void*overlap,unsigned writing){
 if(!done||sys8(W8_SYS_ACCESS,(uintptr_t)done,4,2,0,0)){last8(87);return 0;}
 *done=0;if(overlap){last8(50);return 0;}
 unsigned t[5];if(!f_GetCommTimeouts(h,t))return 0;
 uint64_t start=f_GetTickCount64(),last=start;
 unsigned interval=writing?0:t[0],mult=t[writing?3:1],constant=t[writing?4:2];
 unsigned first_only=interval==UINT32_MAX&&mult==UINT32_MAX&&constant;
 uint64_t total=first_only?constant:(uint64_t)mult*bytes+constant;
 unsigned offset=0;
 while(offset<bytes){
  unsigned want=bytes-offset;if(want>128)want=128;
  int64_t n=(int64_t)sys8(W8_SYS_UART36,writing?7:6,h,(uintptr_t)buffer+offset,want,0);
  if(n<0){last8((unsigned)-n);return 0;}
  uint64_t now=f_GetTickCount64();
  if(n){offset+=(unsigned)n;*done=offset;last=now;}
  if(offset==bytes||(total&&now-start>=total)||(first_only&&offset))break;
  if(!n){
   if((interval==UINT32_MAX&&!mult&&!constant)||(offset&&interval&&now-last>=interval))break;
   sys8(W8_SYS_SLEEP,1,0,0,0,0);
  }
 }
 return 1;
}

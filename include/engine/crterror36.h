#pragma once
/* Both ABIs use the same ASCII diagnostic, including the CRT error number. */
static unsigned crt_message36(unsigned error,char message[128]){
 static const char *const details[]={
  [2]="floating point support not loaded",
  [8]="not enough space for arguments",
  [9]="not enough space for environment",
  [16]="not enough space for thread data",
  [17]="unexpected multithread lock error",
  [18]="unexpected heap error",
  [19]="unable to open console device",
  [24]="not enough space for the exit table",
  [25]="pure virtual function call",
  [26]="not enough space for stdio initialization",
  [27]="not enough space for lowio initialization",
  [28]="unable to initialize heap",
  [30]="CRT not initialized",
  [31]="CRT initialized more than once",
  [32]="not enough space for locale information",
  [33]="managed code called from native initialization",
  [34]="incorrect CRT loading"
 };
 const char *detail=error<sizeof(details)/sizeof(*details)?details[error]:0;
 const char *parts[]={"\r\nruntime error",0,"\r\n- ",detail,"\r\n"};
 char code[]={' ','R','6','0',(char)('0'+error/10),(char)('0'+error%10),0};
 parts[1]=code;
 unsigned n=0;
 for(unsigned i=0;i<5;++i){
  if(!detail&&i>0&&i<4)continue;
  for(unsigned j=0;parts[i][j]&&n<127;++j)message[n++]=parts[i][j];
 }
 message[n]=0;
 return n;
}

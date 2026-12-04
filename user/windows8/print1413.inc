/* Explicit IPPS queues and raw PDF documents use the native spooler. */
static int64_t print_call1413(unsigned operation,HANDLE printer,const void *data,unsigned bytes){
 int64_t result=(int64_t)sys8(W8_SYS_PRINT1413,operation,printer,(uintptr_t)data,bytes,0);
 if(result<0)last8((unsigned)-result);
 return result;
}

static int MS f_OpenPrinterW(const WCHAR *name,HANDLE *result,const void *defaults){
 if(!name||!result){last8(87);return 0;}
 *result=0;
 if(defaults){last8(50);return 0;}
 char uri[1024];
 unsigned i=0;
 while(i<sizeof(uri)&&name[i]){
  if(name[i]<33||name[i]>126){last8(1801);return 0;}
  uri[i]=(char)name[i];
  ++i;
 }
 if(i==sizeof(uri)){last8(1801);return 0;}
 uri[i]=0;
 int64_t handle=print_call1413(W8_PRINT_OPEN1413,0,uri,0);
 if(handle<0)return 0;
 *result=(HANDLE)handle;
 return 1;
}

typedef struct {
 const WCHAR *document,*output,*datatype;
} print_doc1413;

static unsigned MS f_StartDocPrinterW(HANDLE printer,unsigned level,const print_doc1413 *doc){
 if(level!=1||!doc||!doc->document){last8(87);return 0;}
 if(doc->output||!doc->datatype||doc->datatype[0]!='R'||doc->datatype[1]!='A'||
    doc->datatype[2]!='W'||doc->datatype[3]){last8(1804);return 0;}
 int64_t job=print_call1413(W8_PRINT_START1413,printer,0,0);
 return job<0?0:(unsigned)job;
}
static int MS f_WritePrinter(HANDLE printer,const void *buffer,unsigned bytes,unsigned *written){
 if(!written||(!buffer&&bytes)){last8(87);return 0;}
 *written=0;
 int64_t count=print_call1413(W8_PRINT_WRITE1413,printer,buffer,bytes);
 if(count<0)return 0;
 *written=(unsigned)count;
 return 1;
}
static int MS f_EndDocPrinter(HANDLE printer){
 if(print_call1413(W8_PRINT_END1413,printer,0,0)<0)return 0;
 for(;;){
  int64_t result=print_call1413(W8_PRINT_RESULT1413,printer,0,0);
  if(result!=1)return result==0;
  f_Sleep(20);
 }
}
static int MS f_AbortPrinter(HANDLE printer){return !print_call1413(W8_PRINT_ABORT1413,printer,0,0);}
static int MS f_ClosePrinter(HANDLE printer){return !print_call1413(W8_PRINT_CLOSE1413,printer,0,0);}

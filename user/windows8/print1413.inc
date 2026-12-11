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
 unsigned length=0;
 while(length<128&&doc->document[length])++length;
 if(length==128){last8(206);return 0;}
 int64_t job=print_call1413(W8_PRINT_START1413,printer,doc->document,(length+1)*sizeof(WCHAR));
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
static int64_t wait_print1413(HANDLE printer){
 for(;;){
  int64_t result=print_call1413(W8_PRINT_RESULT1413,printer,0,0);
  if(result!=1)return result;
  f_Sleep(20);
 }
}
static int MS f_EndDocPrinter(HANDLE printer){
 return print_call1413(W8_PRINT_END1413,printer,0,0)>=0&&wait_print1413(printer)==0;
}

typedef struct {
 unsigned id;
 WCHAR *printer,*machine,*user,*document,*datatype,*status_text;
 unsigned status,priority,position,total_pages,pages_printed;
 uint16_t submitted[8];
} print_info1413;

static int MS f_GetJobW(HANDLE printer,unsigned id,unsigned level,void *output,unsigned size,unsigned *needed){
 if(!needed||level!=1||!id){last8(87);return 0;}
 w8_print_metadata1413 data={0};
 if(print_call1413(W8_PRINT_METADATA1413,printer,&data,id)<0)return 0;
 WCHAR queue[1024];
 if(utf8_to16(data.queue,queue,1024)<0){last8(1113);return 0;}
 static const WCHAR raw[]={ 'R','A','W',0 };
 unsigned queue_bytes=(wlen8(queue)+1)*sizeof(WCHAR);
 unsigned title_bytes=(wlen8(data.title)+1)*sizeof(WCHAR);
 *needed=sizeof(print_info1413)+queue_bytes+title_bytes+sizeof(raw);
 if(size<*needed||!output){last8(122);return 0;}
 if(print_call1413(W8_PRINT_QUERY1413,printer,0,id)<0)return 0;
 int64_t state=wait_print1413(printer);
 if(state<0)return 0;
 /* IPP pending, held, processing, stopped, canceled, aborted, completed. */
 static const unsigned flags[]={0x1000,1,16,2,256,2,128|0x1000};
 if(state<3||state>9){last8(1117);return 0;}
 print_info1413 info={0};
 WCHAR *strings=(WCHAR *)((uint8_t *)output+sizeof(info));
 info.printer=strings;
 memcpy(strings,queue,queue_bytes);
 strings+=queue_bytes/sizeof(WCHAR);
 info.document=strings;
 memcpy(strings,data.title,title_bytes);
 strings+=title_bytes/sizeof(WCHAR);
 info.datatype=strings;
 memcpy(strings,raw,sizeof(raw));
 info.id=id;
 info.status=flags[state-3];
 memcpy(output,&info,sizeof(info));
 return 1;
}

static int MS f_SetJobW(HANDLE printer,unsigned id,unsigned level,const void *info,unsigned command){
 if(level||info||!id){last8(87);return 0;}
 if(command!=5){last8(50);return 0;} /* JOB_CONTROL_DELETE */
 return print_call1413(W8_PRINT_DELETE1413,printer,0,id)>=0&&wait_print1413(printer)==0;
}
static int MS f_AbortPrinter(HANDLE printer){return !print_call1413(W8_PRINT_ABORT1413,printer,0,0);}
static int MS f_ClosePrinter(HANDLE printer){return !print_call1413(W8_PRINT_CLOSE1413,printer,0,0);}

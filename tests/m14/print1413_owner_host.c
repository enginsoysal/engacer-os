/* Compile the production Winspool broker with separate Windows process spaces. */
#include <engine/base.h>
#include <engine/printing/transport1413.h>
#include <engine/windows8.h>

#define SPACES142 2
static unsigned active_space142;
static struct {uint64_t process_id;} input8;
static _Alignas(4096) uint8_t pages[2][4096];
static unsigned allocated,operation_seen;
static uint64_t active_owner;
static uint32_t remote_seen;

uint64_t page_alloc(void){
 for(unsigned i=0;i<2;++i)if(!(allocated&(1u<<i))){allocated|=1u<<i;return (uintptr_t)pages[i];}
 return 0;
}
void page_free(uint64_t address){for(unsigned i=0;i<2;++i)if(address==(uintptr_t)pages[i])allocated&=~(1u<<i);}
static unsigned length8(const char *text){unsigned i=0;while(text[i])++i;return i;}
static void copy8(char *out,const char *in,unsigned cap){
 unsigned i=0;while(i+1<cap&&in[i]){out[i]=in[i];++i;}out[i]=0;
}
static unsigned user8(uint64_t addr,void *out,unsigned bytes,unsigned write){
 if(!addr)return 1;
 if(write)memcpy((void *)(uintptr_t)addr,out,bytes);
 else memcpy(out,(const void *)(uintptr_t)addr,bytes);
 return 0;
}
static unsigned string8(uint64_t addr,char *out,unsigned cap){
 const char *input=(const char *)(uintptr_t)addr;
 for(unsigned i=0;i<cap;++i){out[i]=input[i];if(!out[i])return 0;}
 return 1;
}
unsigned ipp1413_start(uint64_t owner,const char *printer,unsigned operation,uint32_t request_id,
                      uint32_t job_id,const char *format,const char *job_name,uint64_t document_bytes,
                      ipp1413_read_document read_document,void *context){
 (void)printer;(void)format;
 if(active_owner||!request_id)return 1;
 if(operation==IPP1413_PRINT_JOB){
  char prefix[5];
  if(!job_name||memcmp(job_name,"Audit",6)||document_bytes!=5||!read_document||read_document(context,0,prefix,sizeof(prefix))||
     memcmp(prefix,"%PDF-",5))return 1;
 }
 active_owner=owner;
 operation_seen=operation;
 remote_seen=job_id;
 return 0;
}
unsigned ipp1413_status(uint64_t owner,ipp1413_reply *reply){
 if(!active_owner||owner!=active_owner)return IPP1413_IDLE;
 if(reply)*reply=(ipp1413_reply){.job_id=71,.job_state=9,.status_code=0};
 return IPP1413_COMPLETE;
}
void ipp1413_release(uint64_t owner){if(active_owner==owner)active_owner=0;}

#include "../../kernel/windows8/unicode143.inc"
#include "../../kernel/windows8/print1413.inc"

__declspec(dllexport) unsigned print_owner1413(void){
 const uint16_t title[]={'A','u','d','i','t',0};
 w8_print_metadata1413 metadata;
 const char uri[]="ipps://printer.test/ipp/print";
 input8.process_id=11;
 int64_t first=printer_call1413(W8_PRINT_OPEN1413,0,(uintptr_t)uri,0);
 if(first<=0)return 1;
 int64_t job=printer_call1413(W8_PRINT_START1413,first,(uintptr_t)title,sizeof(title));
 if(job<=0||printer_call1413(W8_PRINT_WRITE1413,first,(uintptr_t)"%PDF-",5)!=5||
    printer_call1413(W8_PRINT_END1413,first,0,0)||printer_call1413(W8_PRINT_RESULT1413,first,0,0)||
    allocated!=1)return 2;
 active_space142=1;
 input8.process_id=12;
 int64_t second=printer_call1413(W8_PRINT_OPEN1413,0,(uintptr_t)uri,0);
 if(second<=0||second==first)return 3;
 if(printer_call1413(W8_PRINT_QUERY1413,first,0,job)!=-6||
    printer_call1413(W8_PRINT_DELETE1413,first,0,job)!=-6)return 4;
 if(printer_call1413(W8_PRINT_QUERY1413,second,0,job)!=-87||
    printer_call1413(W8_PRINT_DELETE1413,second,0,job)!=-87)return 5;
 release_printer1413();
 active_space142=0;
 input8.process_id=11;
 if(printer_call1413(W8_PRINT_METADATA1413,first,(uintptr_t)&metadata,job)||
    memcmp(metadata.title,title,sizeof(title))||memcmp(metadata.queue,uri,sizeof(uri)))return 12;
 if(printer_call1413(W8_PRINT_QUERY1413,first,0,job)||operation_seen!=IPP1413_GET_JOB_ATTRIBUTES||
    remote_seen!=71||printer_call1413(W8_PRINT_RESULT1413,first,0,0)!=9)return 6;
 if(printer_call1413(W8_PRINT_DELETE1413,first,0,job)||operation_seen!=IPP1413_CANCEL_JOB||
    remote_seen!=71||printer_call1413(W8_PRINT_RESULT1413,first,0,0))return 7;
 if(printer_call1413(W8_PRINT_QUERY1413,first,0,job)!=-87||
    printer_call1413(W8_PRINT_METADATA1413,first,(uintptr_t)&metadata,job)!=-87)return 8;
 if(printer_call1413(W8_PRINT_START1413,first,(uintptr_t)title,sizeof(title))<=0||
    printer_call1413(W8_PRINT_WRITE1413,first,(uintptr_t)"%PDF-",5)!=5||
    printer_call1413(W8_PRINT_END1413,first,0,0))return 9;
 if(printer_call1413(W8_PRINT_ABORT1413,first,0,0)||active_owner||allocated!=1||
    printer_call1413(W8_PRINT_START1413,first,(uintptr_t)title,sizeof(title))!=-170||
    printer_call1413(W8_PRINT_RESULT1413,first,0,0)!=-995||
    printer_call1413(W8_PRINT_RESULT1413,first,0,0)!=-87||
    printer_call1413(W8_PRINT_START1413,first,(uintptr_t)title,sizeof(title))<=0)return 10;
 release_printer1413();
 return active_owner||allocated?11:0;
}

#include "../../user/windows8/msi-plan147.h"
static w8_mailbox mailbox={.command=W8_PREVIEW};
w8_mailbox *const job8=&mailbox;
void print8(const char*msg){fail8(msg);}
__declspec(dllexport) unsigned cabinet(const char *name,void **result){
 msi8_stream_reader r;
 if(!msi8_open_stream(name,&r))return 0;
 unsigned n=r.bytes;
 *result=alloc8(n);
 if(!msi8_read_stream(&r,0,*result,n))fail8("cab read");
 msi8_close_stream(&r);
 return n;
}

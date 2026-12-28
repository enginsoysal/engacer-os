#include "startup.h"
static U report[100];
void entry(void){
 collect(report);
 Start *a=(Start*)(report+10),*w=(Start*)(report+40);
 U n=0;B *b=(B*)(report+68);
 if(!ReadFile(a->input,b,128,&n,0)||n!=128)ExitProcess(52);
 for(U i=0;i<128;i++)b[i]^=0x5a;
 if(!WriteFile(w->output,report,sizeof report,&n,0)||n!=sizeof report)ExitProcess(53);
 for(U i=0;i<128;i++)b[i]^=0xf0;
 if(!WriteFile(a->error,b,128,&n,0)||n!=128)ExitProcess(54);
 ExitProcess(100+sizeof(H)*8);
}

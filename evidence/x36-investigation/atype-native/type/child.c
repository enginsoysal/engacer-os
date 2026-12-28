#include "startup.h"
static U report[100];
void entry(void){
 collect(report);
 Start *a=(Start*)(report+10),*w=(Start*)(report+40);
 U n=0;B *b=(B*)(report+68);
 if(!ReadFile(a->input,b,128,&n,0)||n!=128)ExitProcess(52);
 H crt=LoadLibraryA("msvcrt.dll");
 typedef void (__cdecl *Setter)(int);
 typedef int (__cdecl *Mode)(int);
 Setter set=(Setter)GetProcAddress(crt,"__set_app_type");
 Setter exitmsg=(Setter)GetProcAddress(crt,"_amsg_exit");
 Mode mode=(Mode)GetProcAddress(crt,"_set_error_mode");
 if(!set||!exitmsg||!mode)ExitProcess(63);
 report[69]=!GetProcAddress(crt,"__get_app_type");
 report[70]=!GetProcAddress(crt,"_query_app_type");
 report[71]=mode(3);
 report[72]=mode(1);
 report[73]=mode(3);
 report[74]=mode(2);
 report[75]=mode(3);
 report[76]=mode(123);
 report[77]=mode(3);
 report[78]=mode(0);
 report[79]=mode(3);
 set(b[0]);
 if(!WriteFile(w->output,report,sizeof report,&n,0)||n!=sizeof report)ExitProcess(53);
 if(!WriteFile(a->error,"TAG:",4,&n,0)||n!=4)ExitProcess(54);
 exitmsg(25);
 WriteFile(a->error,"UNREACHABLE",11,&n,0);
 ExitProcess(72);
}

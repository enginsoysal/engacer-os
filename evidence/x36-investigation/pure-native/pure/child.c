#include "startup.h"
static U report[100];
void exercise(void);
void entry(void){
 collect(report);
 Start *a=(Start*)(report+10),*w=(Start*)(report+40);
 U n=0;B *b=(B*)(report+68);
 if(!ReadFile(a->input,b,128,&n,0)||n!=128)ExitProcess(52);
 H crt=LoadLibraryA("msvcrt.dll");
 typedef void (__cdecl *Setter)(int);
 typedef int (__cdecl *Mode)(int);
 Setter set=(Setter)GetProcAddress(crt,"__set_app_type");
 typedef int (__cdecl *Pure)(void);
 Pure fn=(Pure)GetProcAddress(crt,"_purecall");
 Mode mode=(Mode)GetProcAddress(crt,"_set_error_mode");
 if(!set||!fn||!mode)ExitProcess(63);
 report[69]=!GetProcAddress(crt,"_get_purecall_handler");
 report[70]=!GetProcAddress(crt,"_set_purecall_handler");
 report[71]=mode(3);
 report[72]=mode(1);
 report[73]=mode(3);
 report[74]=mode(2);
 report[75]=mode(3);
 report[76]=mode(123);
 report[77]=mode(3);
 report[78]=mode(0);
 report[79]=mode(3);
 set(1);mode(1);
 if(!WriteFile(w->output,report,sizeof report,&n,0)||n!=sizeof report)ExitProcess(53);
 if(!WriteFile(a->error,"TAG:",4,&n,0)||n!=4)ExitProcess(54);
 if(b[0]==1)fn();else exercise();
 WriteFile(a->error,"UNREACHABLE",11,&n,0);
 ExitProcess(72);
}

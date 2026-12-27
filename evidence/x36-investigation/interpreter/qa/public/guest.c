/* Standard import calls go to test-owned callbacks inside the data interpreter. */
typedef unsigned U;
#define API __declspec(dllimport) __stdcall
API U lstrlenA(const char*);
API void *GetProcAddress(U,const char*);
API void ExitProcess(U);
typedef U (__stdcall *WL)(const unsigned short*);
static volatile U store;
U entry(void){
#ifdef DIRECT
 return SEED*17u+103u;
#else
 store=lstrlenA(FIRST);
 WL count=(WL)GetProcAddress(37,"lstrlenW");
 if(!count)return 201;
 U second=count(SECOND);
 U value=(store*257u+second*31u)^SEED;
 ExitProcess(value);
 return 202;
#endif
}

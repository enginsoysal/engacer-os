#include <windows.h>
#include <shellapi.h>
#include <stddef.h>
_Static_assert(sizeof(SHELLEXECUTEINFOW)==(sizeof(void*)==4?60:112),"size");
_Static_assert(offsetof(SHELLEXECUTEINFOW,nShow)==(sizeof(void*)==4?28:48),"show");
_Static_assert(offsetof(SHELLEXECUTEINFOW,hInstApp)==(sizeof(void*)==4?32:56),"instance");
_Static_assert(offsetof(SHELLEXECUTEINFOW,hProcess)==(sizeof(void*)==4?56:104),"process");

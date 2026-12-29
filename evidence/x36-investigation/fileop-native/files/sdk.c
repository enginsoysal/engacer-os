#include <windows.h>
#include <shellapi.h>
#include <stddef.h>
_Static_assert(sizeof(SHFILEOPSTRUCTW)==(sizeof(void*)==4?30:56),"size");
_Static_assert(offsetof(SHFILEOPSTRUCTW,fFlags)==(sizeof(void*)==4?16:32),"flags");
_Static_assert(offsetof(SHFILEOPSTRUCTW,fAnyOperationsAborted)==(sizeof(void*)==4?18:36),"aborted");
_Static_assert(offsetof(SHFILEOPSTRUCTW,hNameMappings)==(sizeof(void*)==4?22:40),"mapping");

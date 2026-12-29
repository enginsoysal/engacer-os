#include <windows.h>
#include <shellapi.h>
#include <stddef.h>
_Static_assert(sizeof(SHFILEINFOW)==(sizeof(void*)==4?692:696),"size");
_Static_assert(offsetof(SHFILEINFOW,szDisplayName)==(sizeof(void*)==4?12:16),"display");
_Static_assert(offsetof(SHFILEINFOW,szTypeName)==(sizeof(void*)==4?532:536),"type");

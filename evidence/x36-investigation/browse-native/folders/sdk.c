#include <windows.h>
#include <shlobj.h>
#include <stddef.h>
_Static_assert(sizeof(BROWSEINFOW)==(sizeof(void*)==4?32:64),"size");
_Static_assert(offsetof(BROWSEINFOW,ulFlags)==(sizeof(void*)==4?16:32),"flags");
_Static_assert(offsetof(BROWSEINFOW,lpfn)==(sizeof(void*)==4?20:40),"callback");
_Static_assert(offsetof(BROWSEINFOW,iImage)==(sizeof(void*)==4?28:56),"image");

#include <windows.h>
#include <shellapi.h>
_Static_assert(sizeof(SHFILEOPSTRUCTW)==(sizeof(void*)==4?30:56),"width");
_Static_assert(__builtin_offsetof(SHFILEOPSTRUCTW,fAnyOperationsAborted)==(sizeof(void*)==4?18:36),"offset");
_Static_assert(FO_COPY==2 && (FOF_SILENT|FOF_NOCONFIRMATION|FOF_NOCONFIRMMKDIR|FOF_NOERRORUI)==0x614,"flags");

#define CINTERFACE
#include <windows.h>
#include <shobjidl.h>
#include <stddef.h>
_Static_assert(sizeof(GUID)==16,"GUID");
_Static_assert(sizeof(IShellLinkWVtbl)==sizeof(void*)*21,"IShellLinkW");
#define CHECK(name,index) _Static_assert(offsetof(IShellLinkWVtbl,name)==sizeof(void*)*(index),#name)
CHECK(QueryInterface,0);
CHECK(AddRef,1);
CHECK(Release,2);
CHECK(GetPath,3);
CHECK(GetDescription,6);
CHECK(SetDescription,7);
CHECK(GetWorkingDirectory,8);
CHECK(SetWorkingDirectory,9);
CHECK(GetArguments,10);
CHECK(SetArguments,11);
CHECK(SetPath,20);
_Static_assert(CLSCTX_INPROC_SERVER==1,"activation");


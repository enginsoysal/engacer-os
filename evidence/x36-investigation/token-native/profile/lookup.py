"""Run on Windows only. Local, read-only name resolution."""
import ctypes as c
for name in ['SeShutdownPrivilege','SeDebugPrivilege','SeTimeZonePrivilege','SeCreateGlobalPrivilege','ExamplePrivilegeMissing']:
 n=c.c_uint64()
 ok=c.windll.advapi32.LookupPrivilegeValueW(None,name,c.byref(n))
 print(name,ok,n.value,c.GetLastError())

# X36.11 · String resources in the executable and loaded DLL

Code 15d4325bad83f1c8d9390964694c792ccb8ff433. Development ESP 1b9030ce92c9c75a16ebd2e69871a3a25fc7c91c8610555db70babc0a8fbb6a7. API 10 distribution. No ISO acceptance.

[Independent guest programs](resources) use separately compiled RC tables for IDs 15 and 16 and different values in each module. They verify the DLL by executed output first. The x86 loader returns the size from the current process module record. Both readers use the same resource directory lookup and bounded string-block decoder. The tests check exact UTF-16 data, truncation, in-image pointer mode, empty and missing entries, invalid inputs, release and continued executable access. 686 altered reports per ABI were rejected. This does not certify malformed or concurrently unloaded images, every locale or arbitrary caller memory. [API reference](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-loadstringw).

[Numeric profile regression](regression), [setup probes](vendor), [plug-in list](dllinventory.log). The static list still has 14 unresolved imports out of 78.

Six development boots. Both setup programs received error 126 while loading UAC.dll. The probes cover early execution only. No installation, reboot or final exit is claimed. No 1117 observed.

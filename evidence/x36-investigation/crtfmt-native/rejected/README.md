# Independent AMD64 formatting tests

This synthetic MSI runs in a QEMU development guest. The caller imports __stdio_common_vswprintf, __stdio_common_vsnwprintf_s and __stdio_common_vfprintf along with fopen and fclose from the stdio contract. The first 47 calls check options 0, 1, 2 and 4, strings in narrow and wide form, padded integers, embedded nulls and truncation with and without a separate count. The final four produce a binary file including a null byte and a 300-character decimal field.

Run python -B oracle.py in a Windows AMD64 process to reproduce cases.inc and the retained Windows C locale reference. It uses a temporary binary file and an invalid parameter callback on the oracle thread only. The guest independently uses native variadic calls. The two retained guest records contain 51 returns, errno values and 208 bytes per output area including guards, plus 369 stream bytes.

Run python -B verify.py for replay. It checks imports, package and guest evidence. It requires the exact retained Windows results, then changes every return, errno and guard field separately, changes stream data and challenges the runtime, CPU evidence and error 1117 detection.

## Rejected

Seven secure truncation calls with flags 1 and 2 differ from Windows. The stream bytes match. Run python -B rejected.py for exact rejection and for mutation checks on all 51 observations.

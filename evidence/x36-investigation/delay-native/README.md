# X36 · Native i386 delay-load trial

Partial development result. Kernel f0b0be77d1ffe265d230abc886f19927df2e508b, installed build 58ee8622b2b29318cfbe9305eb02abd5. Three separate QEMU disk clones. No ISO was built. See the [independent record](qemu/README.md).

The PE parser checks that directory 13 is mapped and has whole 32-byte descriptors. The kernel leaves the delay IAT intact. The linked application helper loads the module and resolves the requested export on first use. Engacer maintains reference counts per process for four bare system module names. Those handles are opaque and only the registered API subset is available. Qualified paths follow normal file resolution. This test does not claim general DLL compatibility, Windows module images for the built-ins, or validation of every delay descriptor field by the kernel.

## Guest results

* Native fixed i386 test. Eight allocation and release pairs produced 512 expected bytes. Two helper calls and one module load were observed, with one final release.
* Missing export. The first lookup returned null, the entry remained unbound and the program exited 127. Seven altered observations were rejected across the two probes.
* Original Firefox MSI. Review failed with 50. The helper requires mixed writable and executable sections. Temporary staging is not execution. No Firefox installation, restart or application launch was demonstrated.
* No observed storage error 1117 in the captured guest logs. This is not a disk fault injection trial.

## Reproduction

From this directory run python -B qemu/verify.py and python -B qemu/verify_firefox.py. From the repository at 45f36b5f run the scripts named by the .delay.log files under tests/m14 with Python 3, clang and lld-link. The native layout test takes the Firefox and Thunderbird Binary.WrappedExe streams. X20, X21, X25, X29 and the fixed-address test detected 10, 11, 21, 20 and 5 deliberate faults respectively. Their host fixtures simulate parts of the OS. See the logs for scope.

Run python -B tests/m14/x36_crt_imports.py --inventory FIREFOX_STREAM NESTED_SETUP using the files identified by SHA-256 in inventory.log. This is static binding coverage, not execution. All five named direct imports of the outer program resolve. The inner setup.exe has 21 of 165 direct imports in the built-in table. The other 144 break down as USER32 64, KERNEL32 49, ADVAPI32 8, GDI32 8, SHELL32 6, ole32 5, COMCTL32 4. Dynamic calls are not counted. No code or branch depends on these product names.

# X36.11 interlocked LONG operations on PE32 and PE32+

Two separately compiled freestanding callers resolve five interlocked exports, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs.

A random 128-byte input supplies 32 initial words. The probe records both return value and resulting memory after an exchange, an intentionally nonmatching compare-exchange, a matching compare-exchange, an exchange-add, an increment and a decrement. It also checks signed and unsigned wraparound. Adjacent words must remain intact.

Two guest worker threads each make 256 exchange-add calls against one shared word and request a yield every eight iterations. Their distinct thread IDs, exit codes, every observed old value and the final total are checked. The verifier requires overlapping sequences and exactly the 512 values from zero through 511 with no gaps or duplicates. This tests interleaving under the current scheduler. It cannot establish simultaneous execution on separate cores or all memory-ordering properties.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.
Run check-runtime.py build/m14-native/WINDOWS8.ELF against the tested binary for an additional ELF architecture, SHA-256 and symbol string check. Guest GetProcAddress results and output bytes establish actual behavior. All disk snapshots must match the runtime digest.

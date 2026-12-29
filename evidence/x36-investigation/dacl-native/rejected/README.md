# REJECTED write-only trial

**This run failed.** Run python -B acceptance.py to reproduce rejection. Run python -B verify.py to replay the actual failure including failed writes with error 8 at 31 and 4080 and independent verification of unchanged data. The expected successful sequence below is the intended test, not the outcome.

# Native per-file read/write restrictions from Windows guests

Two independently compiled Windows callers in private MSI fixtures use dynamic imports and two process launches per ABI. The first leaves object.bin write-restricted. The second checks that state before restoration. The probe checks both new opens and existing handles, rejects an update while data is buffered, attempts malformed DACL and descriptor revisions and an unsupported mask, compares a control file and reads persisted content after removing restrictions. The two ABI programs use the same random 128-byte input. CPU tracing samples caller entry only.

This test covers the local data-rights subset for the Everyone SID. It does not claim general Windows ACL support. The independent reader checks V6 headers, CRCs, persisted flags, extracted files and returned probe reports. Both processes run in one installed development boot per architecture. Cold restart is covered separately by native-editor QA. No release ISO.

Replay the archived observations using python -B verify.py. The MSI fixture generator requires Windows Python 3.12 AMD64, the repository build dependencies and the archived challenge.bin. Run fixtures.py dac32 and fixtures.py dac64 from the repository root in an isolated copy. Newly generated MSI identifiers vary. The two PE hashes are independently rebuildable using rebuild.py with the same arguments. No production boot, installation or disk record is modified by replay.

The first launch also creates a 4,080-byte object, denies data reads, overwrites bytes 31 through 158 using write-only access, closes and reopens for write, and appends 128 bytes across the 4 KiB boundary. A second process checks read denial, restores access, then reads all 4,208 bytes. Independent disk inspection verifies every byte before and after restoring access.

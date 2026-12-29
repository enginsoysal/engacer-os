# Rejected first attempt with 10-second wait

The first AMD64 process observed WAIT_TIMEOUT (258) and STILL_ACTIVE (259). The kernel recorded the second child creation before the first exited. Both later exited normally. There was no elapsed-time instrumentation, so the cause cannot be established from this run. acceptance.py fails on this observation. verify.py replays the rejection, verifies the other checks and requires the original failure. This does not constitute passing acceptance.

# ShellExecuteExW, independent process checks

Two private MSI fixtures contain fresh pairs of Windows executables built for x86 and x64. These are QA inputs only. Each caller runs twice in one installed development boot per architecture. Its first three requests use a wrong structure size, unsupported verb and nonexistent target. It then asks for a handle with mixed-case open, waits, queries a challenge-dependent exit code and closes the handle twice. A second valid invocation omits both verb and handle request. Both operations use absolute paths and a null owner.

Children record their own module path, command line, process ID and intended exit code in four distinct files. The verifier compares the arguments against independent slices of the archived random challenge, checks installation and output timing on native storage, confirms distinct process IDs and compares the first child code in each pair with the caller's observed exit. It also compares all four child exit codes and PIDs against kernel serial output, including the two launches without handles. The verifier actively corrupts reports and vCPU topology in memory to confirm rejection. CPU entry samples show the ABI at the monitored address. Shared entry addresses alone cannot identify individual processes.

Replay archived results with python -B verify.py. Regenerating fixtures requires 64-bit Windows Python 3.12, LLVM and the repository build dependencies. Run fixtures.py exe32 and fixtures.py exe64 in a separate copy with challenge.bin retained. MSI IDs vary. rebuild.py with the same arguments checks both archived executable hashes per machine type. sdk.c checks layouts against Windows SDK headers with Clang targeting i686-pc-windows-msvc and x86_64-pc-windows-msvc using -fsyntax-only.

Only the executable-launch subset is exercised. No association, arbitrary shell operation, full installer or release ISO is covered.

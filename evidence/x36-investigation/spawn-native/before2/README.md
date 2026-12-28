# Rejected second attempt on 716bd34d

All four x86 parent waits returned WAIT_FAILED with error 6. Both mixed waits also failed. All four process status calls indicated STILL_ACTIVE. The private helpers did write the expected records and exit but this build failed acceptance. verify.py must fail here. verify-failure.py independently checks that the failure was reproduced. The x64 parent did observe the expected process exits.

# X36.11 CreateProcessA on PE32 and PE32+

Each independently compiled parent and its two private helpers are installed from one MSI onto a clean guest clone. The parent dynamically resolves CreateProcessA, checks a nonexistent export and a missing executable, then starts two helpers. A NULL application name requires the first quoted command token to be resolved. The second call uses an explicit application name. Both commands contain a quoted argument and a random challenge. Each guest repeats this using a second parent process.

The same-ABI and cross-ABI helpers record their own PID, pointer width, image name, current directory and command, writing a relative file into the parent-selected Documents directory. The caller waits for each process, checks its exit code and closes both handles. Run python verify.py from this directory. The verifier compares the exact expected bytes for each child and all six disk snapshots. The same-ABI parent and helper use the same fixed entry address. CPU samples confirm the modes, while independent files and process IDs establish which children ran. The script rejects changed parent outputs and topology. This experiment covers plain command lines with explicit working directory, not every CreateProcess option.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.

A previous build failed all four x86 parent waits. The new probe retains those calls and additionally exercises a mixed wait-all on the second child. On x86 the anonymous event and the process deliberately have the same handle payload apart from their tags. Waiting on both must return zero, consume the auto-reset event, and leave the exited process signalled.

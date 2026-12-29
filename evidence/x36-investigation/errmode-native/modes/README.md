# Process error mode transmission

Each ABI installs two separately compiled native PE executables in one independent MSI. The launcher checks prior values and ignored flag 4, leaves an explicit non-default value in place and requests two children using CreateProcessW. The first is launched normally, the second with CREATE_DEFAULT_ERROR_MODE. Each child records its own PID, entry mode and subsequent mutations in a new V6 file and returns a challenge-dependent exit code. The launcher compares its own untouched value after waiting for each child and requests an invalid flag. A subsequent fresh launcher must again start at 0.

The verifier binds actual process handles via observed PID and exit status, checks the independent V6 files and their timing, and rejects one altered word at a time even with recomputed child hashes. It does not claim error-dialog suppression, thread-specific policies, or a full supplier installation. Use python -B verify.py for replay.

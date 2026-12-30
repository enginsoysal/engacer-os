# Narrow and wide text, heap and CRT callbacks on AMD64

One disposable QEMU guest boot from a diagnostic development disk. The test MSI installs a freestanding PE with 18 static api-ms-win-crt imports. This is a self-built fixture. No vendor executable, ISO or complete CRT qualification is implied.

Run python -B verify.py for replay. Windows AMD64 users can recheck expected.json via python -B oracle.py. That script calls the native Windows UCRT in the C locale and confines its invalid-parameter handler to the calling thread. Words 0–1027 cover tolower, isupper, islower and isspace on EOF and every byte. Subsequent text fields cover narrow and wide length caps, UTF-16 including a surrogate pair, strcspn, and wcscpy_s. For each of five wide-copy cases the report includes the return, errno and all eight UTF-16 units including guards. The comparison includes residual output after an error, a stricter observation than a check of the first NUL alone.

Other fields test independence after _wcsdup, resizing above and below a page with variable bytes and checksums, two new-handler responses and restoring the previous handler, initializer order and early stop on error, explicit exit-callback order and absence of duplicate invocation. A real second thread records its own ID, separate errno address, errno change and explicit exit code. The original thread waits for that code and checks its own errno. These behavioral checks are derived from independently chosen inputs, not executed via the host CRT. The main and worker thread IDs are observed, not preassigned. Report mutations are rehashed and inserted into both copies before replay.

## Rejected observation

Run rejected.py to check the rejection. verify.py must fail on exactly four tail differences in the wcscpy_s capacity five test. Return code, errno, first unit and all out-of-capacity guard bytes match on this failure. No out-of-bounds write claimed. The first Windows reference host-default.json inherited the Python host process locale. Its differences in byte classification and case conversion are kept separately. Only the explicit C locale reference is authoritative for the stated scope.

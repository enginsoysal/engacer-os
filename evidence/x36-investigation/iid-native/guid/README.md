# Independent IIDFromString comparison

Two independent Windows ABI probes dynamically resolve IIDFromString. Each runs twice in one installed development boot per architecture. The archived challenge supplies eight random GUIDs. Both callers build their own UTF-16 strings with alternating letter case and invert the case on the second launch. Guard words surround the binary output. Inputs also include a null pointer, an empty string, incorrect lengths, invalid ASCII and Unicode digits and a wrong separator.

reference.py independently calls the native Windows API on the host for both input sets. Rerunning it on Windows compares the results to windows.json. The guest verifier checks the actual input, HRESULT, binary output and bounds against those observations. It separately checks the GUID field order with Python UUID.bytes_le and corrupts each successful output byte individually. No assumption is made about output bytes after errors. No Windows DLL is supplied to the guest.

Replay archived results with python -B verify.py. Regenerating fixtures requires 64-bit Windows Python 3.12, LLVM and the repository build dependencies. Run fixtures.py iid32 and fixtures.py iid64 in a separate copy with challenge.bin retained. MSI IDs vary. rebuild.py with the same arguments checks the archived executable hashes. No release ISO is covered.

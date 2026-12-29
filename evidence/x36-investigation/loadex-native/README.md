# X36.11 · LoadLibraryExW with private dependencies

Source 66824788b3f70630f1afab1b0e1b8d948b70ddb5, development ESP SHA-256 c3b2791869a715f0c449d27c594d89be5a492c0f8e4933eb7a1cc5320256f032. No release ISO.

* [Independent probes](loader) install a real two-DLL graph in each ABI. Each of four guest processes loads an extensionless application DLL and then its explicit name, resolves exports, calls code that depends on a second DLL and releases the graph. The oracle checks challenge-dependent calculations and rejects 252 altered reports. System-only lookup must not resolve the private DLL. Checks include 126, 87 and 50. This does not establish support for all loader flags, data-only mappings, arbitrary dependency depths or all Windows policies.
* [Path regression](regression) reopens Unicode filenames in reversed directory order.
* [Original suppliers](vendor) stop at KERNEL32.dll!WritePrivateProfileStringW before entering the setup child. [Two of 165 static bindings](frontier.log) remain absent for each. Neither supplier installation completes.
* Host-only [X25](x25.log) and [X29](x29.log) compile production code with simulated storage and memory. The old fixture lacked the two image fields used by the user library. After adding them the baseline detected 21 and 20 mutations respectively. The changed loader requires the graph argument on three direct calls. Commit 01811cf607435b760b7cb89e2c83ecef95e87233 corrects only the test calls. The final rerun detected all 41 mutations.

Replay python -B verify.py in each kit. Run python -B frontier.py here. From the repository root run python tests/m14/x25_host.py and python tests/m14/x29_host.py with Clang and lld-link.

Six independent QEMU boots. No storage error 1117 observed.

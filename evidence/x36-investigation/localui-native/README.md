# X36.11 · Own UI thread callback chains

Source 335e51bbd0d7ca79df427d8a045e60b94af5326d, build d78a2417800a1e5477702d7cc43f7541. Trimmed development ESP SHA-256 824c23d69e3b1b31666091e3062e185aea252dccb13e2ac2451b73e7d3e58162. No release ISO.

The dispatch code lives in the user-mode clients. Only the registering thread may use its local chain for retrieved messages and before/after delivery to its own window procedure. No remote installation, global callbacks or automatic loading of another module. The local subset covers types 3, 4 and 12. Unsupported kinds report error 50. See the [pre-delivery layout](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-cwpstruct) and [post-delivery layout](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-cwpretstruct).

[Independent tests](callbacks) observed five application callback addresses per architecture, real title-length results, private messages, ordering, removal and rejected requests. The two ABI verifiers rejected 380 changed reports. The [message wait regression](regression) rejected 376.

The [static inventory](dllinventory.log) resolves all 78 recorded imports. This means the names have implementations available to the loader. It does not certify every possible argument, a working installation or a working browser.

[Isolated original helpers](vendor) loaded UAC.dll at 0x52000000. Both exited 0xffffffff. Firefox encountered 25 nsJSON.dll load failures at WININET.dll HttpQueryInfoW. The [full original Firefox MSI](msi) independently yielded all 76 reference file hashes during temporary extraction, then failed with child exit 2. No causal connection to the isolated nsJSON failures is established. Six independent QEMU boots plus the full MSI trial. No observed 1117.

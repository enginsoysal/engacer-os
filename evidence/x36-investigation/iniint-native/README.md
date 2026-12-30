# X36.11 · Integer profile values

Native code 62bc64d056143b56d8e5cd5b7b38cce7c9a37f2c, development ESP 5da48009e0476f7dcf9bc179422eec6d5890a738da0d4e096a8a241da5a573a0. Distribution engacer-m14-api10. No ISO acceptance.

[Independent probes](numbers) write real ASCII and UTF-16LE BOM INI files. On each architecture the second process first sees the prior numbers, then the changed values. The oracle verifies the stored bytes. 126 mutations per ABI rejected. The guest implementation uses the same path handling and INI decoder as the string reader. It returns the supplied fallback for an absent key. This does not implement registry-backed INI redirection or certify every undocumented conversion edge case. [API reference](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getprivateprofileintw).

Run python tests/m14/x36_iniint.py for [4,103 conversion checks](inihost.log) and five rejected changes. The [updated X21 test](x21again.log) exercises thread startup including the process block, command and argv setup. Its simulated host environment excludes PE mapping, thunk installation and guest execution. All 13 mutations were detected. See [process and pipe regression](regression), [children](vendor) and [plug-in imports](dllinventory.log). The static list now has 15 unresolved names out of 78.

Six boots. Both UAC.dll requests failed with 126 per supplier. The original Firefox setup child exited 0xc0000005 at 0x40106a39 writing to address 4 in lstrcpynW. The rebuilt .text and raw controls image both have SHA-256 ae01471211958f3e15d7ec98d8ef539c031f4e83c88a404aa7630ed47467f5b5. See [instruction](fault.log). Thunderbird exited 0xffffffff. Wrapper success does not imply installation. No 1117 observed.

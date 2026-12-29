# X36.11 · Class identifiers and usable private plug-ins

Development ESP b2fe30b7fc6028ded6f7206af4293698393ffbec10e6d4121d063d45f8946bd2 from bfc8205db7c23139f92f8460eb60a281ddd344da. No ISO acceptance.

[GUID checks](identifiers) compare little-endian Python UUIDs to OLE32 results on both architectures, including 38/39-unit buffer guards, mixed case and malformed input. Four processes exercise a per-profile ProgID through absent, registered in HKCU Software/Classes and removed. This does not certify general COM or arbitrary invalid pointers. [Ancestor regression](regression).

[Before](loader-before), two separate boots on 8752f9905dc30c3561dc1016c93273d9a6d06637 (ESP 99e3b4b50a6aeceb4214059c0ec1b8b75bf394a70803cf518322c3761b831c17) showed nine NULL/126 loads per first child despite nine map/unmap pairs per supplier. The original 22976-byte System.dll (SHA-256 b711c4f17690421c9dc8ddb9ed5a9ddc539b3a28f11e19c851e25dcfc7701c04) needed CLSIDFromString and StringFromGUID2.

[Vendor launches](vendor) now measure seven successful LoadLibraryExW returns on one mapping per first child, six Call resolutions and one Free. GetModuleHandleW on the absolute path still fails with 126. IsProcessorFeaturePresent and the W fallback fail with 127. Version reported is 6.1.7601. All four child exits remain 2. [Static inventory](frontier.log) finds all 165 direct named imports per child. That cannot establish successful installation. The local payload_guard.py checks future evidence for embedded payloads before publication.

Six independent QEMU boots plus two diagnostic boots on preceding build. No storage error 1117 observed.

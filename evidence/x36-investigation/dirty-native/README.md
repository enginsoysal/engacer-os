# X36.11 · Buffered file writes

Source f58fb0d7226432ee8ee80d793d7eee2b81936e98, development ESP 9348a9cdb53ceff820c6218c6042d304. Four QEMU boots. No observed 1117. No ISO.

[Guest observations](files/README.md) cover 73,400,443 and 10,485,883 byte files with independent contents before and after overwrite across processes. Read-only writes failed with 5. QA rejected 302 altered records, two false disk digests and two incorrect CPU topologies. X26 and resize host controls also exercised 26 and 8 mutations respectively.

[Original helpers](vendor/README.md) reached 1,516 Firefox and 1,246 Thunderbird writes. Four complete file matches include the Thunderbird xul.dll. Firefox retained a matching prefix of 159,662,059 of 180,460,160 bytes in the earlier catalog. Close failed with 112 for lack of contiguous space. Thunderbird reached a child import failure on RegEnumKeyW. Neither installed. QA rejected 44 altered observations. Replay with python -B files/verify.py and python -B vendor/verify.py.

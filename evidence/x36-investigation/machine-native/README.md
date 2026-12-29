# X36.11 · Process architecture queries

Code 2fa93106fae56c23a2a64c0c9df9964516905b53, development ESP 0b2c8febff1f28c26c423322f183c8290f491cb58d4f4f7eb6c28aaca39e2218. Opt-in distros/engacer-m14-api10.json via [development builder](../api61-native/devprofile10.py). No ISO acceptance.

Both ABIs query the actual referenced kernel process using the access rights on its handle. The machine pair describes a 32-bit process as 0x014c on native 0x8664 and a native process as zero on 0x8664. See [IsWow64Process2](https://learn.microsoft.com/en-us/windows/win32/api/wow64apiset/nf-wow64apiset-iswow64process2) and [IsWow64Process](https://learn.microsoft.com/en-us/windows/win32/api/wow64apiset/nf-wow64apiset-iswow64process).

[Independent mixed packages](cross) run twice in each direction and require CPU entry observations plus challenge-dependent child exit codes. A synchronize-only x64 handle is refused with 5, limited query access succeeds. Invalid and closed handles give 6. Engacer rejects an unwritable mandatory output with 998. No parity claim for invalid pointers. No W alias. Output sentinels remained intact. The verifier rejected 220 changed reports per architecture.

[Version regression](regression), [setup programs](vendor) and [direct import inventory](frontier.log).

Six boots, no observed 1117. Two isolated setup runs exceed 360 seconds. No completion or second launch claimed. Both receive 0x014c/0x8664 and WOW=true. UAC.dll loads return 127. DuplicateHandle is the first missing static name inferred from the import order. Thirteen volume samples each show changing INI hashes, sizes and generations 525 to 574 and 520 to 569. The old X21 host harness fails to compile against current structures. The legacy CRT inventory omitted the generated client and ordinal resolver. The linked import inventory here remains a separate static check.

# X36.11 · Global allocation growth and wide string copies

[Rejected baseline](rejected-A) d7a451c42cb46344a91e87d66ccf4c4d9e02c666 used development ESP f4cd3aa5667ffca0a7efa047f8681ce9f5404b2b7a767fb3a952bd71415f8d47. Allocation 129 returned error 1816 on both architectures. The baseline also combined identity and exact size checks. The new probe separates these and allows rounded heap capacity on x64. The challenge bytes stayed the same.

[Independent memory tests](memory) and [window regression](regression) ran on 502ca38510248d9776d36e43ae587d09317e60f0, development ESP 31fab9992f6ed467f9b9f27d4bc69a9806ed184e877f9ac666b77e1e9e68255d. Two processes per architecture each held 300 allocations simultaneously twice. Reverse readback checks independent data. Invalid source and destination addresses in the wide string tests returned NULL with error 998. The memory verifier rejected 1,286 altered results per architecture and the regression verifier rejected 256 per architecture.

This replaces a fixed metadata table with dynamic storage. Available memory still bounds allocations. These tests cover the exercised sizes and call patterns. They do not establish arbitrary concurrency or a complete MSI installation. See [original setup children](vendor) for separate observations.

Six new QEMU boots plus two baseline boots. No storage error 1117 observed. Both setup children exited with 0xffffffff after failing to load UAC.dll (126). The earlier Firefox memory fault did not recur. Neither installation passed.

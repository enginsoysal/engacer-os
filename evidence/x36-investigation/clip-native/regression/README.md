# Independent global memory probes

Each process loads KERNEL32 and uses two independent blocks of different seeded lengths exceeding a page. It verifies zero initialization, writes different patterns to fixed and movable memory, locks the movable block twice and modifies bytes across the 4096-byte boundary through the second pointer. It unlocks both references then locks again to return the full data. It reallocates a movable object before exercising stale calls on its predecessor. The fixed block is read again at the end. The verifier regenerates every payload byte independently from challenge.bin.

The suite checks a discarded zero-sized movable block, unsupported flags, an extra unlock, a successful final unlock with last error cleared, released handles, reference counts and GlobalHandle round trips. It checks the size covers the request without assuming the allocator's exact rounding. A separate mutation changes the low bit of each report word except the PID. It does not claim clipboard transfer or unlimited size.

Run verify.py without optimization. Use ENGACER_QA_BASE for the installed guest base when repeating developer boots. The supplier boundary and popup regression are in separate kits.

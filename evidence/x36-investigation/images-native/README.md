# X36.11 · Native bitmap strips and masked image lists

Development source f50ad433d8c32b9afae4d0c4713952030d04184a. Trimmed ESP SHA-256 cb6203526b723b7eec464faa441f4757ba28214eae52ac0ce0054caf5758bc13. These are installed development boots. No ISO was created.

## Build guard

The preceding source b965e430cf1972503dde349817b6d061033bf956 failed to link. The end of .rodata reached 0x4000eb before alignment, overlapping the fixed PE slot by 235 bytes. The installed layout now keeps the entire read-only segment above the slot, beginning at 0x580000. The linked ELF has separate RX, R and RW load segments. See [measurements](layout.log). The compact kernel was found byte-for-byte in the development ESP. Run layout36.py with the path to build/m14-native/KERNEL.ELF from the repository root to inspect its headers and exercise both link guards with deliberately invalid sample layouts. These checks cover ELF permissions, not every live page table.

## Observations

The [independent graphics tests](images) use a 32-bit bitmap strip, overwrite input memory, free the source bitmap and draw in both index orders. Each of four application sessions showed 409 matching foreground pixels and 103 transparent pixels over the actual background. Background shades differ by ABI. The probes include invalid dimensions, unsupported bit depth, out-of-range indices and stale resources. All 16 i386 export addresses were sampled in user mode. The test rejected 248 altered reports and two incorrect CPU topologies.

The [host oracle](mask.py) compares independent byte-order calculations on 12,288 cases and rejects both channel and opacity mutations. The X26 loader test uses a memory model. It does not execute the imported code. The i386 implementation is limited to 32-bit single-plane bitmap input, a subset of drawing flags and DCs for supported windows. This does not establish support for arbitrary GDI objects, resource loading, concurrent graphics calls or full theme fidelity.

## Replay

From this checkout use Python 3 on each subdirectory's verify.py. Those checks replay recorded results. The QEMU scripts, manifests and test inputs are described in each folder. Run frontier.py to compare both recorded import lists against the source dispatch table and the generated exports.log. A resolved name alone proves no runtime semantics.


## Remaining boundary

[Progress regressions](regression) preserved the eight previous measurements. Both [original setup.exe children](vendor) halted at USER32.dll!GetClientRect twice each. No 1117 indication was observed across the six installed development boots. Each import inventory still has 85 missing bindings out of 165. Neither child has reached its entry point. Browser installation, rollback, cold-start launch and release validation remain open.

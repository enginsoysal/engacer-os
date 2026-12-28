# X36.11 · Automation strings

Source f0d5c1206d104371b19ae3df0632576b01eaaf23, development ESP 22165b44dd99650ed445104fd10c7ef0. Four QEMU development boots, no observed 1117. No ISO.

[Guest observations](bstr/README.md) include all six BSTR functions, names and ordinals on both architectures. Four processes matched 106 local Windows measurements including odd lengths and embedded zeros. Separate challenge data, address reuse and neighbour preservation were checked. The pre-existing AMD64 byte limit is 16 MiB. 758 altered records and two incorrect topologies rejected. The X25 and X26 simulated regressions rejected 21 and 26 mutations.

[Both original helpers](vendor/README.md) reached 115 function lookups. They invoked SysAllocStringLen and SysStringLen before encountering missing ordinal 9 (VariantClear). Both failed with 0xc06d007f. Neither installed. A generation reservation and empty installer stage directory remain. 38 altered records rejected. Replay with python -B bstr/verify.py and python -B vendor/verify.py.

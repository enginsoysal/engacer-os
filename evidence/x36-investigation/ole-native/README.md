# X36.11 · Native thread apartment lifetime

Source ebefc2a149b57b0ffb9dd7d9399c84d51df22e87, development ESP 4c559b0d9ecbfcc61b095a2d886ddb44. Four independent QEMU boots, no observed 1117. No ISO.

[Apartment lifecycle](apartments/README.md) checks repeated OLE and COM initialization and balancing, reserved inputs, mixed threading models, simultaneous STA and MTA, release and slot reuse. Four guest processes across both architectures launched 72 workers in total. 1,272 report mutations and two wrong topologies rejected. The scope is thread initialization and teardown. It does not establish class activation, marshaling or RPC.

[Separate original children](vendor/README.md) each stop twice at ole32.dll!CoCreateInstance before entry. 32 mutated reports and two wrong topologies rejected. Run python -B verify.py in each evidence directory for offline replay.

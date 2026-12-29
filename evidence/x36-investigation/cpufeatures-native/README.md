# X36.11 · CPU feature queries in x86 and AMD64 user mode

Code 135c03ef812ae6c9661235ee63dc45f3a28d7491. Development ESP SHA-256 526d606155f363fd6be361d875806b33d12dcab08912089352c2df0e9e365f9d. No ISO acceptance.

Both entry points now share CPUID acquisition and the existing processor147.h state policy. Extended state beyond the kernel save/restore profile remains unavailable even if a CPU advertises AVX. This is a subset of the processor feature API.

* [Primary](cpu) and [alternate CPU](disabled) use the same test executables. Compare PF 38 with guest CPUID and QEMU CPU properties. [GUID regression](regression).
* [Original setup children](vendor) call the resolved entry point at 0x401089a6 with PF 10 (SSE2). Both receive 1 and return to 0x50002bb9. Thunderbird still requests Windows 10 x64 or later. Firefox has an empty message. Neither product is installed. See also the [static imports](frontier.log).
* [Separate developer trial](msi-ancestors) on earlier 8752f9905dc30c3561dc1016c93273d9a6d06637 follows the original Firefox MSI from Files through staging, execution, child failure and cleanup. This is a failed installation on an earlier build. It is not a full MSI run of the CPU change.

Eight independent boots on one ESP. CPUID.1.ECX 0xf6d8320b to 0xf6c8320b changed PF38 from 1 to 0 on both ABIs. 632 report mutations and 16 changed CPUID bits rejected. No storage error 1117 observed.

# X36.10 independent host test of the PE32 interpreter

Run from the tested repository checkout with Python 3.11+, clang, lld-link and llvm-dlltool. Supply the two original Binary.WrappedExe streams in this order.

    python -B path/to/qa.py path/to/firefox/Binary.WrappedExe path/to/thunderbird/Binary.WrappedExe

The log pins both input hashes and the source files. The test rechecks them. No vendor files or compiled test programs are included.

## What was observed

* Firefox (95,785,328 bytes) and Thunderbird (74,626,048 bytes) each have two sections marked both writable and executable. The native EXE parser refused each. The data interpreter reached KERNEL32.DLL!LoadLibraryA after 2,238,625 and 2,609,864 interpreted steps respectively. The host observer deliberately returns 50 at the first import. These are observations up to the API boundary, not application exits. The zero exit field is unused on this stop.
* Both native parser entry points select the strict layout check. That check rejects a section whenever the execute and write flags are simultaneously present. A positive control EXE and DLL were accepted. Separate builds marking either the code or data section with both flags were rejected by their corresponding native parser. The two EXEs still computed the expected result in the data interpreter. The DLL probes test parsing only.
* Four deterministic new x86 programs call a test-owned ANSI length callback and obtain a wide length callback through a test-owned dynamic gate. They combine both results with independent seeds. Python predicted the exit codes 50613, 37393, 20411 and 47682. The callbacks also require small-buffer error 206, gate reuse, readable but non-writable string data and matching bytes via span36. The separate program with no imports returned 669104.
* Negative tests cover a truncated file, explicit bridge refusal, a callback that fails to advance the guest instruction pointer, null callback, one injected read failure returning 1117, and all four allocation failures. Live tracked allocations must return to zero. The injected status is not a storage measurement.
* Ten temporary compiled mutations must fail at the named check. The original source tree is untouched. A compilation failure, a host process error or timeout does not count as a rejected mutation.

## Scope

This host program links the repository interpreter and four libx86emu translation units with the host C runtime. It does not link the production Windows API bridge. The callback's module token 37 and length services are test-only. Generated PE programs run inside the interpreter. No PE is executed by the host loader. No ISO, QEMU, package installation, browser launch or native process enforcement was tested. The interpreter continues after reaching a one-million-instruction execution slice. The harness stops each host subprocess after 20 seconds, which provides no evidence of a production cancellation or termination guarantee.

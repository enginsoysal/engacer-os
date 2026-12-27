# X36 · Native execution decision

**Open.** From commit 220e54f69b30d4b9a7b44a368f172c43bec3b36a the active installer has no libx86emu execution path. The historical interpreter and API bridge experiments remain in Git and evidence. Their instruction counts do not qualify as native execution. Reproduce old tests at the commits named in those reports.

## Scope

Use the CPU's native x86 compatibility mode for PE32 helpers and native x64 for the application. Keep process ownership, Windows API handling and isolation within Engacer. No external Windows runtime, CPU interpreter, alternate OS, vendor-specific branch or synthetic success. The native PE parser must still reject unsupported layouts. The desktop suppresses the run action for a known mixed writable/executable helper. Review metadata cannot authorize execution. The kernel checks the actual image separately.

## Observations

- Run python -B tests/m14/x36_native_layout.py with the original Firefox and Thunderbird Binary.WrappedExe streams as arguments. The ordinary generated PE32 image passes. A copy with only the writable flag added to its executable section fails. Both original helpers fail. See layout.log. These are admission checks only.
- Host checks x17_capture.py (with evidence/x17/qa/fixtures.json), x18_stage.py and x31_host.py under tests/m14 passed. The stage harness detected 14 mutations and the setup harness detected 17. There is no updated guest or ISO acceptance claim.
- The standalone runtime build via tools/build/m8.py produced WINDOWS8.ELF with SHA-256 bdd6ccd14f4668f23ed0eae6dac9853853ffcb6c3f68e4912e19a686046f3e87. llvm-nm on WINDOWS8-debug.ELF produced 2,984 lines including windows8_main and no x86emu, interpret36 or run_interpreted36 symbols.
- Existing third-party code remains. Linked symbols include br_aes_ct64_cbcdec_run, lzxd_decompress and engacer_math_sinf. These respectively come from BearSSL, libmspack and musl math in the build. Removing the interpreter does not make the entire OS dependency-free. The build toolchain, test tooling and third-party application inputs are separate from shipped runtime dependencies.

## Next acceptance

Requalify X36.10 with a native CPU trace and working page protections. For X36.11 independently verify actual native calling conventions, exceptions, per-thread state, memory, files and registry operations. X36.12–15 remain open. Require original installer output, child process identity, interrupted-install recovery, a cold boot and native application launch. Build a single final ISO only after the native acceptance criteria are met.

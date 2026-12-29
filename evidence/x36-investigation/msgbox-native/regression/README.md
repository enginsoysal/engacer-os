# Independent USER32 string and formatting probes

Each Windows guest process reads a seeded challenge. ANSI and UTF-16 results include signed and unsigned integers, negative values, hex case, zero padding, %#x, %I64u, a literal percent, one character, a bounded string and literal strings. The caller invokes cdecl variadic exports, followed by stdcall character functions. The second launch uses different inputs.

The host reference comes from Windows user32.dll. oracle.py captures output through Python ctypes. Compile host.cs plus hostcheck.cs with the .NET Framework C# compiler for /platform:x86 then /platform:x64. Run each executable alongside challenge.bin. The captured transcripts include 14 offsets covering a combining accent and a surrogate pair. verify.py requires both Windows architectures to agree with the reference and both guest architectures to match it. ASCII CharNextA is compared to the ctypes capture. The unsupported %f and overflow policies are Engacer-specific assertions, not claims of native Windows behavior. They must clear the first output unit only. Both forms must also handle 1023 data units plus a terminator without changing the sentinel.

Run verify.py without optimization. These are development disk observations. The supplier import boundary and queue regression have separate kits.

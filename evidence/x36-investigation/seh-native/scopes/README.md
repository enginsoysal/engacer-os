# X36.11 legacy SEH3 on PE32, negative export test on PE32+

Clang compiles a real nested __try / __finally / __except function from seh.c on i386. The compiler-generated assembly and object disassembly are included. The compiler registers a local __except_handler3 jump thunk in FS:[0]. It consists of a single indirect jump through the function pointer resolved from msvcrt.dll. Neither the scope table nor the generated handlers are edited. The test records the active registration, level, table presence, parent frame argument, exception pointers and restored FS chain. A separate direct cdecl call with an inactive scope (level -1) must return ExceptionContinueSearch (1).

The caller raises four continuable software exceptions with randomized arguments. Decimal trace digits name the visited paths. Digit 4 is the scope filter, 5 the top-level filter, 1 resumption after the raise, 2 the finally block, 3 the except body and 6 normal return to the caller. The required traces are 4126 for filter -1, 45126 for filter zero and 4236 for filter +1. A fourth 4126 trace after the except path must again resume normally. The x64 comparison requires the i386 export to be absent with error 127 and uses its regular top-level handler to resume each raise (56).

Each MSI is installed on its own clean installed-disk clone. Two processes per guest write distinct reports. Run python verify.py from this directory. The test replays V6 bytes, recorded guest output, actual caller entry samples, guest exit status and deliberate corruptions. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate runs. These cases do not establish all Windows exception models or arbitrary unwinding.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.


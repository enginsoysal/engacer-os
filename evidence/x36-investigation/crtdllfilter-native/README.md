# X36.11 — native DLL and executable exception filters

Independent AMD64 QEMU test on 09c33e7394cd876d1c28325e0cc62541ac5c8876. Development boot 43dc9065712851e9de84034334b3bdf6. No release image. No storage error 1117 observed.

Run python qa/verify.py. All 96 fields matched the Windows UCRT comparison. The probe passed synthetic exception codes directly to the two filters with actual registered handlers. The DLL filter leaves hardware fault registrations untouched. The executable filter invoked each of four handlers once. The test also checks ignored signals, default handling and continuation of search for unhandled codes. 99 mutations rejected. No physical fault or end-to-end C++ stack unwinding claim.

The DLL filter routes the C++ exception code to the shared classifier. The classifier currently has no hardware signal mapping for C++ exceptions, so the tested result is continued search. This is not a successful exception recovery.

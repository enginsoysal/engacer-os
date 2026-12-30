# X36.11 — native thread errors and performance clock, then a module address fault

Source 61b874039d9eb4ae7c746cc0b198fbf482ca73be, development ESP 26f85d679b365091c599d871ecd0beb8. Two threads kept distinct Win32 error values across KERNEL32 and NTDLL. The performance counter measured 158.61 ms against 160 ms of tick time at 100 MHz. Run python -B qa/verify.py for replay and 51 negative controls.

The isolated test observed user-mode execution followed by 0xc0000005 at 0x110186587 reading 0x701e0000. That address is the NTDLL provider token. The inferred instruction in mozglue.dll reads an image header. See isolated/README.md for the distinction between direct measurement and inference. Run python -B isolated/verify.py for the failed observation, all 35 original PE hashes and 40 negative controls. No observed 1117. Installation, browser usability and release remain open.

# X36.11 — native formatting and termination callbacks

Independent AMD64 QEMU boots. No release image. No 1117 observed. Final build 500096e3c7aafab11aa72ff14e55632c from 1774aca28401ff13a0105a56dcf694c825a2c6e0.

Run python rejected/rejected.py for the seven differences with secure wide formatting on 26f9e8ab16a5ba0db71c166480ec67ea5e96eed4. Run python format/verify.py for the retest of 51 cases and 369 bytes of stream output. 157 mutations rejected. Scope includes C locale, integer and string formatting. Other locales, options and arbitrary float formatting remain outside this claim.

Run python termination/verify.py. The independent guest compares _c_exit and two _cexit calls against the callback order recorded by tests/m14/crtexitref36.c on Windows (encoded result 1321). Two child processes use exit and _exit respectively. Their different file contents and return codes are verified. 29 mutations rejected.

# X36.11 · Named and anonymous events

Source a81eb02af085a236f7682fbd24cc503bdc4d42df, build 8c73df36e72d35f424a87f5b50f5f30b. Four QEMU development boots, no observed 1117. No ISO.

[Independent guest observations](events/README.md) include cross-encoding creation with a shared name, conflicting flags, mixed waits, separate closes of two handles, stale handles and a fresh object after final close. The i386 implementation rejects explicit security attributes. 98 altered observations rejected.

[Original helpers](vendor/README.md) reached 70 lookups and stopped at CreateProcessA. Job code 2, no registration. Another 30 altered records rejected. Replay here with python -B events/verify.py and python -B vendor/verify.py.

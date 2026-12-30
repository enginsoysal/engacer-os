# Thread-local error state and performance clocks

A freestanding application uses four native NTDLL imports and the corresponding KERNEL32 APIs inside one QEMU guest process. A worker and the main thread take turns setting different challenge-derived errors with both APIs. The reader on each thread must still see its own value after the other thread changes its error. The host checks both directions, high bits, explicit zero and invalid null counter outputs.

The verifier also checks shared clock frequency and timestamp order across both threads and both APIs. A 152 ms sleep is measured against GetTickCount. This checks relative timing within the guest. The experiment does not compare the absolute clock against external hardware.

Run python -B verify.py for replay. This diagnostic uses a development ESP, an ordinary guest MSI and an isolated disk.

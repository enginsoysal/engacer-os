# Independent AMD64 stream buffering and rand_s checks

A disposable development guest installs an independent PE using its MSI. It links four new named imports and seven existing supporting ones. The RDRAND setting is selected in control.py and the guest measures the CPUID bit independently. The same MSI runs on both variants.

For a 16-byte caller-supplied buffer the program checks the live base, current pointer and count after fputs, the queued bytes, and guard bytes. The guest marks three stages using separate small files. An outside observer pauses QEMU, reads those markers and the target directly from V6, then resumes. The expected stages contain 1 byte before flush, 14 bytes after fflush and 16 bytes after fclose. The final unbuffered write makes 17. The final two snapshots must contain all 17 exact bytes. Input tests check the read-ahead count, current logical position, correct seek relative to that position and content across sequential reads. Negative tests include invalid size, invalid mode, NULL stream and a closed stream.

The random-value test expects EINVAL for a NULL result pointer. With RDRAND exposed the test requires 16 successful calls and at least two distinct results. With RDRAND absent each call must defensively zero its output and return EIO with matching errno. No random bytes are retained. The test makes no statement about entropy, statistical properties or host hardware.

Run python -B verify.py for replay. It checks V6, marker order, CPU, static imports and report bytes. Digest-preserving consistency checks are challenged by recomputing the hashes after intentional mutation of the report or file state. Other mutations remove evidence and inject a simulated 1117.


## Rejected observation

Run python -B rejected.py for replay. verify.py is the unchanged original verifier and must fail its V6 flush phase check. These first captures occurred when the marker file name was already present but still contained zero bytes, before the marker's four-byte body was committed. The file under test measured 1, 14 and 16 bytes at those three events. The rejection replay requires these exact empty marker captures, the completed final markers, exact file bytes and all other original checks. A separate retest waits for each four-byte marker.

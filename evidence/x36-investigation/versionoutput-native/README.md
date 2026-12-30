# X36.11 — false-positive product registration reproduced

Rejected developer QEMU run on versionpe-native A, source b5edb4589606bbcf74e3b9e286d96bc1b52c3ba5. Build f3a49aa8e5e2c5a0eee4993fc4647633. SHA-256 of raw serial 12058083475f575bb5e6ef79988cb81aa261e0399f0c6d522560113ae2d1707b. Run python msi/verify.py. This must report the negative finding. Eight altered traces and five altered extraction reports rejected.

76 files including setup.exe independently matched the temporary source. In the destination, 0 of 75 distinct files listed as installed in the vendor log actually exist. Both processes returned zero. M8_JOB_DONE and product.bin existed with only logs and setup metadata instead of the program. There was no observed 1117. Installation failed.

The UTF-16 installation log was read from the private guest volume before cleanup. Its SHA-256 matches the final catalog. It is included to contrast supplier messages with actual output. The receipt code in kernel/windows8/process142.inc finish_setup_capture1412 counted any file in Drive, including a log, as sufficient output. This is a material false positive and blocks release. No installer payload, ISO or installation claim.

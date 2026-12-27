# X36.11 development runs

**No release.** These are development tests on cloned disks, not a clean installation from a final ISO. X35 remains the public release.

- [Independent host tests](qa/README.md) use RAM providers. The initial failing allocation test and its correction are preserved. They do not prove guest application behavior.
- [First launch](dev2/driver.log) ran on 3a217b9f. During review pid 8 returned 50. After the stage and run buttons, pid 9 returned 50 at the unresolved RaiseException lookup. No product was committed. The initial run with a mismatched disk ID had stopped at M6_BOOT_VERSION_MISMATCH before reaching the desktop.
- [Second launch](dev3/driver.log) used the same kernel and the ce752aad runtime. A missing dynamic export returned null and error 127 to its caller. The guest process returned 0, yet no installed files were found. Engacer reported job failure 2 and left the product list empty. This is a negative outcome. The process return alone is insufficient to identify why it exited.
- The independent input hash is 6dc28633cbd77cb1d044f339185cd467dda39397e4bcca942bfb0ddb2360c681. At the stage boundary the driver reads the exact helper back from the guest volume, comparing 95,785,328 bytes with the original Binary.WrappedExe. Screenshots, serial output, before/after inventories and checksums are within each run directory. Neither log records a spontaneous 1117. There are five desktop allocation failures in the boot statistics, of unknown relevance.

## Reproduction on a Windows development host

Use a separate disposable working directory with a copy of the reproduce scripts outside the checkout. Install the pinned toolchain and desktop build dependencies, add tools/build to PYTHONPATH and use Python 3.12 with -B -X utf8. Start with the X36.7 [baseline](../action/qa/README.md) made by base.py from the exact 6046193f development media. Keep its base folder, scratch workspace, pin.json and reference.json beside the copied scripts. Never point the harness at a physical disk. The clone must match the source before fixture preparation. The local base/disk pointer is not distributed.

1. At 3a217b9f run devkernel.py from the source root. The installed kernel build stops at the package boundary and writes a test ESP, without making optical media. Preserve its build directory.
2. Run trial36.py with the original MSI path, MSI SHA-256 and dev2 as three arguments. The driver prepares a new sparse copy, installs the matching test ESP, pairs the installation records to the development build ID, and places the matching MSI runtime and original package on the stopped volume. No preinstalled browser or helper output is supplied. This is a UEFI-only fixture. Neither installation nor upgrade from the prior build is under test.
3. For dev3 check out ce752aad, keep the same development kernel and run rt36.py before trial36.py. Pass dev3 as the third argument. The runtime files in the new clone now come from the separate runtime build. The driver records the last process output separately in the newer run. Paths use a disposable parent directory shared by both runs.
4. Inspect the final serial job status as well as the actual disk contents. The driver itself returns normally when observations have been recorded, including a failed installation. This is not a pass/fail release test.

### Additional development run

[dev4](dev4/driver.log) pairs the same 3a217b9f kernel with the db3a894c runtime. Repeat step 3 with those revisions and dev4 as the label. The interpreter supports terminating an unhandled software exception, without claiming dispatch to a registered x86 handler. The guest requested memcpy, received no address and called ExitProcess(0) after 2,239,808 guest instructions. The transaction still failed with 2. This observation does not demonstrate a successful call to RaiseException.

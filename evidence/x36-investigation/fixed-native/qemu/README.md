# Fixed-address native PE32 development tests

Source c4f2d7a97d77a47d96a744d54ecdd13f645805c5. The source comparison in native.json lists auxiliary differences in tests and evidence. No production differences were allowed by the local preflight. The installed kernel and runtime came from the developer build. No ISO was built or booted. pin.json names the older donor disk only.

Four independent sparse clones of that installation were used, one QEMU boot each at 512 MiB. On stopped copies the harness paired the development build ID and CRC in existing installation records, replaced the EFI partition contents, runtime8.elf, msi.dll and msiexec.exe and added test inputs. Other desktop assets came from the donor disk. This is a development check of installed components. It does not exercise OS setup or upgrade.

The two synthetic MSI controls use the same PE32 source and linker settings except for the absolute preferred base. Neither has a relocation directory. The private data start is derived independently by reading the linked section headers. The positive control checks memory behavior and four QEMU mapping observations. The outside control begins at the exclusive end of the reserved window. The Firefox case checks original MSI and helper hashes, staging, refusal and removal of the temporary copy. A refusal does not establish application compatibility.

Run python -B verify.py for recorded evidence. To repeat use Windows Python 3.12 AMD64, the original project dependencies, LLVM, QEMU and 7-Zip. Run devkernel.py from the repository root with tools/build on PYTHONPATH. BASE is a directory containing base.json and a disk text file pointing to a matching existing clean installed image. For each of fixedpages and outsidepages run rebuild.py from the corresponding directory, then from the repository root run control.py KIT/CASE/inputs BASE CASE with the kit path and case name substituted. Original binaries are excluded. Running fixtures.py in a copy generates a fresh test MSI, metadata and challenge with a new product identity. For the vendor case run checksource.py MSI then trial.py MSI SHA256 nativefirefox BASE with the original file and digest from reference.json. All trial scripts use fresh directories under ../dev36.
The review worker explicitly returned 50. Cleanup removed the staging file and left the generation record and staging directory. No installed application was created. Boot diagnostics include intentional isolation faults and desktop allocation-failure counters, which are distinct from the Windows test result. Checks for 1117 cover the captured logs and notices.



## Observed boundary and repeat

The 0x400000 build installed and ran, with its private data at 0x404000. The first run's third external mapping observation returned only a non-user entry. It stays recorded as unverified. For the repeat use repeat.py KIT/fixedpages/inputs BASE repeatpages. The sampler records every nonempty matching interval and retries only while it cannot see a user mapping. The independent verifier checks all four user samples, including the first private page read-only and its writable neighbor. The functional checks compare all 39 report records against the input words and expected transitions.

The 0x580000 executable installed with matching bytes but was refused when opened. In outsidepages/run.png the picker explicitly says “The selected executable could not start in this installed app.” The verifier checks the reviewed screenshot hash, process log and missing output file. The UI provides a generic reason. The differential test establishes observed behavior at these two addresses.

The supplied scripts reproduce the trials on matching inputs. For fresh controls use separate fixtures.py copies and keep the newly generated IDs, MSI hashes and challenges. The evidence verifier includes pins for this particular run.

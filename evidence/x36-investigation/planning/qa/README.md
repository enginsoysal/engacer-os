# X36 wrapper-only host planning checks

52 independent host sessions matched the expected results. Each session feeds msia_prepare_read147 through a bounded byte reader, invokes msia_wrapper36 and closes the plan. All tracked allocations were released. The original Mozilla packages, embedded programs and ordinary MSI were used as data only. No ISO was booted and this test makes no installation or browser execution claim.

The host DLL links the production database, planner, costing and SHA-256 sources. The repository test adapter supplies allocation and string routines. The case-insensitive comparison comes from the production runtime. An unexpected syscall, process exit or diagnostic print fails the test. The W8_INSTALL and W8_PREVIEW labels describe mailbox modes during planning. This test does not call the review service or install entry point.

The script checks SHA-256 of both supplied Mozilla packages. Windows Installer reads their tables in read-only mode. Expected ordinals come from sorting the numeric execute sequence. Expected arguments are expanded independently from Property and CustomAction text for each manually selected branch.

- 16 cases cover the default, extract, named-directory and path alternatives in each mode for both Firefox and Thunderbird. The selected x86 action index, source, argument bytes and sequence must agree. Changing a session property and retrying planning must leave the owned snapshot intact and return 87.
- Six install-mode refusals cover preexisting Installed, REMOVE and REINSTALL values on those same packages.
- 26 cases use 13 synthetic MSIs in both modes. Cases include a PE32+ data fixture, no matching action, two matching actions, missing or invalid Binary payload, InstallFiles, registry rows, a later property change, a false launch condition and five late maintenance assignments.
- Two cases use the ordinary repository 7-Zip MSI. It must remain outside the wrapper route.

The initial planner allowed a type 51 action assigning REMOVE=ALL before the deferred action. In the corrected planner this is refused with 50. Restoring the previous property-only check in a temporary source copy causes a test failure again. The ten other compiled changes check condition handling, cardinality, architecture, index, missing stream, registry exclusion, launch condition, argument ownership, release and data integrity. Each change must compile and be rejected at the expected assertion. No tracked product file is changed.

## Reproduction

From the matching Engacer source checkout on Windows x64, use CPython 3.12 with msilib and LLVM clang and lld-link on PATH. Supply a folder containing the unchanged Firefox 160.0.1 and Thunderbird 140.6.0esr en-US win64 packages named firefox.msi and thunderbird.msi. Their hashes appear in check.py. Run the following with the actual paths.

    python -B path/to/run.py path/to/msi-folder

Compare the output with proof.txt. The first line pins source digests. The generated synthetic MSI identities vary. SHA256SUMS covers the portable host evidence.

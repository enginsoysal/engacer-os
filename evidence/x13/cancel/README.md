# X13 independent cancellation and missing-export checks

The test starts from a SHA-256 checked, stopped guest disk installed from the ISO identified in source.json. The script also hashes the local ISO, compares its build manifest, checks the debug artifacts and checks the guest build banner at each boot. It stages three fresh x64 MSI inputs in Downloads on a byte-identical disposable clone. QEMU boots from disk without an ISO or networking. These are generated test apps using the same fixture generator as the main X13 test. Their results describe the tested import and cancellation paths only.

## Reproduce

From the target source checkout after building media and preparing its matching installed base with tests/m14/h08_base.py, run Python 3.12 on Windows with the repository's QEMU, native image helper and LLVM prerequisites including llvm-readobj. Copy the supplied scripts directory to a writable temporary directory and run from the checkout root.

    python C:/temp/scripts/cancel.py C:/temp/installed/base trial

Use a fresh output name per run. The scripts use assert, so leave Python optimization disabled. Product GUIDs, DLL filename and expected return values vary by run. For an X12 comparison, use a matching checkout and base and add --baseline. That comparison expects no contextual help and opens the generic Add dependency picker instead.

## What to verify

1. Check fixtures.json, the LLVM import/export reports and installed-files.json. Both products have the same executable hashes. Only beta has the DLL. It exports BundleIdentity. The bad executable imports NoSuchExport from the same DLL.
2. In control.txt beta returns its own random value. In missing-export.txt the loader identifies the installed DLL and missing symbol. The launch fails before the program emits its completion marker. Controls 12308 and 12309 must be absent for beta. There must be no saved request for beta.
3. In absent-module.txt the same good executable fails in alpha because its DLL is absent. Control 12308 must be present for alpha. A request must survive a cold boot.
4. In selected.png the user has selected gamma.msi through contextual help. Cancel must close the picker and emit M128_PICKER_CANCELLED without launching a new worker. Compare selected-target.json with cancelled-target.json. The transient maintenance target in guest memory must be zeroed and the product controls must return. Compare before-files.json and after-files.json for names, directory markers and SHA-256 values under the Windows application, Windows data and Downloads roots. The original saved request must remain unchanged.
5. Files prefixed with generic- document a second cancellation in beta through ordinary Add dependency. Both cancellation routes must clear the in-memory target. After another cold boot alpha still needs the module. Beta must still return its original value. Inspect still-missing.txt and still-present.txt.
6. Each serial log is checked for storage error 1117, hexadecimal 0x45d status, ERROR_IO_DEVICE and quarantine indicators. The detector is checked with synthetic positives before launching QEMU. This observation covers the recorded runs only.

The QEMU arguments replace the local test directory with TEST_ROOT. Serial logs and PNG screenshots come from the guest runs. The evidence omits disk images, binaries and temporary build outputs.

## Display observations

Inspect absent-module.png for the owner, DLL and assistance options. Compare cancelled.png and generic-cancelled.png for the restored product and its registered file count. The byte counts in payload-sizes.json come from fixture binaries matched to installed hashes. The captured output in control.txt and still-present.txt contains the return value.

# X13 independent QEMU test

Three generated x64 MSIs isolate one difference. Alpha and Beta contain byte-identical executables. Only Beta has the randomly named DLL. Gamma supplies a different build under the same name. The two DLLs return distinct random integers. The probe prints the actual GetLastError or export value. It contains no expected value. This tests a direct import and a local MSI, not general Windows software compatibility.

## Inspect the saved evidence

From this directory, run `python verify.py main baseline`. No dependencies beyond Python 3.10+ standard library are needed for this step. The checker reads the PE import tables, compares original and installed hashes, checks source paths and mapped-image FNV values, reads the saved request and confirmation records, and matches guest job outcomes to the serial logs. Six altered copies in memory must be rejected. These mutations test the checker. They do not modify the kernel. A consistent evidence set cannot authenticate itself. To repeat the behavior, run the guests below.

* `baseline` is the X12 comparison. It uses the same three MSIs as `main/inputs`. The old runtime failed on the missing required import without offering help.
* `main/normal.log` records two standalone installations by double-click and confirmation. Each later log comes from a new QEMU process without the ISO. See `source.json` for the ISO, build ID and initial disk clone hashes.
* `classification.log` covers the optional missing library (126 and continued execution), a successful peer call, a missing export in an existing DLL and the missing required DLL. Only the last should offer Resolve. Compare `*-controls.json`, console output and screenshots. 12308 means Resolve, 12304 means manual addition. The job failure status is distinct from the module error 126.
* `classified-alpha.bin` contains the on-disk generation, owner, DLL, machine, unknown-version marker and error. The owner is independently recomputed from user, installation GUID and generation.
* `cancel.log` and `cold.log` cover review, Back, shutdown of the VM and another boot. The review header ties the selected package to Gamma's digest and GUID. The ticket ties the install target to Alpha and the saved request. File hashes cover regular files below /Applications/Windows, /Data/Windows and the owner's Downloads. Other paths and metadata are outside that comparison.
* Opening the picker created /Users/Owner/AppData/file-dialogs12.bin (792 bytes). See `cancel-picker-changes.json`. Back left the product files and request intact. This is not a claim that the desktop never writes to the disk. `*-selection.bin` contains the live selected product header, paired with the recorded controls. The generic installer text mentions registry and shortcuts. No such entries are authored by these test packages.
* `positive-source.json` identifies an independent clone of the post-cancel disk. `positive.log` covers explicit confirmation. `resolved.log` and `bound.txt` cover actual execution after a further boot. Compare `peer-final.txt` and `resolved-files.json`.
* UI caveat in `confirmed.png`. The top-level status still reads “Not installed” for Gamma after private installation. Gamma has no standalone product root. The status does not distinguish this from a failed private installation. Use the private files and observed export after cold boot to check the outcome.
* Each `*-1117.json` lists matching serial diagnostics. No match means no observed matching error or quarantine during these runs. This does not exclude other storage problems.

## Repeat the guest tests

Use Windows x64, CPython 3.12 with msilib, the project test dependencies, pinned LLVM tools, llvm-rc on PATH and QEMU. Do not use Python's -O flag. Copy this directory to a writable test directory outside the checkouts. Run each command from the relevant built repository root, with the matching dist manifest, ISO and symbols. For exact media, compare the SHA-256 printed at installation with the applicable source.json. A rebuild with a different build ID or ISO digest is a different experiment.

The standard tests/m14/h08_base.py installer creates an owned 2 GiB sparse disk, drives the wizard, then stages the unmodified CMake 4.5.1 Windows x86_64 MSI in Downloads on the stopped disk. That MSI is a required input of the shared base builder. It is not executed in this test. The test runner checks the source disk, clones it and adds only the three input MSIs to the stopped clone. QEMU receives UI input. Guest memory reads observe controls, state and output.

Set PowerShell variables `$qa` to the external test directory, `$cmake` to the original CMake MSI and `$tmp` to an existing scratch directory. Use fresh output names.

```powershell
# X12 build root
python "$qa/install.py" "$tmp/base12" "$cmake"
python "$qa/run.py" "$tmp/base12" oldrun --baseline --inputs "$qa/main/inputs"

# X13 build root
python "$qa/install.py" "$tmp/base13" "$cmake"
python "$qa/run.py" "$tmp/base13" newrun --inputs "$qa/main/inputs"
python "$qa/verify.py" "$qa/newrun" "$qa/oldrun"
```

For fresh random inputs, omit --inputs on X12, then use "$qa/oldrun/inputs" on X13. Reruns create disk references, local VM arguments, raw screenshots and build intermediates. Keep those local.

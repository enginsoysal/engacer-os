# X14A · Original x64 Win32 editor

[Upstream source](https://github.com/svedev0/win32-text-editor/tree/33e3029980b5c22101ba512dc03680487b14596b) · MIT license in source/LICENSE

The test compiles the original 2024 editor source for Windows AMD64 using clang and a static Microsoft C runtime. The executable has no Engacer-specific code. This is a source build, not a publisher-supplied binary. QA creates an MSI containing only the unchanged compiled editor. It is not an upstream MSI. The editor uses a real Win32 Edit control, File menu, common file dialogs and CreateFileW / ReadFile / WriteFile.

## Inspect the saved run

From this directory run `python -B verify.py`. It reads observations, not the live system. It rejects altered copies in memory that substitute the original document for the result, add a cancelled file, change the text drawn on reopening, remove the process identity or inject error 1117. Hashes protect consistency and do not authenticate the evidence.

1. source.json identifies the installation and matching disk clone. build.json records the exact editor build and upstream blob identities. fixture.json identifies the generated MSI, product ID and randomized text.
2. On the stopped clone, the runner puts the MSI in Downloads and a random single-line UTF-8 sample in Documents. In the first QEMU boot, a double-click in Files invokes the MSI flow. The runner confirms installation and checks the executable SHA-256 against its build. See installed-disk.json.
3. On the next boot the runner selects the installed program via Windows Apps. It follows File > Open, selects sample.txt in Documents, focuses the edit field, presses End and types the random suffix. Compare opened.png with edited.png and their recorded drawing commands.
4. Save as is first cancelled after typing cancel.txt. The edited buffer must survive. Save as then writes result.txt. The runner dismisses the information dialog and closes the program. saved-disk.json checks every file in the three monitored trees (Documents, Downloads, installed editor). Only result.txt may be added. The stopped disk is read independently through the host-side V6 extent reader. The saved files alongside this README are the actual document bytes.
5. The third boot launches the editor again. Its initial screen contains the upstream example. Opening result.txt must display the exact edited document. Compare restart.png and reopened.png. The two successful process exits, unchanged source file, matching saved bytes and the input file paths are checked independently of the message box. No disk editor operates while QEMU runs. Serial logs and the -1117.json files cover these boots.

## Repeat the live run

Copy this entire directory outside a clean matching Engacer build checkout to a writable Windows folder, for example C:\temp\editor14. Keep source files byte-identical. Use Python 3.12 with the desktop test requirements, the same LLVM/Windows SDK toolchain, QEMU, OVMF and the ordinary installed base referenced in the release evidence. Use fresh output names. Do not enable Python optimization.

From the matching source checkout with its dist manifest, ELF files and maps:

    python -B C:\temp\editor14\build_editor.py
    python -B C:\temp\editor14\run.py C:\temp\installed\base trial

The generated package ID, file contents and output timestamps vary. Different compiler or SDK versions can also change the executable digest. The test binary and Microsoft runtime are not distributed here. The QEMU arguments replace the test folder with TEST_ROOT. The live test uses ordinary pointer and keyboard input plus read-only guest observations.

## Limits

This tests Open, a short single-line edit, Save as, cancellation and opening the saved copy after a fresh start. It does not cover overwriting the original, every character encoding, long documents, all editor commands, installation of a publisher MSI or Notepad++. The static path field is outside the visible 760 × 500 client layout in this run. The test verifies the actual content rendered by the Edit control and the disk bytes instead. The original source includes its own buffer sizing choices. Use a disposable guest and generated input only.


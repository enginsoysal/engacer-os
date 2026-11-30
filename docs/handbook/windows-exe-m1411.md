# Install and remove the supported Windows x64 EXE in M14.11

This walkthrough uses the unchanged **SumatraPDF 3.6.1 x64** installer.
It demonstrates the original installer and uninstaller windows running
inside Engacer OS, with the original package tied to the supported profile.
PDF reading, preview and filter behavior are outside the exercised tasks.

## Review the original installer

Save `SumatraPDF-3.6.1-64-install.exe` in your Downloads folder. The
tested file is 11,075,960 bytes. Compare the original with this SHA-256.

```text
1eee71cccd2ea6e94d5bcea54ee2f759844da3e1a0ee2f6045035b1d17b94381
```

Open **Windows Apps**, choose the file and select **Review installer**.
Read the detected identity and declared operation. Choose **Install app**
to see the destination and original command before confirming.

![Windows Apps identifies the original SumatraPDF x64 installer](images/m1411/exe-sumatra-source-review.png)

![Engacer OS reviews the app install and destination](images/m1411/exe-sumatra-install-confirmation.png)

## Complete the original install

Use the original setup window and choose **Install SumatraPDF**. Keep the
reviewed default destination, `C:\Program Files\SumatraPDF`. Wait for the
original window to report completion, then close it with the title-bar
**X**. Wait for Windows Apps to finish verifying the result.

![Original installer window before installation](images/m1411/exe-sumatra-original-setup.png)

![Original installer reports completion](images/m1411/exe-sumatra-original-installed.png)

![Windows Apps after verification of the original EXE installation](images/m1411/exe-sumatra-installed.png)

## Remove it with the original uninstaller

After returning to Engacer OS, open **Installed apps** and choose
SumatraPDF. Select **Remove app** and review the request. Confirm, then
use the original uninstaller window. After it reports completion, close
it and let Windows Apps verify the removal. The tested installation's
personal sample document retained its original contents.

![Windows Apps removal review for SumatraPDF](images/m1411/exe-sumatra-remove-confirmation.png)

![Original uninstaller window ready to remove SumatraPDF](images/m1411/exe-sumatra-original-uninstaller.png)

![Original uninstaller shows its completion state](images/m1411/exe-sumatra-original-removed.png)

![Windows Apps verifies the original removal](images/m1411/exe-sumatra-removed.png)

## Review the source again to reinstall

Select the same unchanged installer and repeat the original install
workflow. On an interrupted EXE operation, save the inventory details.
The EXE profile can retain a protected record for inspection. Keep it
while diagnosing the operation.

![The EXE profile is verified again after reinstalling](images/m1411/exe-sumatra-reinstalled.png)

The exact M14.11 QEMU sequence completed install, removal after an
independent boot and reinstall after another independent boot. The
test compared installed payload hashes and shortcut targets, and
verified that an existing personal document retained its contents.

[EXE lifecycle and screenshot receipt](images/m1411/exe-sumatra-captures.json)

[Installed apps and MSI recovery](windows-m1411.md) · [Earlier EXE installer reference](windows-m148.md) · [Scope and tested artifacts](../releases/m1411-v0.14.11.md)

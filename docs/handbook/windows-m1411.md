# Install and manage supported Windows x64 apps in M14.11

## Inspect an installer

1. Save the original, unchanged installer in Downloads. Keep its vendor
   filename and verify the checksum where one is provided.
2. Open **Start**, search for **Windows Apps** and launch it.
3. Choose **Choose installer...**, browse to the file, select it and choose **Open**.
4. Choose **Review installer**. Read the detected identity and status.
   Review reads installer metadata without running custom actions.
5. For a supported profile, choose **Install app** and review the original
   command and target before confirming. **Go back** leaves the confirmation.
   If the app is unknown or the source changed, keep the diagnostic and
   select the unchanged original for a supported profile.

![Windows Apps before installation](images/m1411/windows-apps-initial.png)

![Windows Apps opens its installer picker](images/m1411/windows-apps-picker.png)

![The unchanged bundled 7-Zip MSI selected in Downloads](images/m1411/windows-apps-file-selected.png)

![Windows Apps identifies the original 7-Zip package during review](images/m1411/windows-apps-msi-reviewed.png)

## Install the tested 7-Zip MSI

The VMware release test installed the supported original 7-Zip 26.06 MSI
using Windows Apps. The screen below shows ownership verification near
the end of installation. Wait until the job finishes before trying to
launch or manage the product.

![Confirmation before installing the reviewed package](images/m1411/windows-apps-install-review.png)

![M14.11 Windows Apps verifying ownership after installing 7-Zip](images/m1411/windows-msi-ownership.png)

![M14.11 Windows Apps reports that the product is installed](images/m1411/windows-apps-installed.png)

### Cancel a running installer task

While the supported MSI task is running, choose **Cancel task**.
Wait for the result, then open **Installed apps** to inspect its state.
In the test the cancellation was confirmed, uncommitted file writes
were discarded, and the sample document remained in Documents.

![Supported 7-Zip MSI task in progress](images/m1411/windows-msi-task-active.png)

![Windows Apps confirms the MSI cancellation](images/m1411/windows-msi-task-cancelled.png)

![Installed apps and recovery inventory after cancellation](images/m1411/windows-apps-after-cancellation.png)

### Recover a supported MSI after an interruption

Start Engacer OS again, open **Installed apps** and look for the
interrupted product. Select its entry and choose **Recover app**
when offered. Read the operation and select **Finish recovery**.
The app uses the durable product record to recover that specific
installation. If the inventory instead asks you to inspect an
interrupted EXE, preserve the application files and the protected record.

The test interrupted a disposable QEMU guest during MSI ownership
verification, while the transaction was recorded and before installation
commit. The next boot offered recovery. It reported completion, removed
the unfinished product entries and preserved the original document bytes.

![MSI ownership check before the test interruption](images/m1411/windows-msi-before-interruption.png)

![Recovery inventory after booting the interrupted installation](images/m1411/windows-msi-interrupted-inventory.png)

![The selected MSI product offers Recover app](images/m1411/windows-msi-recovery-offered.png)

![Finish recovery confirmation](images/m1411/windows-msi-recovery-review.png)

![Windows Apps reports the completed recovery](images/m1411/windows-msi-recovery-complete.png)

## Open the 7-Zip file manager

For the supported installed product, **Open file manager** opens the
original x64 7-Zip window. The release VMware check exercised launch,
moving the window and closing it with the title-bar **X**. The report
limits its claim to those window operations. The underlying Windows Apps
output can display unresolved API exports alongside a working window.

![Original x64 7-Zip window open in M14.11](images/m1411/windows-original-file-manager.png)

![Original x64 7-Zip window after moving it](images/m1411/windows-original-moved.png)

![Windows Apps after the original window closes](images/m1411/windows-original-closed.png)

### Open an executable in its installed bundle

In **Installed apps**, select 7-Zip and choose **Open app executable**.
The picker opens inside the selected application's bundle. Select the
owned executable and open it. The QEMU example selected `7zFM.exe`
and observed its real window.

![Executable picker inside the selected installed bundle](images/m1411/windows-owned-executable-picker.png)

![Original 7zFM.exe selected in the owned bundle](images/m1411/windows-owned-executable-selected.png)

![The selected 7-Zip executable opens its window](images/m1411/windows-owned-executable-opened.png)

## Run the bundled 7-Zip console examples

On the installed 7-Zip entry, open **Details** to see package information.
**Run 7-Zip console** runs the bundled console check. **Create test archive**
creates a sample archive in Documents, and **Extract test archive**
extracts its sample document to a separate folder. Both steps use the
original supported console program. In QEMU, the original and extracted
document bytes matched. **Licenses** opens the program's license text.

![Windows Apps package details for installed 7-Zip](images/m1411/windows-7zip-package-details.png)

![Output from the original x64 7-Zip console check](images/m1411/windows-7zip-console-output.png)

![The original console reports a created test archive](images/m1411/windows-7zip-archive-created.png)

![The original console reports a successfully extracted sample](images/m1411/windows-7zip-archive-extracted.png)

![Windows Apps license display](images/m1411/windows-7zip-licenses.png)

## Manage an installed app

Open **Installed apps** and choose the product. Available actions depend
on the registered product, its state, its supported profile and the
availability of an original or cached installer. Read the confirmation
before starting repair, update, removal or a supported recovery action.
Keep the installer if you might use it for repair or reinstall. For
interrupted jobs, read the recovery record before trying the operation
again. MSI recovery is profile-specific. An interrupted EXE record can
require inspection without automatic rollback.

![Installed apps and recovery inventory after installing 7-Zip](images/m1411/windows-apps-inventory.png)

![The registered 7-Zip product and available actions](images/m1411/windows-apps-registered.png)

### Repair from the cached MSI

Choose **Repair app** on the installed product. Review the confirmation
and choose **Repair app** again. The supported MSI repair verifies the
original application files and uses the cached installer for missing or
changed files. Wait for the result before launching the program.

![7-Zip repair confirmation in M14.11](images/m1411/windows-apps-repair-review.png)

![Windows Apps after successful MSI repair](images/m1411/windows-apps-repaired.png)

### Review and apply an update

Use **Choose installer...** to select the newer MSI, then select **Review
installer**. For a compatible update to a registered product, choose
**Update app**, read the confirmation and confirm it. If the identity,
layout or registration differs beyond what the update supports, keep the
current installation and review the reported result before retrying.

This QEMU example uses the project's 7-Zip update test fixture. It
demonstrates the update controls and the resulting status on M14.11.

![A compatible update offers Update app after review](images/m1411/windows-update-available.png)

![Update confirmation for the selected installed product](images/m1411/windows-update-review.png)

![Windows Apps after applying the tested update](images/m1411/windows-update-completed.png)

A file named with the MSI extension can still have invalid contents. Review
shows the rejection and leaves the install and update actions unavailable.
Select a valid original installer if you picked the wrong file.

![Invalid MSI review with install and update unavailable](images/m1411/windows-invalid-msi-review.png)

### Remove an installed MSI

Select the product and choose **Remove app**. Review the removal and then
confirm. Wait until Windows Apps reports completion. In the QEMU test,
all three installer jobs reported success and the existing Welcome.txt
document remained in Documents.

![7-Zip removal confirmation in M14.11](images/m1411/windows-apps-removal-review.png)

![Windows Apps after successful MSI removal](images/m1411/windows-apps-removed.png)

## Check a Windows executable without launching it

Choose **Check a Windows file**, select an EXE or DLL and open it. Read
the PE report and use **Previous** or **More output** to browse the
output when offered. Layout and import inspection can identify the
file's architecture and declared requirements. It leaves installation
and execution to their separate workflows. If the file is malformed,
select the original executable again and compare its checksum.

![Windows Apps file picker for read-only inspection](images/m1411/windows-pe-inspect-picker.png)

![Windows Apps reports the layout of a tested x64 apphost](images/m1411/windows-pe-inspect-result.png)

![Windows Apps rejects an invalid executable](images/m1411/windows-pe-inspect-invalid.png)

On a Windows development host, the repository's inventory script also
reads PE headers and recognized managed sidecar declarations. Run it from
the source checkout. Keep the executable, configuration and package
identity together when investigating an app.

```powershell
pwsh -NoProfile -File tests/m14/runtime_inventory1411.ps1 -Image .\MyApp.exe
```

Look at the machine architecture, CLR header and the declared frameworks
or framework version. A CLR metadata version can be shared by different
runtime families. A modern apphost can be native while its sidecar declares
.NET. Use the declarations and the activation output together.

## What the runtime tests establish

The release exercised app-private .NET Framework 4 and .NET 8.0.34,
private COM and WinRT activation, same-named services in different apps,
and dependency loading after a window opens. These are bounded x64
compatibility tests. Match an application's exact version and required
functions to the release evidence before relying on it. Standalone x86
application workflows and general Windows application compatibility are
outside the verified M14.11 scope.

### Read a dependency failure

The tested delayed-load fixture opened its window before requesting an
app-owned dependency. The evidence records the owning app, DLL name and
error. Match the activation record to the same executable and bundle in
your report.

| Code in this fixture | Observed condition |
| --- | --- |
| 1150 | A declared dependency had the wrong version. |
| 216 | The dependency architecture did not match. |
| 1059 | The graph had a cycle. |
| 126 | A required dependency file could not be found. |

The supported local COM test exercises an app-provided marshaling round
trip. The private WinRT test distinguishes missing registration from
apartment mismatch. The same-name service and pipe tests verify that one
app can stop its own instance while the other continues. Managed assembly
cache checks enforce 64 MiB of allocated space and 128 files/directories
per app across profiles. Verified deletion can free space. These providers
use installed app ownership. Keep the application bundle's files and
registrations together.

[Delayed DLL activation evidence](../../evidence/M14/11/private-dependency-window-qemu.json) · [WinRT diagnosis](../../evidence/M14/11/private-winrt-qemu.json) · [Same-name services](../../evidence/M14/11/simultaneous-services-qemu.json) · [Assembly-cache limits](../../evidence/M14/11/cache-quota-limit-qemu.json)

[M14.11 release scope and acceptance evidence](../releases/m1411-v0.14.11.md) · [Earlier supported MSI walkthrough](windows-m147.md)


[Install and remove the supported Windows x64 EXE](windows-exe-m1411.md)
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

## Open the 7-Zip file manager

For the supported installed product, **Open file manager** opens the
original x64 7-Zip window. The release VMware check exercised launch,
moving the window and closing it with the title-bar **X**. The report
limits its claim to those window operations. The underlying Windows Apps
output can display unresolved API exports alongside a working window.

![Original x64 7-Zip window open in M14.11](images/m1411/windows-original-file-manager.png)

![Original x64 7-Zip window after moving it](images/m1411/windows-original-moved.png)

![Windows Apps after the original window closes](images/m1411/windows-original-closed.png)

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

## What the runtime tests establish

The release exercised app-private .NET Framework 4 and .NET 8.0.34,
private COM and WinRT activation, same-named services in different apps,
and dependency loading after a window opens. These are bounded x64
compatibility tests. Match an application's exact version and required
functions to the release evidence before relying on it. Standalone x86
application workflows and general Windows application compatibility are
outside the verified M14.11 scope.

[M14.11 release scope and acceptance evidence](../releases/m1411-v0.14.11.md) · [Earlier supported MSI walkthrough](windows-m147.md)

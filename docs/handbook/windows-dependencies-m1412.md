# Windows app dependencies in Engacer OS M14.12

Open **Windows Apps** from Start. Choose a Windows x64 MSI from Downloads and select **Review installer**. Review reads the package details and reports whether the installer can proceed. To install it as its own application, choose **Install app** and confirm.

## Add a private dependency

Use either of these routes when one installed app needs the package:

- In **Installed apps**, right-click the target app and choose **Add dependency**. Select the MSI and review it.
- When opening an MSI on its own, review it, open **Advanced options**, and select the target app.

Check the app name on the confirmation screen before choosing **Install dependency**. Each selected app gets its own files and registry effects. If two apps require the same component, install it for each app.

Some Windows programs report a missing dependency when they start. Open the installed app in **Windows Apps** to see its saved request, including the architecture and version. Select **Download MSI** and enter the HTTPS address from the publisher, or put the appropriate installer in Downloads and select **Resolve dependency**. Return to Windows Apps to review the MSI and check the target app before confirming. After installation, run the app again and use the feature that needed the dependency.

Revision 3 accepts supported x64 MSI packages as standalone apps or private
dependencies. For a supported x86 MSI, choose an installed x64 app as its
owner. Supported x86 helpers can use that app's private file and registry views.
See the [milestone evidence](../milestones/m14-12.md) for tested packages.

## Review an MSI requested by a setup

When a supported x64 setup requests an MSI, open its owning app in
**Installed apps** and choose **Review setup MSI**. The review shows the
requested property values under **Setup MSI options and installer details**.
Check those values and the selected app before choosing **Install dependency**.
You can return to this request after restarting Engacer OS. If the saved
request or source changes, review it again before confirming.

## Repair, update, and remove

1. Save your work and close the Windows app before managing its dependencies.
2. In **Installed apps**, open the app and choose **Dependencies**.
3. Select the component. **Repair dependency** uses the saved MSI. To update, choose the newer MSI, review it, and select **Update dependency** when offered. **Remove dependency** removes the selected app's copy.
4. Open the app and verify the feature again. If Windows Apps offers recovery after an interruption, inspect the affected app's entry before repeating the operation.

To uninstall an app with private dependencies, remove those dependencies
from the app's **Dependencies** list first. Remove dependents before their
prerequisites. Then return to the app and choose **Remove app**.

## Install an EXE as a standalone app

In **Windows Apps**, choose the x64 installer from Downloads, select
**Review installer**, then choose **Install app** and confirm. Complete the
original installer and close its window. The new app appears under
**Installed apps** only after Engacer OS saves and verifies its private
files and the original installer.

Open the app and choose **Open app executable** to run its installed program.
Its **Dependencies** page provides **Repair saved EXE** and **Update EXE** for
the saved setup. To remove the app, close its running programs, open the
installed entry, and choose **Remove app**. The download stays in Downloads.

The [standalone 7-Zip test](../../evidence/M14/12/development/qemu-standard-standalone-exe-removal.json)
covers installation, a disk-only launch, removal, and a second disk-only boot.

## Run, repair, and update a private EXE setup

1. Choose the x64 setup EXE from Downloads and select **Review installer**.
2. Select **Choose target app** and pick the installed app that needs the setup.
   Check its name on the confirmation screen, then run the reviewed setup.
3. Finish the original setup, including its **Close** or **Finish** action.
   Windows Apps saves the verified program files and the original installer
   inside that app's private storage.
4. To run an installed executable, open the owning app, choose
   **Open app executable**, and browse through
   `.Engacer / Setup / <dependency ID> / Drive` to the installed program.

To repair it, open the owner's **Dependencies** and choose **Repair saved EXE**.
Complete the original installer from there. Windows Apps uses the saved copy,
so the file in Downloads can be removed after a successful install.

To replace it, choose **Update EXE** beside the matching entry and review the
replacement installer. The existing copy remains available if setup is
cancelled or the machine stops before the update is committed. After a
restart, reopen the same dependency and retry the update. Removing the
whole app also removes its private EXE setup files.

The [QEMU 7-Zip update and recovery report](../../evidence/M14/12/development/qemu-original-7zip-exe-update-recovery.json)
covers this workflow with 7-Zip 26.01 and 26.06. Installer compatibility
depends on the APIs and setup actions the package uses.

## Resume a verified SumatraPDF operation

The dedicated recovery entry applies to the original SumatraPDF 3.6.1
x64 installer. Its SHA-256 is
`1eee71cccd2ea6e94d5bcea54ee2f759844da3e1a0ee2f6045035b1d17b94381`.
Engacer OS checks that exact installer, its expected payload inventory
and its shortcuts. Other builds must be assessed separately through
the ordinary installer review. This recovery scope does not qualify
the PDF reader's features.


If **Finish installation** appears in an interrupted SumatraPDF entry, the
installer has already passed Engacer OS's checks. Choose it to recheck the
files and shortcuts and complete registration for that installation. An entry
that says **Inspection required** needs its saved files and record preserved.

### Finish removal

Open **Windows Apps**, select **Installed apps**, and open the interrupted
SumatraPDF entry. If **Finish removal** appears, use it after the original
uninstaller has removed the app folder and shortcuts. Engacer OS verifies that
those effects are complete before closing the saved removal record. If the
entry calls for inspection, keep its files and recovery record.

The [QEMU removal recovery report](../../evidence/M14/12/development/vm-exe-removal-recovery.json)
covers this step after a disk-only restart.

These instructions describe the installer routes in development. Package support and release qualification are tracked in the [M14.12 milestone and test reports](../milestones/m14-12.md).

## MSIX publisher review

A schema 3 distribution profile for an M14 build can declare
`msix_publishers` as a list of up to 32 lowercase SHA-256 fingerprints of the
DER signing certificates. The build compiles those fingerprints into the
installer worker. Use `tools/build/m14.py --stage 12 --development --profile`
with the profile path under `distros/`. Omit the list to use the default
policy, which has no enrolled MSIX publishers.

Windows Apps checks the package signature and manifest publisher. It reports a
publisher as trusted by the distribution only when its certificate fingerprint
matches the profile and its code-signing usage and current UTC validity pass.
For a supported x64 desktop package, choose Install app after review.
Open the installed app in Windows Apps to start an executable from its
Package folder or to repair it from the private MSIX cache. To apply a newer
package for the same app, choose that installer, review it and select Update
app. If an install or removal was interrupted, choose Recover app from the
installed apps list. Removal saves untracked files from the app bundle under
Documents > Recovered applications.

### Install and maintain a private framework

Choose the x64 framework package and review its publisher. For a trusted
framework, open **Advanced options**, select the installed app that needs it,
and confirm **Install dependency**. If the framework requires other packages,
place the trusted prerequisite packages beside it as `<framework-name>.msix`
and review the displayed order. Confirm once to install the chain for the
selected app. You can also install prerequisites separately for that app.
Windows Apps checks names, publishers and minimum versions and keeps a
prerequisite while another installed framework requires it. If a
desktop package declares a framework, its review shows the required name,
publisher and minimum version. Place each required package beside the desktop
package as `<framework-name>.msix`. Confirm **Install app** after the review
lists the full trusted chain. If installation stops after the app is
registered, review and confirm the same original desktop package again to
finish installing its frameworks.

In M14.12 revision 2, the next disk boot rolls back framework components
added by an interrupted chain. Packages present before the chain started are
kept. To retry, open the original package, review the chain and confirm the
same app again. Keep the downloaded prerequisites together until installation
finishes.

Open **Installed apps**, select the owner, and choose **Dependencies** to
see its frameworks. **Repair dependency** uses the private source cache.
To update a framework, select it, choose and review the newer package, and
confirm **Update dependency**. **Remove dependency** removes the selected
app's copy when the app and its other frameworks no longer require it. To
remove a desktop MSIX together with its declared private framework chain,
select the desktop app and choose **Remove app**. If the operation is
interrupted, select the same app after restart and choose **Recover app**.
Modified files are kept in **Documents > Recovered applications**.
Support for MSIX manifest extensions remains in development.

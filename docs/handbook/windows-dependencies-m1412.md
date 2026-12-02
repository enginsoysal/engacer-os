# Windows app dependencies in Engacer OS M14.12 development builds

Open **Windows Apps** from Start. Choose a Windows x64 MSI from Downloads and select **Review installer**. Review reads the package details and reports whether the installer can proceed. To install it as its own application, choose **Install app** and confirm.

## Add a private dependency

Use either of these routes when one installed app needs the package:

- In **Installed apps**, right-click the target app and choose **Add dependency**. Select the MSI and review it.
- When opening an MSI on its own, review it, open **Advanced options**, and select the target app.

Check the app name on the confirmation screen before choosing **Install dependency**. Each selected app gets its own files and registry effects. If two apps require the same component, install it for each app.

Some Windows programs report a missing dependency when they start. Open the installed app in **Windows Apps** to see its saved request, including the architecture and version. Select **Download MSI** and enter the HTTPS address from the publisher, or put the appropriate installer in Downloads and select **Resolve dependency**. Return to Windows Apps to review the MSI and check the target app before confirming. After installation, run the app again and use the feature that needed the dependency.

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

## Resume a verified SumatraPDF operation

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

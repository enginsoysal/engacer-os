# Add or remove native apps in M14.11

Open **Software Manager** from Start. The catalog shows the native apps
available in this edition, which ones are installed, and which are required.
You can also reach the catalog from **Settings → System → Applications**.

## Browse the catalog

Use **Next** and **Previous** to page through the catalog. **Open** launches
an installed app. Required items such as Files and Settings belong to the
base desktop. Optional packages have their own **Install** or **Remove**
actions. The catalog uses packages already available in the distribution.

![First page of the M14.11 native app catalog](images/m1411/software-catalog-first-page.png)

![A later page in the native app catalog](images/m1411/software-catalog-next-page.png)

![First page again after selecting Previous](images/m1411/software-catalog-previous-page.png)

## Review or cancel removal

1. Save your work and close the optional app. In this example, choose
   **Remove** next to Text Editor.
2. Read the review. Choose **Keep app** to cancel and leave it installed.
3. To proceed, reopen the review and choose **Remove app**. The catalog
   replaces **Remove** with **Install** when removal finishes.

![Review before removing Text Editor](images/m1411/software-remove-review.png)

![The still-installed entry after choosing Keep app](images/m1411/software-remove-cancelled.png)

![The Text Editor entry offering Install after removal](images/m1411/software-editor-removed.png)

### If an app is still open

The catalog's **Open** button can launch Calculator. An attempt to remove
it while a window is open reports a refusal. Close all of that app's
windows, then return to the catalog and complete the pending removal.
Search Start to confirm the optional app has left the installed list.

![The optional Calculator launched from its catalog entry](images/m1411/software-catalog-open-app.png)

![Software Manager refuses to remove an in-use app](images/m1411/software-in-use-refusal.png)

![Removal completes after closing the open app](images/m1411/software-after-app-closed.png)

![Start shows no Calculator match after removal](images/m1411/software-removed-start-search.png)

![Calculator restored from the offline catalog](images/m1411/software-calculator-restored.png)

## Reinstall an available app

Select **Install** next to Text Editor. After installation, the catalog
offers **Open** again. The QEMU walkthrough checked that the Text Editor
program was removed and restored and that a document in the owner profile
kept the same content checksum through both operations.

![Text Editor after reinstalling from the local catalog](images/m1411/software-editor-installed.png)

[Text Editor walkthrough](editor-m1411.md) · [Built-in app gallery](gallery-m1411.md) · [Customize your distribution](distributions.md)

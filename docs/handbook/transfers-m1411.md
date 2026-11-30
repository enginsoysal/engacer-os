# Copy, move and recover files in M14.11

## Find the available commands

Open **Files** and select an item. Use **More** for commands that do not fit
in the toolbar. Right-clicking an item offers its context menu. Commands can
be disabled for certain selections and locations, including protected system
files. **Properties** shows information about the selection.

![More menu for a selected M14.11 file](images/m1411/files-more-actions.png)

## Create, inspect or rename an item

Choose **New text file** from the toolbar or **More**. Enter a new name
and confirm. Right-click that file, or select it and press **Shift+F10**.
Choose **Properties** to inspect its path, type and size. For an eligible
item, **Rename...** or **F2** opens the name field for the selected item.

![New text file dialog](images/m1411/files-create-text-dialog.png)

![Context menu for a native text document](images/m1411/files-item-context-menu.png)

![Properties for a selected text file](images/m1411/files-item-properties.png)

![Rename dialog for the new text file](images/m1411/files-rename-dialog.png)

## Open with another app or make a shortcut

Right-click an eligible file and choose **Open with...**. Choose an
available compatible app. If you also select **Always use this app**,
Engacer OS saves the association when it can. The example uses Text
Editor for a text file.

![Open with dialog for a native text document](images/m1411/files-open-with.png)

![The option to save the selected application association](images/m1411/files-open-with-remember.png)

![The selected document opened in Text Editor](images/m1411/files-open-with-editor.png)

Use **Create desktop shortcut** from the file's context menu to add a
link to Desktop. Open the link to reach the original. The shortcut is
its own item and is managed through Files.

![A desktop shortcut created for the selected document](images/m1411/files-desktop-shortcut-created.png)

![Text Editor opens the original document through the shortcut](images/m1411/files-desktop-shortcut-opened.png)

## Copy, move and resolve a duplicate name

1. Select the item and press **Ctrl+C** to copy or **Ctrl+X** to move an
   eligible native file or folder.
2. Open the destination and press **Ctrl+V**. A copy leaves the source in place.
3. If the destination already has the name, **Keep both** gives the incoming
   file a numbered name. **Skip matches** retains the existing file. **Cancel**
   closes the review. **Replace files**, when available, replaces the existing
   destination file. Review the destination carefully before choosing it.
4. For longer jobs, watch the status at the bottom of Files. **Cancel** stops
   unfinished work. Completed items remain. **Details** shows the last job's
   results. **Undo** is available for supported single actions while the result
   is still eligible.

![The copied file is present on the desktop](images/m1411/files-copy-pasted.png)

![Duplicate-name conflict review in M14.11 Files](images/m1411/files-copy-conflict.png)

![Both files after choosing Keep both](images/m1411/files-copy-keep-both.png)

### Read the result of each conflict choice

A blank clipboard prompts you to Copy or Cut first. With matching
names in the destination, **Cancel** leaves the job unapplied.
**Skip matches** keeps the files already present. **Replace files**
is available for eligible native files after you explicitly select it.
The test independently checked that replacement stored the source bytes.

![Paste reports that the clipboard has no file selection](images/m1411/files-paste-empty-clipboard.png)

![Files after cancelling the conflict review](images/m1411/files-conflict-cancelled.png)

![Files keeps the matching destination after Skip](images/m1411/files-conflict-skipped.png)

![Files shows the verified replacement](images/m1411/files-conflict-replaced.png)

### Protected locations

System items can have fewer commands in their context menus. A
keyboard shortcut follows the same permission checks. Make changes
within a folder you own.

![System folder context menu showing constrained actions](images/m1411/files-protected-context.png)

![Files refuses Cut for the protected System folder](images/m1411/files-protected-cut-refused.png)

### Move, review and undo

Use **Cut** and **Paste** to move an eligible native item. The original
location loses the item after the move succeeds. Open **More** and choose
the transfer details to see the last outcome. Choose **Undo** while that
result is eligible, then verify the item returned to its original location.

![The sample moved to Desktop](images/m1411/files-move-result.png)

![Transfer details for the completed move](images/m1411/files-job-details.png)

![The original Documents file after Undo](images/m1411/files-move-undone.png)

## Restore a recycled file

Select a file you own and use **Recycle** or the **Delete** key. Open
**Recycle Bin**, select the file and choose **Restore** to return it to its
original location. If the command is hidden, open **More**. Check the
original folder after restoring. Permanent deletion and emptying the bin
have a separate confirmation and cannot be undone. An active filter limits
the visible list. Emptying the bin applies to every item.

![Recycled file in M14.11 Recycle Bin](images/m1411/files-recycle-bin.png)

![The original desktop file is present after Restore](images/m1411/files-recycle-restored.png)

### Review permanent deletion

With an item selected in Recycle Bin, **Delete permanently...** or
**Delete** opens its review. To review all items, right-click the
background of the bin and choose **Empty Recycle Bin...**. Check the
scope and choose **Cancel** when you want to keep those items.

![Individual permanently-delete review in Recycle Bin](images/m1411/files-permanent-review.png)

![Empty Recycle Bin review before confirmation](images/m1411/files-empty-bin-review.png)

![The Recycle Bin contents still visible after cancelling](images/m1411/files-empty-bin-cancelled.png)

[Find and organize files](files-m1411.md)

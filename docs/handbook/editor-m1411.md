# Text Editor and file dialogs in M14.11

Open **Text Editor** from Start. Type a short note such as Engacer handbook
sample. Use the file controls in the window to open or save documents.

![M14.11 Text Editor with a new sample note](images/m1411/editor-typed.png)

## Save a new document

1. Open **Save as**. The picker shows your current location and the available
   places. Choose **Downloads** for this example.
2. Enter **Handbook.txt** in the name field and choose **Save**.
3. Check that the editor shows the saved document. Open **Files** and find
   Handbook.txt in Downloads to verify its location.

![Save as picker on M14.11](images/m1411/editor-save-as.png)

![Save as with Downloads and the filename selected](images/m1411/editor-save-name.png)

![The saved note in Text Editor](images/m1411/editor-saved.png)

## Review a replacement

Choose **Save as**, select the same folder and enter the name of an existing
file. Saving to that name opens a separate review. Check the target before
confirming a replacement. **Cancel** returns to the editor without replacing
the existing file.

![Review before replacing an existing file](images/m1411/editor-replace-review.png)

![Editor after cancelling the replacement](images/m1411/editor-replace-cancelled.png)

## Open a document

Choose **Open**, select a place such as **Documents**, then select a file.
Selection alone keeps the current document open. Use **Open** or press
**Enter** to load the selected file. Use **Cancel** to keep your current
document.

![Open picker on the M14.11 desktop](images/m1411/editor-open-picker.png)

![Documents location selected in the open picker](images/m1411/editor-open-documents.png)

### Open an existing note and save in place

After opening a valid text file, edit the contents and choose **Save**
or press **Ctrl+S**. To keep the edit under a different name, choose
**Save as**. Clipboard text can be inserted with **Paste**.

![An existing sample opened from Documents](images/m1411/editor-opened-sample.png)

![Saving changes directly to the opened file](images/m1411/editor-direct-save.png)

### Handle an unsupported file

Text Editor accepts up to 8,191 bytes of supported UTF-8 text. If a
selected file is too large, malformed or cannot be verified, the picker
reports the reason and keeps the previous document open. Choose
**Cancel** or select a smaller valid text file.

![Text Editor rejects a text document above the size limit](images/m1411/editor-size-rejection.png)

![Text Editor rejects malformed UTF-8](images/m1411/editor-invalid-text.png)

## Close with unsaved edits

If the document has unsaved changes, closing opens a review. Read the choices
before discarding work. Choose **Keep editing** if you still need the text or
want to save it separately. **Discard changes** closes the window without saving the edit.

![M14.11 close review for a document with unsaved changes](images/m1411/editor-unsaved-close-review.png)

[Use the desktop](use-m1411.md) Â· [File dialog reference](dialogs-m1310.md)

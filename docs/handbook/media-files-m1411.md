# Archives, images and screenshots in M14.11

These examples use the native M14.11 apps and the sample files included in
the default desktop edition. Open each app through Start.

## View a BMP in Image Viewer

1. Open **Image Viewer** and choose **Open image**.
2. Select **Pictures**, then select **ColorStudy.bmp**.
3. Choose **Open** or press **Enter** to display the image.

Image Viewer reads supported uncompressed BMP files. The browser and
Windows compatibility layer have different format support. See the
[native app handbook](apps-m74.md) for the BMP format limits.

![M14.11 Image Viewer opens the shared file picker](images/m1411/image-choose.png)

![ColorStudy.bmp selected in Pictures](images/m1411/image-selected.png)

![ColorStudy.bmp displayed by M14.11 Image Viewer](images/m1411/image-bmp-opened.png)

If an image has a BMP extension but its content or size is unsupported,
the picker keeps the selection and shows an error. Choose a valid
uncompressed 24- or 32-bit BMP, or select **Cancel**.

![File picker rejects a damaged BMP while preserving the original file](images/m1411/image-damaged.png)

Uncompressed 24- and 32-bit BMP files with width and height up to 8,192
pixels are supported within the file size and geometry limits. The
viewer fits the image to the window and shows the original dimensions.
The 32-bit example below uses top-down row order.

![A top-down 32-bit BMP displayed with its source dimensions](images/m1411/image-32-bit-top-down.png)

![The same BMP fitted to a larger Image Viewer window](images/m1411/image-fit-to-window.png)

## Inspect and extract a ZIP archive

1. Open **Archive Manager**, choose its open action and select
   **ArchiveSample.zip** in **Downloads**. The app lists archive members
   with their sizes.
2. **Extract all** uses the default output location. To pick a location,
   choose **Extract to**, open **Documents** and select **Choose folder**.
3. Wait for the result, then choose **Open output folder**. Files opens
   the newly created extraction folder.

The extractor supports ZIP Stored and Deflate, with up to 32 entries and 64 MiB total expanded data.
Encrypted archives, ZIP64 and links are unsupported. If extraction fails,
inspect the output folder before retrying. Files produced before a later
member failed may still be present.

![Shared file picker opened from Archive Manager](images/m1411/archive-open-picker.png)

![Archive Manager listing the sample ZIP contents](images/m1411/archive-entries.png)

![Documents chosen as the extraction location](images/m1411/archive-extract-location.png)

![Archive Manager after extracting to a new folder](images/m1411/archive-extracted.png)

![Files showing the actual extraction output folder](images/m1411/archive-output-folder.png)

When the picker rejects an unreadable ZIP, choose a supported archive or
cancel. In this example the previous archive remains visible behind the
picker. Change the source archive before retrying.

![File picker rejects a damaged ZIP with the previous archive still open](images/m1411/archive-damaged.png)

A ZIP can list entries successfully and fail later during extraction.
The example below has a damaged stored member. Extraction rejects the
member during its data check. Use a fresh copy of the archive before
trying again.

![The damaged archive's structure can still be listed](images/m1411/archive-crc-listed.png)

![Extraction reports a damaged member and does not publish that file](images/m1411/archive-crc-extraction-error.png)

## Capture and reopen a screenshot

Open **Screenshot** and select the capture action. The app writes a BMP
file under **Pictures/Screenshots** and shows the saved location.
Select **Open picture** to display the saved file in Image Viewer.

![Screenshot app with the path of its newly saved BMP](images/m1411/screenshot-saved.png)

![Image Viewer displaying the screenshot saved inside the guest](images/m1411/screenshot-open-picture.png)

If a file occupies the Screenshots folder path, capture may fail. Check
`Pictures/Screenshots` in Files, move the conflicting file to a different
name or location and retry. The failed test did not publish a new image.

![Screenshot app reports a save failure with a conflicting path](images/m1411/screenshot-save-error.png)

[Use the desktop](use-m1411.md) · [Built-in app gallery](gallery-m1411.md)

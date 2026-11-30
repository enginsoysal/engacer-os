# Browse pages and save downloads in M14.11

## Browser

Open **Browser** from Start. Click the address field or press **Ctrl+L**.
Enter an HTTPS URL or a bare hostname and choose **Go** or press **Enter**.
For a bare hostname the browser supplies the HTTPS prefix. **Home** returns
to the built-in page and **Back** goes to the previous entry in this window.
**Stop** cancels the page request and keeps the previous page.

![Built-in Browser home and navigation controls](images/m1411/browser-home.png)

Select **Links** to choose a supported link from the current page. Use
**Previous** and **Next** to page through text or the link list. **Read page**
switches back to the text. The browser reads static HTML and plain text.
Scripts, forms, CSS layout, images and embedded downloads are unavailable.
A page can have up to 128 KiB of source and 7,679 visible text bytes.

![Browser link list on the built-in home page](images/m1411/browser-links.png)

If an HTTP URL is rejected, check whether the host offers HTTPS and enter
that address. If the browser reports that another window is using the
connection, let its request finish or cancel it in that window. For a missing
adapter, check that the VM has a supported network device attached.

![Browser URL validation for an HTTP address](images/m1411/browser-https-required.png)

![Browser status after Stop](images/m1411/browser-stopped.png)

![Browser after returning from Links to the page text](images/m1411/browser-read-page.png)

## Downloads

Open **Downloads** from Start. It displays the adapter and connection
status. **Retry network** restarts network configuration. **Resolve example.com**
checks whether the guest can resolve example.com. Click the address field
or use **Ctrl+L**, enter a direct HTTPS file URL, then choose **Download**
or press **Enter**. Ordinary downloads receive a unique Download.bin-style
name. The status shows the received byte count and includes a TLS error
number when one is available.

![Downloads window with its network controls and URL field](images/m1411/downloads-controls.png)

Choose **Cancel** to stop a transfer. Closing the window also cancels a
transfer it owns. Click **Open Downloads** to inspect saved files in Files.
When a request fails, check the URL, the connection status and the displayed
error before retrying. Starting a new transfer requires the shared connection
to be free.

![Downloads validation for an HTTP URL](images/m1411/downloads-https-required.png)

![Files opened from the Downloads window](images/m1411/downloads-folder.png)

## Browser choices

Open **Browser choices** in Browser to reach the original Windows x64
Firefox MSI download shortcut. It opens the transfer in Downloads and
does not execute the installer. Firefox, Chrome, Brave and Edge are outside
the tested Windows application set for M14.11.

![Browser choices and the Firefox installer shortcut](images/m1411/browser-choices.png)

[Windows downloads and compatibility](windows-m141.md) · [Built-in apps](gallery-m1411.md)

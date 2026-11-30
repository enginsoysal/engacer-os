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

### Open a local HTML file or diagnose a missing adapter

In Files, select a local HTML file and press **Enter** to read it in
Browser. The basic text reader also applies to local pages. To read a
remote page, connect a supported network adapter. If Browser reports
that no supported adapter is available, check the device that the VM
presents rather than changing the URL.

![Browser reports that a remote page needs a supported adapter](images/m1411/browser-missing-adapter.png)

![Local HTML file selected in Documents](images/m1411/browser-local-file-selected.png)

![Static HTML opened locally in Browser](images/m1411/browser-local-html.png)

## Downloads

Open **Downloads** from Start. It displays the adapter and connection
status. **Retry network** restarts network configuration. **Resolve example.com**
checks whether the guest can resolve example.com. Click the address field
or use **Ctrl+L**, enter a direct HTTPS file URL, then choose **Download**
or press **Enter**. Ordinary downloads receive a unique Download1.bin-style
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

## Distinguish DNS and certificate errors

A correctly formatted address can still fail when DNS cannot find the
name. Check the hostname and, if needed, test name resolution from
Downloads. If the secure connection or certificate validation fails,
check the hostname and guest's UTC clock. Keep HTTPS verification
enabled and use a server with a valid certificate.

The tested browser displayed different messages for a nonexistent DNS
name and a rejected HTTPS certificate.

![Browser reports that the server name could not be resolved](images/m1411/browser-dns-failure.png)

![Browser reports secure-connection or certificate validation failure](images/m1411/browser-tls-failure.png)

## A successful connection

In the M14.11 QEMU test with an emulated E1000 adapter, Browser opened
example.com over HTTPS and Back returned to the built-in page. Downloads
then saved the response from the same HTTPS URL. Files showed the saved
numbered file in Downloads.

![A remote HTTPS page rendered in Browser](images/m1411/browser-remote-page.png)

![Back returns to the built-in browser page](images/m1411/browser-back-home.png)

![Downloads with its assigned IPv4 address](images/m1411/downloads-connected.png)

![Completed HTTPS download and its byte count](images/m1411/downloads-saved.png)

![The saved file in Downloads](images/m1411/downloads-saved-file.png)

## Browser choices

Open **Browser choices** in Browser to reach the original Windows x64
Firefox MSI download shortcut. It opens the transfer in Downloads and
does not execute the installer. Firefox, Chrome, Brave and Edge are outside
the tested Windows application set for M14.11.

![Browser choices and the Firefox installer shortcut](images/m1411/browser-choices.png)

### Cancel a download in progress

The QEMU test started the Firefox MSI transfer and selected **Cancel**
while the byte counter was increasing. Downloads reported cancellation.
Files did not contain a published partial installer. To start over, return
to Browser choices and select the download action again.

![Firefox MSI transfer while the download is still active](images/m1411/downloads-active.png)

![Downloads after selecting Cancel](images/m1411/downloads-cancelled.png)

![Downloads folder after cancellation, without the partial installer](images/m1411/downloads-folder-after-cancel.png)

[Windows downloads and compatibility](windows-m141.md) · [Built-in apps](gallery-m1411.md)

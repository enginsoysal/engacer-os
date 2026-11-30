# Terminal and System Monitor in M14.11

## Use Terminal

Open **Terminal** from Start. Type a command at the **engine>** prompt
and press **Enter**. Try **help** first. **Clear** clears the displayed
transcript. Use **exit**, **menu** or **Escape** to close the Terminal.

![M14.11 Terminal showing its built-in command list](images/m1411/terminal-help.png)

| Command | What it does |
| --- | --- |
| `help` | Shows the syntax available in this desktop session. |
| `volume` | Shows data-volume capacity and file allocation in bytes. |
| `ls` | Lists entries on the native data volume. |
| `cat PATH` | Verifies the file and displays up to 1,024 bytes. |
| `write PATH TEXT` | Writes text to a path under /Users/. Use a disposable file while learning. |
| `rm PATH` | Directly removes an entry under /Users/. Use Files and Recycle Bin if you want the normal recoverable deletion workflow. |
| `display selftest` | Exercises simulated SVGA timeout recovery when available. Run it in a test VM. The display can use the framebuffer until restart. |

If you enter a command Terminal does not recognize, it prints **Unknown
command. Type help.** and returns to the prompt.

![M14.11 Terminal after an unknown command](images/m1411/terminal-unknown.png)

## Inspect the volume and a disposable file

Run **volume** for allocation figures and **ls** for the native listing.
The listing can be longer than the viewport. In this example the
Terminal writes a short disposable file, reads it back and removes it.

```text
volume
ls
write /Users/Owner/Documents/TerminalSample.txt Sample text
cat /Users/Owner/Documents/TerminalSample.txt
rm /Users/Owner/Documents/TerminalSample.txt
```

After removal, repeating **cat** reports the missing file. The **Clear**
button resets the transcript to a fresh prompt.

![Volume capacity and usage in the Terminal](images/m1411/terminal-volume.png)

![Native volume entries printed by ls](images/m1411/terminal-list.png)

![Writing a disposable sample returns status zero](images/m1411/terminal-write-sample.png)

![Terminal displays the text read back from the sample](images/m1411/terminal-read-sample.png)

![Removing the disposable sample](images/m1411/terminal-remove-sample.png)

![Reading the removed path reports that the file is missing](images/m1411/terminal-missing-sample.png)

![The prompt after Clear](images/m1411/terminal-cleared.png)

## Test display recovery in a VM

On a framebuffer-only session, `display selftest` reports that no SVGA
test ran. With VMware SVGA active, the same command triggers a simulated
display timeout and transitions to framebuffer presentation. The VMware
release starter test checked that the desktop still accepted input and
opened Calculator afterward. Restart to return to the normal presentation
path.

![Terminal reports that the QEMU session uses framebuffer presentation](images/m1411/terminal-display-selftest.png)

![Terminal before the display test in the VMware guest](images/m1411/terminal-display-before-vmware.png)

![VMware terminal reports a handled simulated timeout](images/m1411/terminal-display-selftest-vmware.png)

![Calculator opens after the simulated VMware display timeout](images/m1411/terminal-display-usable-after-selftest.png)

## Read System Monitor

Open **System Monitor** from Start. Record the version and build identifier
when reporting an issue. **Managed bytes** show current memory tracked by
the page allocator and **Managed peak** shows its highest recorded level.
Static kernel, app and firmware memory are additional. **Damage repaints**
counts repaint activity, and the Ethernet and Graphics lines identify
reported driver or presentation status.

**Test app isolation** and **Limit new app memory** are diagnostics.
Limiting memory affects new apps. Restore the budget with **Restore memory
budget**, or close System Monitor. For ordinary inspection, you can simply
read the counters.

![System Monitor showing the M14.11 build and native counters](images/m1411/monitor-resources.png)

In the QEMU release guest **Test app isolation** completed its five
fault checks. **Limit new app memory** changed the action to
**Restore memory budget**. Restore returned it to the normal state.

![M14.11 System Monitor after the built-in isolation test](images/m1411/monitor-isolation-test.png)

![The test memory budget is active](images/m1411/monitor-budget-limited.png)

![System Monitor after restoring the budget](images/m1411/monitor-budget-restored.png)

[Built-in apps](gallery-m1411.md) · [Disks and boot](disks-and-boot.md)

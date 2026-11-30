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

[Built-in apps](gallery-m1411.md) · [Disks and boot](disks-and-boot.md)

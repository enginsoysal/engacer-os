# M14.11 illustrated handbook coverage

This inventory tracks the default M14.11 desktop edition. A feature is covered
when its guide identifies the edition, shows the actual controls, explains the
steps and result, and includes matching captures of the main states and relevant
failure or recovery paths. Historical captures retain their original release
labels.

## Built-in applications

The [app gallery](gallery-m1411.md) now records all 19 default app overview screens. Tasks and secondary states in the table still have separate coverage.

| Application | Screens and tasks to document | Current guide or evidence |
| --- | --- | --- |
| Files | Home, Places, navigation, sorting, filters, selection, context menus, clipboard, transfers, recycle, errors | [M14.11 Files](files-m1411.md) includes navigation, sorting, filtering, zero matches and the disconnected USB view. [File actions](transfers-m1411.md) illustrates copying, conflicts, Keep both, Recycle Bin and Restore. More, item context, create, properties, rename, cut/paste, Undo and permanent deletion reviews are captured. Other conflict choices, empty paste, protected-item refusal, Open with, stored association and desktop shortcut creation are captured. |
| Settings | Every category, its controls, preview, apply, cancel, persistence, limits | [M14.11 Settings](settings-m1411.md). Seven panels, preview ownership, cancel, apply, persistence after restart and screensaver preview/wake are captured. The three screensaver styles, apply/cancel and staged defaults are covered. Appearance save I/O failure and retained unsaved work are captured, along with all four accent choices, three wallpaper colors, three patterns and interface preview states. |
| Text Editor | New, open, edit, save, save as, close, unsaved work, failures | [Text Editor and dialogs](editor-m1411.md). Creation and edit, Save, Save as, replacement and cancellation, Open and unsaved close are illustrated. Size and invalid-text rejection are captured. |
| Calculator | Decimal, scientific, conversions, clear, invalid input | [Illustrated guide](calendar-and-calculator.md). Decimal, percent, sign, six scientific buttons, all six conversions, division by zero and Clear are illustrated. |
| Downloads | Connection controls, saving files, URL validation and opening the download folder | [Browser and Downloads guide](network-m1411.md). Captures show the window, URL rejection and Files. Successful HTTPS transfer and the saved file are also captured. An active Firefox installer transfer and its cancellation are captured, with no published partial file. |
| System Monitor | CPU, memory, storage, processes and unavailable metrics | [M14.11 Terminal and Monitor](terminal-monitor-m1411.md). Resource panel, successful isolation test, limited memory test budget and restored budget are captured. |
| Terminal | Open, command help, output, invalid command and exit | [M14.11 Terminal and Monitor](terminal-monitor-m1411.md). Help, unknown command, volume, listing, sample write/read/remove, failed read and Clear are captured. Display self-test shows the QEMU framebuffer response and the tested VMware SVGA fallback. |
| Clock | Time, timer, stopwatch, alarm, tray interaction and session limits | [Clock](clock-m1411.md), [Tray](tray-m1212.md). Four tabs, offset change, running and stopped stopwatch, alarm controls and timer completion with the window closed are captured. A controlled virtual RTC test shows the daily alarm arriving with the app closed. The separate tray guide illustrates date browsing. |
| Calendar | Month navigation, date, edit and save a note, reopen, empty state | [Illustrated guide](calendar-and-calculator.md) shows month navigation, a selected date, save, clear, unsaved-date protection and reopening a note. |
| Disks | Inspect, GPT, free space, create, format, consent, delete, protected disk, repair | [Disks and boot](disks-and-boot.md). M14.11 capture sequence covers the protected disk, GPT initialization, creation, FAT32 format, and delete or erase review and cancellation. Applied delete and erase are captured. The installed desktop Engine filesystem format refuses the operation and its error is shown. Offline disk tools show a successful Engine format and reconstruction from a valid backup GPT. |
| Software | Catalog, install, remove, restore, absent app and data retention | [M14.11 Software Manager](software-m1411.md). Catalog paging, app opening, in-use refusal, removal review, cancellation, absence from Start and reinstall are illustrated. |
| Recovery | Review slots, repair, rollback, cancellation and unavailable recovery | [Recovery](recovery.md), [M14.11 review and refusal states](disks-and-boot.md). Successful installed and matching-ISO offline repair, disk-only boot and preserved document are captured. Offline same-build slot update and rollback also passed, with active slot transitions and a post-rollback disk-only boot recorded. |
| Archive Manager | Inspect, extract, open output, unsupported or damaged archive | [M14.11 media files guide](media-files-m1411.md). ZIP picker, member list, extraction location, result and output folder captured. The file picker rejecting a damaged ZIP is captured. The damaged-member extraction failure is also shown. |
| Image Viewer | Open, navigate, unsupported formats and read failures | [M14.11 media files guide](media-files-m1411.md). BMP selection and display captured. The file picker rejecting a malformed BMP is captured. A supported 32-bit top-down image and the fit-to-window behavior are also captured. Physical device I/O can report a separate read failure. |
| Screenshot | Capture, output folder, open result and failures | [M14.11 media files guide](media-files-m1411.md). BMP creation, reopening and refusal when the destination path is blocked are illustrated. |
| Media Player | Open supported audio, play, pause, stop and unsupported files | [M14.11 audio guide](audio-m1411.md). Open from Files, play, pause, resume, stop, volume changes, mute/unmute, malformed WAV and valid stereo with no compatible output are captured. |
| Browser | Navigation, download, connection errors and supported page limits | [Browser and Downloads guide](network-m1411.md). Captures show Home, Links, rejected HTTP, Stop and Browser choices. A loaded HTTPS page, Back, local HTML and the no-adapter error are captured. Distinct DNS and secure-connection failures are illustrated. |
| Help | Open, navigate sections and return to the desktop | [M14.11 Help](help-m1411.md). Every page at the tested window size and keyboard context help captured. |
| Windows Apps | Inspect, install, launch, repair, update, remove, dependencies and failures | [M14.11 Windows Apps](windows-m1411.md) includes VMware captures of MSI ownership verification and original x64 7-Zip launch, move and close. QEMU captures also cover picker, review, install, inventory, repair and removal. A test MSI update and invalid-source rejection are captured. MSI cancellation and the post-cancellation inventory are captured. The original 7-Zip console tasks, archive create/extract and licenses are illustrated. Guided MSI recovery after a controlled interruption is illustrated. [Original x64 EXE installer](windows-exe-m1411.md) shows install, removal and reinstall. Automatic EXE rollback remains outside the verified scope. |

## System workflows

| Area | Screens and tasks to document | Current guide or evidence |
| --- | --- | --- |
| Setup and boot | Verify download, configure VM, start ISO, each setup screen, erase review, restart, disk-only boot, troubleshooting | [Installation](install-m1411.md), [Disks and boot](disks-and-boot.md). All eight setup pages and first desktop are captured, including a real in-progress installation. The matching ISO recovery menu is illustrated in the disk guide. An undersized target and an injected disk write failure are captured. Physical firmware, USB boot and Secure Boot remain outside the verified VM scope. |
| Desktop shell | First start, Start menu and search, taskbar, tray, window controls, keyboard, dialogs and power | [Desktop walkthrough](use-m1411.md). M14.11 Start, first start, maximizing and restoring a window are illustrated. [Start, tray and power](shell-m1411.md) adds customization, Quick settings, USB, tray Calendar and the restart review. Taskbar minimize, restore, grouped selection, close review, picker protection and pin reorder are captured. Category changes, alignment, defaults and restart blocked by an unsaved document are captured. Window menu, both snaps, keyboard Move/Size, cancel, Alt+Tab and app/folder pin creation are illustrated. |
| Display and accessibility | Scale, text, contrast, keyboard focus, motion, themes, wallpaper, screensaver and device profiles | [M14.11 Settings](settings-m1411.md) illustrates 150% preview and cancel, input speeds/layout, high contrast, reduced motion and reset. [Help](help-m1411.md) shows keyboard context help. Automatic scale and the 200% refusal at 1920 × 1080 are illustrated. The 4K profile shows 100% and successful 200%, including persistence after restart. |
| Device and storage handling | USB media, audio, disk identification, safe removal, hotplug and failures | [Devices and USB](devices-m1411.md) covers real QEMU attachment, FAT32 import, export and safe removal. [Audio](audio-m1411.md) and [disk operations](disks-and-boot.md) have separate capture sequences. Read-only export refusal, malformed volume and unavailable media after a real read fault are captured. |
| Windows x64 compatibility | Availability, installation isolation, .NET, COM, WinRT, services, cache and diagnostic outcomes | [Windows Apps](windows-m1411.md) illustrates installer tasks. [Technical reference](reference-m1411.md) indexes the runtime qualification. Read-only PE inspection is illustrated for a known x64 apphost and a malformed file. The runtime evidence documents additional activation results. |
| Build a distribution | Host tools, recipe fields, branding, optional apps, build, boot, verify and redistribute | [Distribution guide](distributions.md). A custom edition was built from the release tag, installed in QEMU and independently booted twice without an ISO. Four native captures are included. A second tested Lab edition uses custom theme defaults, omits Calculator and installs a data package. Both examples include setup and disk-only screenshots. Recipe limits and release packaging are documented. |
| Technical reference | Boot, storage, desktop, kernel, Windows compatibility and test boundaries | [M14.11 technical reference](reference-m1411.md) links boot, setup, storage, desktop, Windows components and qualification to source and evidence. Boot and owned activation flows are mapped, with subsystem references and acceptance links. |


## Verify the published images

The [capture receipts](images/m1411/) record the build or custom build identity
and SHA-256 for the corresponding screenshots. The public handbook
auditor reads the actual rendered image elements and compares their
downloaded SHA-256 against the source files.

```powershell
python website/brix/audit-handbook1411.py
```

[Public handbook](https://engaceros.brixcanvas.com/blog/documentation) · [Verification script](../../website/brix/audit-handbook1411.py)
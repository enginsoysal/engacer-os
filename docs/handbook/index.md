# Engacer OS user handbook

**[Engacer OS X10 · CMake x64](https://github.com/enginsoysal/engacer-os/releases/tag/x10-cmake-preview)** · [ISO](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/EngacerOS-M14LOCAL.iso) · [USB image](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/EngacerOS-M14LOCAL-usb.img) · [SHA-256](https://github.com/enginsoysal/engacer-os/releases/download/x10-cmake-preview/SHA256SUMS.txt)

Use a fresh disposable disk. Layout 3 cannot mount layout 2. QEMU installed the original CMake 4.5.1 x64 MSI. After a disk-only restart, a test caller launched cmake.exe and generated a MinGW Makefile and cache. No compilation or Firefox installation was demonstrated. Firefox MSI action 3074 remains unsupported. CMake and Make are separate inputs.

[Report and limits](../roadmap/x10.md) · [B01–B06 and X01–X18 roadmap](../roadmap/independent-os-x64.md) · [Exact build source](https://github.com/enginsoysal/engacer-os/tree/d955f7f28f34e591a9ea4c960c3b5119eb846857) · [Test evidence](https://github.com/enginsoysal/engacer-os/tree/9f9ad216fb772c247a3455a1a9de56a0336a7e84/evidence/x10)


## Start here

**Earlier x64 release [2612.14.4](../milestones/2612-14-4.md).** The exact ISO installed and started in QEMU and the raw USB image reached Setup. The [2612.14 milestone](../milestones/2612-14.md) records the original 7-Zip GUI extraction test.

- [Download, verify and install in QEMU](install-2612.md)
- [Original MSI and EXE installer walkthrough](windows-m148.md)
- [First day with historical M14.11 screenshots](use-m1411.md)
- [Current supported behavior and limits](../roadmap/status.md)
- [Release scope and reproduction](../milestones/2612-14-4.md)
- [Build your distribution](distributions.md)

Arbitrary EXE/MSI installers, the PDF reader, Notepad++ editor, full graphical archive tasks and Firefox execution remain unqualified. The fixtures are not the full product scope. The M14.11 release guide lists the tested private runtime and service workflows. Broader compatibility remains in the M14.12-M14.16 roadmap. Integrated optimization is M14.16.

## Use the desktop

These task guides explain retained desktop features. Their original test records belong to their named historical media; use the current installation guide and release scope above for current downloads and qualification.

- [First day, desktop and folders](first-day-m147.md)
- [Saved work, screensaver and stability limits](stability-m1313.md)
- [Select files, navigate folders and use USB drives](files-m137.md)
- [Choose views, sorting and full names](files-m126.md)
- [Copy, move and cancel transfers](transfers-m137.md)
- [Open, Save as and extraction-folder dialogs](dialogs-m1310.md)
- [Start search, categories and pinned items](start-m136.md)
- [Window controls and arrangement](desktop-m135.md)
- [Quick settings, safe removal and Calendar](tray-m1212.md)
- [Preview, apply and reset Settings](settings-m1311.md)
- [Keyboard and accessibility](accessibility-m1216.md)
- [Standard apps and optional packages](apps-m1310.md)
- [Disk management and formatting safeguards](disk-manager-m71.md)

## Customize and troubleshoot

- [Personalization and screensaver](personalization-m1311.md)

- [Create your own distribution](distributions.md)
- [Understand messages and preserved work](feedback-m1214.md)
- [Recovery and its limitations](apps-m74.md#disks-and-recovery)
- [Product principles](../architecture/product-principles.md)
- [Find your way around the website](website-m130.md)
- [Website maintenance and publication](../../website/README.md)

The current starter uses an empty growable 20-GiB SATA disk, two CPUs, 128 MiB RAM, NAT networking, HDA audio and Secure Boot off. UEFI installation requires writable firmware variables. Existing-disk replacement requires separate final erasure consent. To check independent disk startup, disconnect CD/DVD while retaining the installed hard disk. Consult the matching release before changing the supported hardware profile or migrating an older installation.

## Historical releases and evidence

Historical guides remain available for the exact versions they describe. Their limits and test results do not qualify newer media.

| Release | Installation and scope |
| --- | --- |
| M13.13 | [Installation](install-m1313.md), [release scope](../releases/m1313-v0.13.13.md) |
| M12.18 | [Installation](install-m1218.md), [release scope](../releases/m1218-v0.12.18.md) |
| M11.6 | [Installation and matrix](install-m116.md), [milestone record](../milestones/m11.md) |
| M8 | [Original supported Windows console/MSI profile](windows-apps-m8.md) |
| M5.1 and earlier | [Numbered setup](install-m51.md), [command installation](install.md), [console reference](m5-console.md) |

M13.13 used the owner's revised ninety-minute stability gate, with 108.78 minutes observed. The original eight-hour/two-hour gates did not pass. M13.7/M13.8 historical freeze causes are not independently established. Named VM checks are not universal hardware or unlimited-uptime qualification. Accepted evidence remains immutable.

[Online documentation and downloads](https://engaceros.brixcanvas.com) are published from canonical GitHub Markdown and official release assets. Whole-system CPU/RAM/storage efficiency remains a core requirement; M14.15 is the mandatory optimization gate.

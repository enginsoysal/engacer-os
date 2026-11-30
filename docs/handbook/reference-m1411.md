# Engacer OS M14.11 technical reference

The [M14.11 release guide](../releases/m1411-v0.14.11.md) and its acceptance
files identify the exact tested artifacts. The links below trace what a
user sees to the code, interface and evidence that explain it.

## Boot, installation and persistent storage

| Stage | What to inspect | References |
| --- | --- | --- |
| Firmware starts the media | UEFI entry and boot payload loading, or the BIOS stage. Firmware and storage-controller support depend on the qualified configuration. | [UEFI loader](../../boot/uefi/loader.c), [BIOS loader](../../boot/bios/stage2.S), [installation guide](install-m1411.md) |
| The setup wizard selects a target | Wizard UI, target eligibility, consent and installed layout. The disk manager and recovery UI expose actions applicable to the selected device and current state. | [Wizard](../../kernel/install/wizard6.c), [installer](../../kernel/install/installer6.c), [layout](../../kernel/install/layout.c), [disks and boot](disks-and-boot.md) |
| Firmware boots the installed disk | Installed boot entry and independently verified disk-only startup. A VM boot pass pertains to its specific firmware, machine and disk configuration. | [Installed boot entry](../../boot/uefi/bootentry72.inc), [QEMU](../../evidence/M14/11/cache-quota-boot-qemu.json), [VMware](../../evidence/M14/11/cache-quota-boot-vmware.json) |
| Files are read and written | The native extent volume and its storage paths are separate from the FAT32 EFI partition and the Windows view through the compatibility APIs. | [Storage design](../architecture/storage-m6.md), [native volume implementation](../../kernel/storage/volume6.c), [kernel contracts](../architecture/kernel-contracts.md) |

### Follow the persistent boot path

```text
Release ISO
  UEFI reads the Engacer OS release boot payload
  Setup reviews the selected virtual disk
  Setup verifies installed boot files and a recovery slot
  An activation record selects the verified installation
Disk-only restart
  Firmware starts the boot files on the installed disk
  The kernel checks the active record and the matching build identity
  The native data volume mounts and the desktop session opens
```

M14.11's public VM path uses ordinary release media with Secure Boot off.
Recovery verifies the selected boot slot before replay. A rollback selects
a complete previous slot. User files live separately from the boot payload.

[Installer and slot implementation](../../kernel/install/installer6.c) · [Capture of the same-build update and rollback](disks-and-boot.md)

## Desktop and native programs

The desktop session delivers input to windows and draws the interface.
Files uses the current window's address, selection, filter and listing
state. Settings previews belong to the Settings window that started them.
The standard app catalogue connects names, kinds and entries to the
desktop and the packaging configuration. Individual app capabilities,
tests and screenshots are indexed in the handbook.

[Desktop design](../architecture/desktop-m13.md) · [Session implementation](../../kernel/desktop/session.c) · [Files list and state](../../kernel/desktop/files17-model.inc) · [Settings preview](../../kernel/desktop/settings13.inc) · [Native app catalogue](../../include/engine/desktop/catalog74.h) · [Handbook coverage](m1411-coverage.md)

## App-owned Windows x64 runtime

| Area | Qualified behavior | Implementation and evidence |
| --- | --- | --- |
| Installer and identity | Supported installer profiles assign app ownership. Later processes and runtime resources use the owning installation's environment. | [App contract](../architecture/windows-app-contract-v1.md), [M14.10 isolation qualification](../milestones/m14-10.md), [Windows Apps handbook](windows-m1411.md) |
| Managed code and cache | App-private .NET Framework 4 and .NET 8 execute tested managed work. Framework cache isolation persists after the neighboring app is removed. | [.NET 8 test](../../evidence/M14/11/cache-quota-dotnet-qemu.json), [two-app Framework test](../../evidence/M14/11/cache-quota-framework-pair-qemu.json), [per-app quota test](../../evidence/M14/11/cache-quota-limit-qemu.json) |
| Component activation | Tested applications can activate private COM/WinRT classes. The local COM case passes an interface using app-provided marshaling. | [COM broker](../../user/windows8/com-broker1411.inc), [COM marshaling](../../user/windows8/com-marshal1411.inc), [WinRT](../../user/windows8/winrt1411.inc), [mixed app tests](../../evidence/M14/11/mixed-runtime-com-pair-qemu.json) |
| Services and pipes | The test pair runs same-named services concurrently and stops one without stopping its neighbor. | [Service API](../../user/windows8/scm1411.inc), [named pipes](../../kernel/windows8/named-pipe1411.inc), [concurrent service test](../../evidence/M14/11/simultaneous-services-qemu.json) |
| Delayed DLL dependencies | An open app can request a private dependency. The test exercises resolution, version checks, architecture and cycle rejection. | [Dependency provider](../../user/windows8/dependencies1411.inc), [windowed dependency test](../../evidence/M14/11/private-dependency-window-qemu.json) |

### Trace an owned Windows dependency

```text
Windows Apps installer review
  Product identity and approved operation
  Installed app owner and generation
    Root process and allowed helpers
      File and registry view for the owner
      Runtime, component and service activation
      Dependency checks followed by an app-local load or diagnostic
```

The installed product record selects the owner and current generation.
The compatibility layer routes checked lookups within that context.
An application using an app-private service can retain its own service
name and registers it independently of another installation.

[Loader design](../architecture/loader-m141.md) · [Registry implementation](../../kernel/windows8/registry143.inc) · [Migration implementation](../../kernel/windows8/migration1410.inc) · [Owner-scoped services](../../user/windows8/scm1411.inc)

## Build inputs and test boundaries

The distribution recipe is a build input. The M14 integrity check compares
compiled inputs against committed bytes. The build manifest identifies
the artifact and its digests. Qualification records actual VM actions and
outcomes tied to those digests. Any change to the distro recipe produces
new media, so run installation, boot and the changed tasks again.

[Distribution guide](distributions.md) · [Host tools](../../tools/README.md) · [M14 input verification](../../tools/build/m14_integrity.py) · [M14.11 acceptance report](../../evidence/M14/11/acceptance-results.json)

"""Verify Windows x64 file, GPU and WHP operations in QEMU."""
import argparse
import hashlib
import io
import json
import os
import re
import secrets
from pathlib import Path
import sys
import zipfile

import replay7

parser = argparse.ArgumentParser(description=__doc__)
mode = parser.add_mutually_exclusive_group()
mode.add_argument("--whp", action="store_true", help="Run the WHP partition test")
mode.add_argument("--gpu", action="store_true", help="Run the VirGL GPU process ownership test")
mode.add_argument("--driver", action="store_true", help="Run the app-private WDM ABI fixture")
parser.add_argument("--dispatch-status-check", action="store_true")
parser.add_argument("--critical-region", action="store_true", help="Verify WDM critical region imports in DriverEntry")
parser.add_argument("--device-references", action="store_true", help="Verify private WDM device object references")
parser.add_argument("--usb-properties", action="store_true", help="Query the hardware IDs of a USB-backed PDO")
parser.add_argument("--interface-properties", action="store_true", help="Exercise registered interface property storage")
parser.add_argument("--interface-reboot", action="store_true", help="Read a saved interface property after a disk-only boot")
parser.add_argument("--wcsnicmp", action="store_true", help="Exercise the kernel CRT comparison export")
parser.add_argument("--spin-locks", action="store_true", help="Exercise private dispatch-level spin locks")
parser.add_argument("--invalid-spin-release", action="store_true", help="Deliberately restore a wrong spin-lock level")
parser.add_argument("--feature-provider", action="store_true", help="Check WDM feature provider callback and usage reporting")
parser.add_argument("--stale-feature-provider", action="store_true", help="Arm a provider after unregistering it")
parser.add_argument("--feature-notifications", action="store_true", help="Check typed driver feature notifications")
parser.add_argument("--random-ex", action="store_true", help="Verify the WDM seeded random-number export")
parser.add_argument("--mdl", action="store_true", help="Exercise pinned MDLs and real partial-buffer reads")
parser.add_argument("--invalid-partial-mdl", action="store_true", help="Build a partial MDL outside its source")
parser.add_argument("--interlocked-lists", action="store_true", help="Exercise ordered atomic doubly linked list operations")
parser.add_argument("--invalid-list-links", action="store_true", help="Supply inconsistent reciprocal list links")
parser.add_argument("--source-commit", help="Require the ISO manifest to identify this full Git commit")
parser.add_argument("--retain-device-reference", action="store_true", help="Leave a live reference to test teardown rejection")
parser.add_argument("--console-fix", action="store_true", help="Use the isolated console-control candidate")
parser.add_argument("--reference-driver", choices=("hidclass", "winusb"), help="Check rejection of an unmodified local Windows driver")
parser.add_argument("--reference-hid", dest="reference_driver", action="store_const", const="hidclass",
                    help="Check rejection of the local Windows HID class reference")
parser.add_argument("--whp-long", action="store_true", help="Exercise a paged AMD64 guest after the real-mode cases")
parser.add_argument("--wgl", action="store_true", help="Exercise Windows OpenGL imports on VirGL")
parser.add_argument("--image-revision",
                    help="Run the same trace on the shared M14.13 development ISO")
parser.add_argument("--file-size", type=int, default=100)
args = parser.parse_args()
if args.image_revision and not re.fullmatch(r"stage13[a-z0-9]{0,8}", args.image_revision):
    parser.error("--image-revision must be a lowercase stage13 build revision")
if not 100 <= args.file_size <= 8192 or (args.file_size != 100 and (args.whp or args.gpu or args.driver)):
    parser.error("--file-size requires the file-control probe and a size from 100 to 8192")
if args.wgl and not args.gpu:
    parser.error("--wgl requires --gpu")
if args.whp_long and not args.whp:
    parser.error("--whp-long requires --whp")
if args.retain_device_reference and not args.device_references:
    parser.error("--retain-device-reference requires --device-references")
if args.device_references and not args.driver:
    parser.error("--device-references requires --driver")
if args.usb_properties and (not args.driver or args.device_references):
    parser.error("--usb-properties requires --driver without --device-references")
if args.interface_properties and not args.usb_properties:
    parser.error("--interface-properties requires --usb-properties")
if args.interface_reboot and not args.interface_properties:
    parser.error("--interface-reboot requires --interface-properties")
if args.wcsnicmp and not args.driver:
    parser.error("--wcsnicmp requires --driver")
if args.spin_locks and not args.driver:
    parser.error("--spin-locks requires --driver")
if args.invalid_spin_release and not args.spin_locks:
    parser.error("--invalid-spin-release requires --spin-locks")
if args.feature_provider and not args.driver:
    parser.error("--feature-provider requires --driver")
if args.stale_feature_provider and not args.feature_provider:
    parser.error("--stale-feature-provider requires --feature-provider")
if args.feature_notifications and not args.driver:
    parser.error("--feature-notifications requires --driver")
if args.random_ex and not args.driver:
    parser.error("--random-ex requires --driver")
if args.mdl and not args.driver:
    parser.error("--mdl requires --driver")
if args.invalid_partial_mdl and not args.mdl:
    parser.error("--invalid-partial-mdl requires --mdl")
if args.interlocked_lists and not args.driver:
    parser.error("--interlocked-lists requires --driver")
if args.invalid_list_links and not args.interlocked_lists:
    parser.error("--invalid-list-links requires --interlocked-lists")
if args.critical_region and not args.driver:
    parser.error("--critical-region requires --driver")
if args.reference_driver and not args.driver:
    parser.error("--reference-driver requires --driver")
if args.console_fix and not args.driver:
    parser.error("--console-fix requires --driver")
revision = ("stage13buffer" if args.console_fix else "stage13whplong" if args.whp_long else "stage13whp" if args.whp else
            "stage13paint" if args.wgl else "stage13gpuapp" if args.gpu else "stage13fsctl")
revision = args.image_revision or revision
wdm_base_revision = "stage13event" if revision in ("stage13quiesce", "stage13irp", "stage13pool") else revision
wdm_input = 1024 + secrets.randbelow((1 << 30) - 1024) if args.driver else None
pending_input = 1024 + secrets.randbelow((1 << 30) - 1024) if args.driver else None
amd64_addend = 0x37 if revision in ("stage13audit", "stage13checked", "stage13mutex") else 0x21
replay7.REPLACEMENTS.extend((("EngacerOS-M14STAGE7", "EngacerOS-M14" + revision.upper()),
                             ("m14stage7", "m14" + revision)))
sys.meta_path.insert(0, replay7.ReplayLoader())
from window144_native import ROOT, StoppedDisk, c, clone, f, library, output, t, task, ui

sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def build(out, interface_phase=0):
    tools = pinned_tools()
    obj, exe = out / "probe.obj", out / "probe.exe"
    exports = {"kernel32": ("WriteFile", "GetStdHandle", "ExitProcess")}
    if revision in ("stage13counter", "stage13quiesce", "stage13irp", "stage13pool"):
        exports["kernel32"] += ("QueryPerformanceCounter", "QueryPerformanceFrequency")
    if args.whp:
        exports["winhvplatform"] = ("WHvCreatePartition", "WHvSetPartitionProperty",
                                    "WHvSetupPartition", "WHvDeletePartition",
                                    "WHvCreateVirtualProcessor", "WHvDeleteVirtualProcessor",
                                    "WHvGetVirtualProcessorRegisters", "WHvSetVirtualProcessorRegisters",
                                    "WHvMapGpaRange", "WHvUnmapGpaRange", "WHvRunVirtualProcessor",
                                    "WHvCancelRunVirtualProcessor")
        exports["kernel32"] += ("VirtualAlloc", "VirtualFree", "VirtualProtect", "CreateThread",
                               "WaitForSingleObject", "GetExitCodeThread", "CloseHandle", "Sleep")
    elif args.wgl:
        exports["engacergpu"] = ("EngacerGpuDeleteContext",)
        exports["opengl32"] = ("wglCreateContext", "wglMakeCurrent", "wglDeleteContext",
                               "glClearColor", "glClear", "glReadPixels", "glGetError",
                               "glScissor", "glEnable", "glDisable")
        exports["gdi32"] = ("ChoosePixelFormat", "SetPixelFormat", "SwapBuffers")
        exports["user32"] = ("GetDC", "ReleaseDC", "RegisterClassW", "CreateWindowExW",
                             "DestroyWindow", "DefWindowProcW", "GetClientRect", "MoveWindow", "UpdateWindow")
        exports["kernel32"] += ("Sleep",)
    elif args.gpu:
        exports["engacergpu"] = ("EngacerGpuCreateContext", "EngacerGpuClear",
                                "EngacerGpuReadPixels", "EngacerGpuDeleteContext")
        exports["kernel32"] += ("GetCommandLineW", "CreateEventW", "OpenEventW", "SetEvent", "CreateProcessW",
                               "WaitForSingleObject", "GetExitCodeProcess", "CloseHandle", "GetLastError")
    elif args.driver:
        exports["engacerdriver"] = ("EngacerDriverControlW", "EngacerDriverControlExW")
        if args.usb_properties:
            exports["user32"] = ("GetRawInputDeviceList",)
        exports["kernel32"] += ("CreateThread", "CancelSynchronousIo", "WaitForSingleObject",
                                "GetLastError", "CloseHandle", "Sleep", "SetConsoleCtrlHandler",
                                "GetModuleHandleW", "GetProcAddress", "GetCurrentThreadId",
                                "GetConsoleMode", "SetConsoleMode", "GetConsoleScreenBufferInfo")
        if wdm_base_revision == "stage13event":
            exports["kernel32"] += ("CreateEventW",)
    else:
        exports["kernel32"] += ("CreateFileW", "DeviceIoControl", "CloseHandle", "GetLastError",
                               "CreateEventW", "WaitForSingleObject", "GetOverlappedResult")
    libraries = []
    for dll, names in exports.items():
        definition, library_path = out / (dll + ".def"), out / (dll + ".lib")
        definition.write_text(f"LIBRARY {dll}.dll\nEXPORTS\n" + "\n".join(names) + "\n", encoding="ascii")
        command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition),
                 "/out:" + str(library_path)])
        libraries.append(library_path)
    probe = "whp1413_probe.c" if args.whp else "wgl1413_probe.c" if args.wgl else "gpu1413_probe.c" if args.gpu else "wdm_driver1413_probe.c" if args.driver else "file_control1413_probe.c"
    defines = ["-DWHP_LONG_MODE1413"] if args.whp_long else []
    if args.driver:
        if args.usb_properties:
            defines.append("-DUSB_PROPERTY_FIXTURE1413")
        if args.interface_properties:
            defines.append("-DUSB_INTERFACE_PROPERTY_FIXTURE1413")
        if interface_phase:
            defines.append(f"-DUSB_INTERFACE_REBOOT_PHASE={interface_phase}")
        if args.dispatch_status_check:
            defines.append("-DDISPATCH_STATUS_FIXTURE1413")
        defines.extend((f"-DWDM_BUFFERED_INPUT={wdm_input}", f"-DWDM_PENDING_INPUT={pending_input}"))
        if revision in ("stage13counter", "stage13quiesce", "stage13irp", "stage13pool"):
            defines.append("-DCOUNTER_FIXTURE1413")
        if wdm_base_revision in ("stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            defines.append("-DSTATUS_FIXTURE1413")
        if wdm_base_revision in ("stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            defines.append("-DMISSING_DRIVER_FIXTURE1413")
        if wdm_base_revision in ("stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            defines.append("-DBAD_PE_DRIVER_FIXTURE1413")
        if wdm_base_revision in ("stage13sections", "stage13reloc", "stage13event"):
            defines.append("-DBAD_SECTION_DRIVER_FIXTURE1413")
        if wdm_base_revision in ("stage13reloc", "stage13event"):
            defines.append("-DBAD_RELOCATION_DRIVER_FIXTURE1413")
        if wdm_base_revision == "stage13event":
            defines.append("-DEVENT_STATE_FIXTURE1413")
    if args.whp_long:
        defines.append(f"-DWHP_AMD64_ADDEND={amd64_addend}")
    if not (args.whp or args.gpu or args.driver):
        defines.append(f"-DFILE_CONTROL_BYTES={args.file_size}")
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
             *defines, "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-I", ROOT / "include", "-c",
             ROOT / "tests/m14" / probe, "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:console", "/entry:entry",
             "/dynamicbase", "/fixed:no", "/out:" + str(exe), obj, *libraries])
    return exe.read_bytes()


def build_driver(out, unsupported=False):
    if unsupported:
        out = out / "unsupported"
        out.mkdir(exist_ok=True)
    tools = pinned_tools()
    definition = out / "wdm-ntoskrnl.def"
    imports = out / "wdm-ntoskrnl.lib"
    obj, image = out / "wdm-fixture.obj", out / "Driver1413.sys"
    exports = ("IofCompleteRequest\nRtlInitUnicodeString\nRtlCopyUnicodeString\n"
               "IoInitializeRemoveLockEx\nIoAcquireRemoveLockEx\n"
               "IoReleaseRemoveLockEx\nIoReleaseRemoveLockAndWaitEx\n"
               "IoAllocateWorkItem\nIoFreeWorkItem\nIoQueueWorkItem\n"
               "IoAcquireCancelSpinLock\nIoReleaseCancelSpinLock\n"
               "MmGetSystemRoutineAddress\n")
    if wdm_base_revision in ("stage13mutex", "stage13compare", "stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        exports += "ExAcquireFastMutexUnsafe\nExReleaseFastMutexUnsafe\n"
    if wdm_base_revision in ("stage13compare", "stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        exports += "RtlCompareMemory\n"
    if wdm_base_revision in ("stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        exports += "RtlGUIDFromString\n"
    if revision in ("stage13kevent", "stage13quiesce", "stage13irp", "stage13pool"):
        exports += "KeInitializeEvent\nKeSetEvent\nKeWaitForSingleObject\n"
    if revision == "stage13pool":
        exports += "ExAllocatePool2\nExFreePoolWithTag\n"
    if args.critical_region:
        exports += "KeEnterCriticalRegion\nKeLeaveCriticalRegion\nKeAreApcsDisabled\n"
    if args.wcsnicmp:
        exports += "_wcsnicmp\n"
    if args.spin_locks:
        exports += "KeInitializeSpinLock\nKeAcquireSpinLockRaiseToDpc\nKeReleaseSpinLock\nKeGetCurrentIrql\n"
    if args.feature_provider:
        exports += ("RtlRegisterFeatureUsageProvider\nRtlUnregisterFeatureUsageProvider\n"
                    "RtlArmFeatureUsageProviderFlushNotification\nRtlRecordFeatureUsage\n")
    if args.feature_notifications:
        exports += "RtlNotifyFeatureUsage\n"
    if args.random_ex:
        exports += "RtlRandomEx\n"
    if args.mdl:
        if revision != "stage13pool":
            exports += "ExAllocatePool2\nExFreePoolWithTag\n"
        exports += ("IoAllocateMdl\nIoBuildPartialMdl\nIoFreeMdl\nMmBuildMdlForNonPagedPool\n"
                    "MmProbeAndLockPages\nMmUnlockPages\n")
    if args.interlocked_lists:
        if not args.spin_locks:
            exports += "KeInitializeSpinLock\n"
        exports += "ExInterlockedInsertHeadList\nExInterlockedInsertTailList\nExInterlockedRemoveHeadList\n"
    if args.device_references:
        exports += "IoGetAttachedDeviceReference\nIoGetLowerDeviceObject\nObfDereferenceObject\n"
    if args.usb_properties:
        exports += "IoGetAttachedDeviceReference\nIoGetLowerDeviceObject\nObfDereferenceObject\nIoGetDevicePropertyData\n"
    if args.interface_properties:
        exports += ("IoRegisterDeviceInterface\nIoSetDeviceInterfacePropertyData\n"
                    "IoGetDeviceInterfacePropertyData\nRtlFreeUnicodeString\n")
    if unsupported:
        exports += "ExGetPreviousMode\n"
    definition.write_text("LIBRARY ntoskrnl.exe\nEXPORTS\n" + exports, encoding="ascii")
    command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(definition), "/out:" + str(imports)])
    defines = ["-DUNSUPPORTED_DRIVER_IMPORT1413"] if unsupported else []
    if revision == "stage13pool":
        defines.append("-DPOOL_FIXTURE1413")
    if args.critical_region:
        defines.append("-DCRITICAL_REGION_FIXTURE1413")
    if args.wcsnicmp:
        defines.append("-DWCSNICMP_FIXTURE1413")
    if args.spin_locks:
        defines.append("-DSPIN_LOCK_FIXTURE1413")
    if args.invalid_spin_release:
        defines.append("-DSPIN_BAD_RELEASE_FIXTURE1413")
    if args.feature_provider:
        defines.append("-DFEATURE_PROVIDER_FIXTURE1413")
    if args.stale_feature_provider:
        defines.append("-DSTALE_FEATURE_PROVIDER_FIXTURE1413")
    if args.feature_notifications:
        defines.append("-DFEATURE_NOTIFICATION_FIXTURE1413")
    if args.random_ex:
        defines.append("-DRANDOM_EX_FIXTURE1413")
    if args.mdl:
        defines.append("-DMDL_FIXTURE1413")
    if args.invalid_partial_mdl:
        defines.append("-DINVALID_PARTIAL_MDL_FIXTURE1413")
    if args.interlocked_lists:
        defines.append("-DINTERLOCKED_LIST_FIXTURE1413")
    if args.invalid_list_links:
        defines.append("-DINVALID_INTERLOCKED_LIST_FIXTURE1413")
    if args.device_references:
        defines.append("-DDEVICE_REFERENCE_FIXTURE1413")
    if args.usb_properties:
        defines.append("-DUSB_PROPERTY_FIXTURE1413")
    if args.interface_properties:
        defines.append("-DUSB_INTERFACE_PROPERTY_FIXTURE1413")
    if args.retain_device_reference:
        defines.append("-DRETAIN_DEVICE_REFERENCE1413")
    if args.dispatch_status_check:
        defines.append("-DDISPATCH_STATUS_FIXTURE1413")
    if revision in ("stage13kevent", "stage13quiesce", "stage13irp", "stage13pool"):
        defines.append("-DKEVENT_FIXTURE1413")
    if wdm_base_revision in ("stage13mutex", "stage13compare", "stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        defines.append("-DFAST_MUTEX_FIXTURE1413")
    if wdm_base_revision in ("stage13compare", "stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        defines.append("-DCOMPARE_MEMORY_FIXTURE1413")

    if wdm_base_revision in ("stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        defines.append("-DGUID_FIXTURE1413")
    if wdm_base_revision in ("stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        defines.append("-DSTATUS_FIXTURE1413")
    libraries = [imports]
    if revision in ("stage13counter", "stage13quiesce", "stage13irp", "stage13pool"):
        defines.append("-DCOUNTER_FIXTURE1413")
        hal_definition = out / "wdm-hal.def"
        hal_imports = out / "wdm-hal.lib"
        hal_definition.write_text("LIBRARY hal.dll\nEXPORTS\nKeQueryPerformanceCounter\n", encoding="ascii")
        command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(hal_definition), "/out:" + str(hal_imports)])
        libraries.append(hal_imports)
    if wdm_base_revision in ("stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
        defines.append("-DUSB_DESCRIPTOR_FIXTURE1413")
        usb_definition = out / "wdm-usbd.def"
        usb_imports = out / "wdm-usbd.lib"
        usb_definition.write_text("LIBRARY usbd.sys\nEXPORTS\nUSBD_ParseDescriptors\n"
                                  "USBD_ParseConfigurationDescriptorEx\n", encoding="ascii")
        command([tools["lld-link"], "/lib", "/machine:x64", "/def:" + str(usb_definition), "/out:" + str(usb_imports)])
        libraries.append(usb_imports)
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra", "-Werror",
             *defines, "-ffreestanding", "-fno-builtin", "-fno-stack-protector", "-I", ROOT / "include",
             "-c", ROOT / "tests/m14/wdm_driver1413_fixture.c", "-o", obj])
    command([tools["lld-link"], "/nodefaultlib", "/timestamp:0", "/subsystem:native", "/driver",
             "/entry:DriverEntry", "/dynamicbase", "/fixed:no", "/out:" + str(image), obj, *libraries])
    return image.read_bytes()


def main():
    stage = ROOT / "build/m14-native" / revision
    out = stage / ("whp" if args.whp else "gpu" if args.gpu else
                   ("wdm-reference-hid" if args.reference_driver=="hidclass" else "wdm-reference-winusb") if args.reference_driver else
                   "wdm-driver" if args.driver else "file-control")
    out.mkdir(parents=True, exist_ok=True)
    for artifact in ("results.json", "first-unresolved-import.txt",
                     "wdm-driver-caller-output.txt", "wdm-driver-serial.log"):
        (out / artifact).unlink(missing_ok=True)
    c.OUT = out
    fixture = build(out, 1 if args.interface_reboot else 0)
    driver = build_driver(out) if args.driver else None
    if args.reference_driver:
        unsupported_driver = (Path(os.environ["SystemRoot"]) /
                              f"System32/drivers/{args.reference_driver}.sys").read_bytes()
    else:
        unsupported_driver = build_driver(out, unsupported=True) if args.driver else None
    manifest = json.loads(ui.manifest_path12().read_bytes())
    if args.source_commit and manifest.get("source_commit") != args.source_commit:
        raise RuntimeError(f"Expected media for {args.source_commit}, found {manifest.get('source_commit')}")
    baseline = json.loads((stage / "compact/results.json").read_bytes())
    if not (baseline["passed"] and baseline["build_id"] == manifest["build_id"]):
        raise AssertionError("Required native check failed")
    iso_name = ui.IMAGE12 + ".iso"
    if baseline["iso_sha256"] != manifest["artifacts"][iso_name]["sha256"] or baseline["iso_sha256"] != ui.q.digest(ROOT / "dist" / iso_name):
        raise AssertionError("Native baseline differs from the verified ISO")
    source = (Path(os.environ["LOCALAPPDATA"]) / f"EngineOS/Tests/M6/m141-{revision}-compact"
              / baseline["owned_fixture"] / "owned.img")
    work, disk, _ = clone(ui, source, "m1413-file-control")

    def boot(name, cpu=None):
        extra = ["-cpu", cpu] if cpu else []
        if args.gpu and name == "gpu":
            extra += ["-device", "virtio-gpu-gl-pci"]
        guest = ui.guest(work / name, disk, media="installed", ready="M7_DESKTOP_READY", ram=128, extra=extra)
        if args.gpu and name == "gpu":
            guest.args[guest.args.index("-display")+1] = "egl-headless"
        ui.s.normal_boot(guest)
        return guest

    def desktop(guest):
        guest.wait("M7_DESKTOP_READY build=" + baseline["build_id"])
        pointer = ui.Pointer(guest)
        pointer.drain()
        c.key(guest, "esc")
        t.close_all(guest, pointer)
        t.launch(guest, pointer, "windows apps", 19)
        return pointer

    with boot("install-product") as guest:
        pointer = desktop(guest)
        pointer.desktop(12001, True)
        task(guest, pointer, 12003)
        if args.console_fix:
            task(guest, pointer, 12006)
            task(guest, pointer, 12007)
    if args.console_fix:
        documents = "/Users/Owner/Documents/"
        original = ui.s.s.document(disk, documents + "EngineOS-Windows.txt")
        extracted = ui.s.s.document(disk, documents + "EngineOS-Windows-Extracted/EngineOS-Windows.txt")
        if not original or original != extracted:
            raise AssertionError("Original 7-Zip did not round-trip the sample file")
        archive = ui.s.s.document(disk, documents + "EngineOS-Windows.zip")
        with zipfile.ZipFile(io.BytesIO(archive)) as reader:
            if reader.read("EngineOS-Windows.txt") != original:
                raise AssertionError("Independent ZIP reader returned different bytes")
    volume = StoppedDisk(disk, library())
    try:
        product = "/Applications/Windows/{23170F69-40C1-2702-2606-000001000000}"
        volume.put(product + "/7zFM.exe", fixture)
        if driver:
            volume.put(product + "/Driver1413.sys", driver)
            volume.put(product + "/DriverUnsupported1413.sys", unsupported_driver)
            if wdm_base_revision in ("stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
                header_offset = int.from_bytes(driver[60:64], "little")
                malformed = {
                    "DriverBadSignature1413.sys": bytes(64),
                    "DriverBadOffset1413.sys": b"MZ" + bytes(58) + (4096).to_bytes(4, "little"),
                    "DriverShortHeader1413.sys": driver[:header_offset + 24 + 32],
                }
                if wdm_base_revision in ("stage13sections", "stage13reloc", "stage13event"):
                    optional = header_offset + 24
                    sections = optional + int.from_bytes(driver[header_offset + 20:header_offset + 22], "little")
                    wrong_subsystem = bytearray(driver)
                    wrong_subsystem[optional + 68:optional + 70] = (3).to_bytes(2, "little")
                    write_execute = bytearray(driver)
                    flags = int.from_bytes(driver[sections + 36:sections + 40], "little")
                    write_execute[sections + 36:sections + 40] = (flags | 0xa0000000).to_bytes(4, "little")
                    bad_section_range = bytearray(driver)
                    bad_section_range[sections + 20:sections + 24] = len(driver).to_bytes(4, "little")
                    malformed.update({
                        "DriverWrongSubsystem1413.sys": wrong_subsystem,
                        "DriverWriteExecute1413.sys": write_execute,
                        "DriverBadSectionRange1413.sys": bad_section_range,
                    })
                if wdm_base_revision in ("stage13reloc", "stage13event"):
                    count = int.from_bytes(driver[header_offset + 6:header_offset + 8], "little")
                    reloc_rva = int.from_bytes(driver[optional + 152:optional + 156], "little")
                    for section in range(sections, sections + count * 40, 40):
                        start = int.from_bytes(driver[section + 12:section + 16], "little")
                        length = int.from_bytes(driver[section + 16:section + 20], "little")
                        if start <= reloc_rva and reloc_rva + 10 <= start + length:
                            file_offset = int.from_bytes(driver[section + 20:section + 24], "little") + reloc_rva - start
                            break
                    else:
                        raise AssertionError("Fixture has no file-backed relocation block")
                    bad_block = bytearray(driver)
                    bad_block[file_offset + 4:file_offset + 8] = (6).to_bytes(4, "little")
                    bad_type = bytearray(driver)
                    bad_type[file_offset + 8:file_offset + 10] = (0x3000).to_bytes(2, "little")
                    malformed.update({
                        "DriverBadRelocBlock1413.sys": bad_block,
                        "DriverBadRelocType1413.sys": bad_type,
                    })
                for name, image in malformed.items():
                    volume.put(product + "/" + name, bytes(image))
    finally:
        volume.close()
    visible_pixels = 0

    def observe_wgl(guest):
        nonlocal visible_pixels
        if visible_pixels or "M1413_WGL_FRAME_PRESENTED" not in output(guest):
            return
        from PIL import Image
        ui.raw_shot(guest, out, "wgl-frame", True)
        with Image.open(out / "wgl-frame.png") as frame:
            visible_pixels = sum(count for count, color in frame.convert("RGB").getcolors(frame.width * frame.height)
                                 if color == (128, 64, 255))

    def test(name, expected, cpu=None, inspect_reference=True):
        with boot(name, cpu) as guest:
            pointer = desktop(guest)
            task(guest, pointer, 12005)
            pages_before = f.stats(guest)[0]
            marker = len(guest.log())
            try:
                output = task(guest, pointer, 12100, observe=observe_wgl if args.wgl else None)
            finally:
                (out / (name + "-serial.log")).write_text(guest.log()[marker:], encoding="utf-8")
            (out / (name + "-caller-output.txt")).write_text(output, encoding="utf-8")
            if expected not in output.splitlines():
                raise AssertionError(output)
            if args.reference_driver and inspect_reference:
                lines = output.splitlines()
                mapped = next((index for index, line in enumerate(lines)
                               if line.startswith(("Mapped PE image: DriverUnsupported1413.sys ", "Mapped original image: DriverUnsupported1413.sys "))), None)
                if mapped is None or mapped + 1 == len(lines):
                    raise AssertionError(output)
                missing_import = lines[mapped + 1]
                if not missing_import.startswith("Unsupported import: "):
                    raise AssertionError(output)
                (out / "first-unresolved-import.txt").write_text(missing_import + "\n", encoding="utf-8")
            return f.stats(guest)[0] - pages_before, output

    report = dict(passed=True, build_id=manifest["build_id"], iso_sha256=baseline["iso_sha256"],
                  source_commit=manifest.get("source_commit"),
                  fixture_sha256=hashlib.sha256(fixture).hexdigest())
    if args.whp:
        marker = "M1413_WHP_LONG_MODE_PASS" if args.whp_long else "M1413_WHP_CANCEL_PASS"
        nested, _ = test("nested", marker, "max,vendor=AuthenticAMD,svm=on,npt=on,x2apic=off")
        absent, _ = test("absent", "M1413_WHP_NO_SVM_PASS", "max,svm=off,x2apic=off")
        if not (nested == absent == 0):
            raise AssertionError((nested, absent))
        report.update(setup_on_nested_svm=True, setup_rejected_without_svm=True,
                      stale_handle_rejected=True, vcpu_created_deleted_recreated=True,
                      register_roundtrip=True, unsupported_register_set_atomic=True,
                      gpa_map_unmap_and_source_release=True, guest_halt_rax=0x141a,
                      guest_unmapped_fault_gpa=4096, vcpu_cancelled_by_sibling_thread=True,
                      retained_pages=nested)
        if args.whp_long:
            report.update(amd64_halt_rax=f"{0x1122334455667788 + amd64_addend:#x}", amd64_halt_rip="0x20000e",
                          amd64_unmapped_fault_gpa="0x6000", amd64_control_register_roundtrip=True,
                          amd64_port_write=0x5a, amd64_emulated_port_read=0x42, amd64_port=0x3f8)
    elif args.wgl:
        retained, observed = test("gpu", "M1413_WGL_COLOR_PASS")
        recovered = "M1413_WGL_RECREATED" in observed.splitlines()
        if not (retained == 0 and visible_pixels >= 1024 and recovered):
            raise AssertionError((retained, visible_pixels, recovered))
        report.update(device="virtio-gpu-gl-pci", contexts=2, readback_pixels=112,
                      stale_native_context_recreated=recovered,
                      scissor_readback_pixels=16, scissor_changed_pixels=2,
                      scissor_clipped_negative_origin=True, scissor_rejected_negative_width=True,
                      scissor_disable_restored_full_clear=True,
                      swaps=12, compositor_matching_pixels=visible_pixels,
                      window_native_target_far_corner_verified=True, window_target_resizes=2,
                      move_window_repaint_callback_verified=True,
                      second_target_survived_both_window_resizes=True,
                      stale_context_rejected=True, invalid_read_preserved_output=True,
                      second_target_survived_first_context_removal=True, retained_pages=retained)
    elif args.gpu:
        retained, _ = test("gpu", "M1413_GPU_PROCESS_ISOLATION_PASS")
        if not (retained == 0):
            raise AssertionError(retained)
        report.update(device="virtio-gpu-gl-pci", contexts=2, readback_pixels=64,
                      foreign_handle_rejected=True, stale_handle_rejected=True,
                      child_output_survived_parent_context_removal=True, retained_pages=retained)
    elif args.driver:
        retained, caller_output = test("wdm-driver", "M1413_WDM_DRIVER_CALLBACK_PASS")
        if args.wcsnicmp:
            report["kernel_wcsnicmp_fixture_completed"] = True
        if args.random_ex:
            report["private_random_ex_fixture_completed"] = True
        if args.mdl:
            report["private_mdl_fixture_completed"] = True
        if args.interlocked_lists:
            report["private_interlocked_list_fixture_completed"] = True
        if args.spin_locks:
            report["private_spin_lock_fixture_completed"] = True
        if args.feature_provider:
            totals = re.findall(r"^WDM feature usage: 372614/2=(\d+)$", caller_output, re.MULTILINE)
            if not totals or any(value != "31" for value in totals):
                raise AssertionError(f"Unexpected feature-provider totals: {totals!r}")
            report["private_feature_provider_totals"] = [int(value) for value in totals]
        if args.feature_notifications:
            reports = re.findall(r"^WDM feature notification: (\d+/\d+/\d+)$", caller_output, re.MULTILINE)
            expected = ["372615/9/13", "372615/9/19", "372616/40/19"]
            if not reports or len(reports) % len(expected) or reports != expected * (len(reports) // len(expected)):
                raise AssertionError(f"Unexpected feature notifications: {reports!r}")
            report["private_feature_notifications"] = reports
        if args.usb_properties:
            if "M1413_WDM_USB_PROPERTY_PASS" not in caller_output.splitlines():
                raise AssertionError(caller_output)
            report["usb_property_fixture_completed"] = True
        if args.interface_properties:
            if "M1413_WDM_INTERFACE_PROPERTY_PASS" not in caller_output.splitlines():
                raise AssertionError(caller_output)
            report["usb_interface_property_fixture_completed"] = True
        if args.interface_reboot:
            if "M1413_WDM_INTERFACE_REBOOT_VALUE_SAVED" not in caller_output.splitlines():
                raise AssertionError(caller_output)
            reader_dir = out / "reboot-reader"
            reader_dir.mkdir(exist_ok=True)
            reader = build(reader_dir, 2)
            volume = StoppedDisk(disk, library())
            try:
                volume.put(product + "/7zFM.exe", reader)
            finally:
                volume.close()
            reader_retained, _ = test("wdm-interface-reboot", "M1413_WDM_INTERFACE_REBOOT_READ_PASS",
                                      inspect_reference=False)
            if reader_retained != 0:
                raise AssertionError(reader_retained)
            report.update(interface_property_after_disk_only_boot=True,
                          interface_reboot_reader_sha256=hashlib.sha256(reader).hexdigest(),
                          interface_reboot_retained_pages=reader_retained)
        expected_results = {"BUFFERED": wdm_input * 2 + 1, "PENDING": pending_input + 37,
                            "DRAINING": pending_input + 37}
        observations = {}
        for name, expected_value in expected_results.items():
            values = re.findall(rf"^M1413_WDM_{name}_RESULT=([0-9a-f]{{8}})$", caller_output, re.MULTILINE)
            if len(values) != 1 or int(values[0], 16) != expected_value:
                raise AssertionError(f"Unexpected guest {name} result: {values!r}")
            observations[name] = int(values[0], 16)
        if not (retained == 0):
            raise AssertionError(retained)
        report.update(driver_sha256=hashlib.sha256(driver).hexdigest(),
                      caller_role="compiled WDM test probe",
                      buffered_request_input=wdm_input, buffered_request_output=observations["BUFFERED"],
                      unsupported_request_rejected=True, retained_pages=retained,
                      unsupported_driver_sha256=hashlib.sha256(unsupported_driver).hexdigest(),
                      unknown_import_rejected_and_app_continued=True,
                      counted_unicode_init_copy_and_truncation_verified=True,
                      variable_buffer_lengths_and_tail_preservation=True,
                      missing_and_duplicate_completion_rejected=True,
                      oversized_request_and_completion_rejected=True,
                      driver_remove_lock_closed_admission=True,
                      counted_dynamic_kernel_routine_lookup_verified=True,
                      unavailable_mapping_routine_rejected=True,
                      pending_request_completed_on_worker_thread=True,
                      pending_request_input=pending_input, pending_request_output=observations["PENDING"],
                      draining_request_output=observations["DRAINING"],
                      removal_waited_for_pending_reference=True,
                      concurrent_acquire_during_removal_rejected=True,
                      pending_request_cancelled_by_sibling_thread=True,
                      cancelled_output_buffer_preserved=True,
                      registered_cancel_callback_taken_once=True,
                      successful_request_after_cancellation=True)
        if wdm_base_revision in ("stage13mutex", "stage13compare", "stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["fast_mutex_worker_observed_protected_phase"]=True
        if wdm_base_revision in ("stage13compare", "stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["memory_comparison_prefix_cases"] = 34
        if wdm_base_revision in ("stage13usbd", "stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["usb_descriptor_parse_checks"] = 9
        if wdm_base_revision in ("stage13guid", "stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["counted_guid_conversion_checks"] = 3
        if wdm_base_revision in ("stage13status", "stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["driver_status_to_win32"] = {"invalid_device_request": 1, "data_error": 23, "delete_pending": 5}
        if wdm_base_revision in ("stage13missing", "stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["missing_driver_failed_and_caller_continued"] = True
        if wdm_base_revision in ("stage13badpe", "stage13sections", "stage13reloc", "stage13event"):
            report["malformed_driver_images_rejected"] = {
                name: hashlib.sha256(image).hexdigest() for name, image in malformed.items()
            }
        if revision in ("stage13kevent", "stage13quiesce", "stage13irp", "stage13pool"):
            report["native_driver_event_signal_wait_verified"] = True
        if revision in ("stage13counter", "stage13quiesce", "stage13irp", "stage13pool"):
            report["native_driver_counter_matches_win32_frequency"] = True
        if revision == "stage13pool":
            report["native_driver_pool_zero_fill_quota_and_cleanup_verified"] = True
        if args.dispatch_status_check:
            report["inconsistent_dispatch_and_completion_rejected"] = True
        if args.critical_region:
            report["driver_entry_verified_nested_critical_regions"] = True
        if args.device_references:
            report["driver_entry_verified_private_device_references"] = True
        if wdm_base_revision == "stage13event":
            report["native_event_previous_state_verified"] = True
        if args.console_fix:
            report.update(console_ctrl_break_dispatched_on_worker_in_reverse_registration_order=True,
                          invalid_signal_and_unsupported_group_rejected=True,
                          unsupported_screen_buffer_query_preserved_output=True,
                          original_7zip_roundtrip_sha256=hashlib.sha256(original).hexdigest())
        if args.reference_driver:
            report.update(original_driver=args.reference_driver+".sys",
                          original_driver_compatibility_verified=False,
                          original_driver_rejected_before_driver_entry=True,
                          first_unresolved_import=(out / "first-unresolved-import.txt")
                          .read_text(encoding="utf-8").strip().removeprefix("Unsupported import: "))
    else:
        retained, _ = test("file-control", "M1413_FILE_CONTROL_PASS")
        payload = ui.s.s.document(disk, "/Users/Owner/Documents/FileControl1413.bin")
        if payload != b"\x01" + bytes(args.file_size - 1) or retained != 0:
            raise AssertionError("File-control payload or resource lifetime was incorrect")
        report.update(expected_range=[args.file_size - 25, 25], file_size=len(payload),
                      persisted_file_sha256=hashlib.sha256(payload).hexdigest(),
                      retained_pages=retained, eof_empty=True, rejected_write_only=True,
                      rejected_short_buffer=True, rejected_overflow=True, rejected_closed_handle=True,
                      native_compression_format=0, short_query_preserved_output=True,
                      overlapped_completion_signaled=True, overlapped_error_propagated=True)
    (out / "results.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()

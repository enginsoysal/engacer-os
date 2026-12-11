# HIDCLASS status interpretation correction

This corrects the interpretation of `HIDCLASS_ENTRY_STATUS` in
`hidclass-trace.json`. The original output string came from the test caller's
return value for `EngacerDriverControlExW`, not from the driver's `DriverEntry`.

The recorded run used installed QEMU build `02960b7c2f92d5db48caaa1c4ab77a2f`
(ISO SHA-256 `df90eb9661e8f5bb98f7ee14d736f4d8813eac634f609325d4c7aec44c414d68`).
It mapped the original Microsoft `hidclass.sys` (SHA-256
`550a5ff35559ea9805feca5f5c739a61a82fa1dea62d5ae2758b222fc10a3a4a`),
`wmilib.sys` and `hidparse.sys`. The imports resolved and QEMU executed the
original image's entry code at RVA `0x45010`. Its call to original image RVA
`0x380fc` returned zero (`xor eax,eax; ret`), so DriverEntry returned success.
The installed runtime instruction trace is retained in
[`driver-execution.log`](driver-execution.log); the exact observed sequence was:

```text
0x11006502b: callq 0x1100580fc
0x1100580fc: xorl %eax, %eax
0x1100580fe: retq
0x11006503a: retq
```

The caller then issued test IOCTL `0x80002000` through
`EngacerDriverControlExW`. The original class driver had no IRP_MJ_DEVICE_CONTROL
handler in this generic test instance, and the loader had no WDF default
control queue to dispatch to. The control operation returned
`STATUS_NOT_SUPPORTED` (`0xc00000bb`). This is not a DriverEntry failure.

This probe does **not** create a PnP HID device, enumerate a physical or virtual
HID collection, deliver a HID report to an application, or test cancellation
of a queued HID read on removal. Those acceptance items remain open.

The first caller used the inaccurate label `HIDCLASS_ENTRY_STATUS`. The
reproducible caller in this directory,
[`caller.c`](caller.c), now prints `HIDCLASS_CONTROL_STATUS`; the runner
rebuilds it from source before the QEMU run. The old source remains at
[`stage13getqueue/hidclass/caller.c`](../stage13getqueue/hidclass/caller.c)
as historical evidence. The loader's exact
control dispatch decision is in
[`loader141.inc`](../../../user/windows8/loader141.inc) and
[`wdf-queue1413.inc`](../../../user/windows8/wdf-queue1413.inc).

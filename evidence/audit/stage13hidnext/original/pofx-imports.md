# Original HIDCLASS PoFx registration

The original binary and ISO hashes are in hidclass-trace.json. Run
llvm-objdump -p and llvm-objdump -d on the original driver. Addresses
below use the preferred PE base.

At 0x180017bc5 the driver calls PoFxRegisterDevice through IAT address
0x180034340. Its descriptor has Version 1, one component and one idle
state. It supplies device required and not-required callbacks at
0x180010a80 and 0x180010850. On success it starts power management at
0x180017be8.

A negative registration status is returned from the helper at
0x180017c83. Its caller tests that result at 0x1800431e7 and branches
away from the normal initialization path. Exposing a registration
routine that always returns STATUS_NOT_SUPPORTED is therefore not a
substitute for the driver path.

The driver separately calls PoFxActivateComponent and PoFxIdleComponent
for component index 0 with flag 2 at 0x180004bbb and 0x180004f74. It
also sets the device idle timeout, reports D0 completion, acknowledges
the not-required callback and unregisters.

Relevant contracts:
https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-pofxregisterdevice
https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-pofxstartdevicepowermanagement
https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-pofxsetdeviceidletimeout

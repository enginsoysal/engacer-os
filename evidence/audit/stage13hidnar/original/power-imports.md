# Original HIDCLASS power notification imports

The original local Windows `hidclass.sys` has SHA-256
`550a5ff35559ea9805feca5f5c739a61a82fa1dea62d5ae2758b222fc10a3a4a`.
The [QEMU trace](hidclass-trace.json) stops before DriverEntry at
`PoUnregisterPowerSettingCallback`.

Run these PowerShell commands against the same binary to reproduce the
static inspection. The addresses below are preferred VAs from that binary.

```powershell
$f = Join-Path $env:SystemRoot 'System32/drivers/hidclass.sys'
Get-FileHash $f -Algorithm SHA256
llvm-objdump -p $f | Select-String 'DLL Name: ntoskrnl|PoRegisterPowerSettingCallback' -Context 3,1
llvm-objdump -d $f | Select-String '180034350' -Context 9,3
llvm-objdump -s $f | Select-String '18002aa10|18002aa20|18002ace0'
```

The ntoskrnl IAT starts at RVA `0x34088`. Zero-based slot 89 is
`PoRegisterPowerSettingCallback`, at preferred VA `0x180034350`.
The call at `0x180043225` passes the GUID at `0x18002ace0`. The call
at `0x180043302` chooses between the GUIDs at `0x18002aa10` and
`0x18002aa20`.

| Address | GUID | Setting |
|---|---|---|
| `0x18002ace0` | `6fe69556-704a-47a0-8f24-c28d936fda47` | Console display state |
| `0x18002aa10` | `02731015-4510-4526-99e6-e5a17ebd1aea` | Primary monitor power |
| `0x18002aa20` | `e1233993-eaa4-470f-9de7-a351c1b6fb71` | Low-power epoch |

These are static call sites. Which branch runs on Engacer OS still needs
runtime proof. The registration contract requires the current setting and
subsequent change notifications. The USB port idle/suspend path tracks a
different state. Display power and low-power epoch need actual state
providers before these registrations can succeed. Qualification must
exercise a state transition and confirm that unregister stops delivery.

References
[Windows callback contract](https://learn.microsoft.com/en-us/windows-hardware/drivers/ddi/wdm/nf-wdm-poregisterpowersettingcallback)
and [Windows power-setting GUIDs](https://learn.microsoft.com/en-us/windows/win32/power/power-setting-guids).

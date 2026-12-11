# Original HIDCLASS WNF dependencies

Image SHA-256: 550a5ff35559ea9805feca5f5c739a61a82fa1dea62d5ae2758b222fc10a3a4a.

Run llvm-objdump -p, llvm-objdump -d and llvm-objdump -s --section=.rdata
on the original hidclass.sys. Addresses below use the preferred PE base.

- At 0x1800425b9 the driver reads 0x41c6013da3bd3075 from
  0x18002ac58, puts it in a stack slot and passes that slot by address
  to ExSubscribeWnfStateChange at 0x1800433ae. This is
  WNF_PO_INPUT_SUPPRESS_NOTIFICATION_EX.
- The callback at 0x180017df0 uses ExQueryWnfStateData at 0x180017e17
  and checks that the returned length equals four bytes.
- ZwQueryWnfStateData at 0x18001d433 receives the address
  0x18002acd8, which holds 0x41c6013da3bc0875, WNF_PO_SCENARIO_CHANGE.

The first notification concerns Modern Standby input-suppression
policy. The second tracks a power diagnostics scenario. VGA scanout
alone cannot supply either payload.

State names and descriptions:
https://www.kokosoftware.pl/2022/05/16/__trashed/

# X36.11 — current process memory information

Independent development boot cf9b27e15798fa654a8a1b52cb1016a4 on c83e5eb72459b6cadfcd646cd544b8cbba44a6bd. The AMD64 program exercises MemoryBasicInformation on its own private allocation. The test checks page boundaries, state transitions and return lengths, with an independent prediction and VirtualQuery comparison. The provider identity 0x70010000 is outside the AMD64 guest mapping window and is rejected. It does not represent a mapped kernel32 image. Other processes and information classes remain unsupported. Run python -B qa/verify.py for the thirteen cases and 179 controls.

The isolated Windows Apps test reached RtlSetLastWin32Error and exited unsuccessfully. Run python -B isolated/verify.py for that observation and 40 negative controls. No observed 1117. Neither test represents full installation.

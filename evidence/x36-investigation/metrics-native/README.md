# X36.11 · Display and usable desktop

Developer build 4b1a3bf8f14ef75ed6f4e8722544fc6166bd7b71. Trimmed ESP SHA-256 07ad1a16c26a42201aee0b66078404ad69c018fd0ebd6f2aa5367a17affce62c. Kernel digest and segment boundaries in layout.log.

The same Windows probe binaries use GetSystemMetrics, SystemParametersInfoW (SPI_GETWORKAREA) and GetDeviceCaps on window DCs. The independent verifier locates the taskbar from the bottom of actual QMP screenshots. The i386 and AMD64 probes each ran twice per configuration. [1280 by 800](display) measured the first taskbar row at 740. [1024 by 768](second) measured it at 708. The two configurations rejected 760 mutated reports in total. See [child controls regression](regression).

This measures the single logical display at the tested scaling. It does not prove arbitrary scaling, multi-monitor desktops, physical DPI or the full set of device capabilities. The original [Firefox and Thunderbird helpers](vendor) were started separately and still failed before entry at USER32.dll!AppendMenuW. Run python frontier.py to reproduce 50 missing static bindings of 165 per helper. No installation or release ISO is claimed.

Eight guest boots with no observed storage error 1117. Negative checks include stale handles and altered reports.

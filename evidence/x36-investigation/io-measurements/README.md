# X36.11 · Trace before error reporting

Two diagnostic builds, four development boots, no observed 1117. No ISO.

* [API returns](returns/README.md) at f7e8e5ec5bbba8df89cf8a5fee74e54422756fb4 (4497f3f2f74fd5cd7bf625a4bf796ab3) show failed directory handle and attribute requests before FormatMessageW(0x8007000e). 42 altered records rejected.
* [Allocation sizes and file flags](vendor/README.md) at 257db52df6f2934c1df9f0a825a91b20f856eba6 (ece6e52a854426ac845b9d69f9242397) show both helpers requesting 33554560 bytes where a mapping is capped at 33554432. Both return null. Directory requests use backup semantics and attributes 0x41ed8010. 48 altered records rejected.

Both runs reproduce the earlier API order through the final failed USER32.dll load. Neither installed. LastError must be interpreted only on documented failure paths. Run python -B returns/verify.py and python -B vendor/verify.py.

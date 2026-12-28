# X36.10 · Native PE32 layout review

**Open.** These are developer boots on cloned installed disks. Neither original helper ran. No final ISO, application installation or Windows compatibility claim follows from these results.

## What changed

The MSI reviewer now uses the loader's structural checks before classifying a request for both write and execute access. A malformed directory is reported separately. The parser finishes checking the layout and clears the image on mixed-permission denial. The kernel still independently checks the file and rejects that access combination.

The first run surfaced an additional Thunderbird issue. The last section header ends at offset 608 in both files. With FileAlignment 512 the aligned end is 1024. The first nonempty raw section starts at 1024. Thunderbird declares 4096 header bytes. At 7380fe1a the parser distinguishes that first virtual page from the physical bytes to copy. It requires the complete aligned table, preserves the original virtual exclusion range, and never copies the raw section into header padding. It does not relax DLL admission or permit overlap with the actual table. See Microsoft's [PE format](https://learn.microsoft.com/en-us/windows/win32/debug/pe-format) for the header fields. The padding treatment is an Engacer compatibility decision.

## Independent observations

The [initial run](baseline/README.md) is diagnostic only. Its intended revision was c4b9ddf4, but a header was temporarily edited during compilation. The [clean retest](retest/README.md) used 7380fe1aefc89e6749ffc1c0ca5054818322eae2, developer build e2a5b7650cb884f839a542e6d407e89c. Review codes 13 and 50 indicate failure to accept the helper for execution.

| Original MSI | Initial review | Clean retest | Sections requesting both permissions | Mapped image size |
|---|---|---|---:|---:|
| Firefox | 50 | 50 | 2 of 3 | 286720 |
| Thunderbird | 13 | 50 | 2 of 3 | 405504 |

The clean retest compared each staged stream against the original and checked removal of the temporary file. No Run or installation confirmation action was available. No spontaneous 1117 was observed in the four trials. The initial reviewer rejected 11 changed records and the retest rejected 12. Replay with python -B baseline/verify.py and python -B retest/verify.py from this directory. Refer to each kit for source validation and guest reproduction.

## Host regression

Run from the source root. The layout test uses the two original Binary.WrappedExe streams in the order shown. It detected five intentionally changed implementations. The first run of x16_headers.py on the retest build encountered LNK1104 when reusing the test executable. The unchanged script passed on retry including all five altered variants. The attached x16_headers.log is the retry.

    python -B tests/m14/x36_native_layout.py FIREFOX_STREAM THUNDERBIRD_STREAM
    python -B tests/m14/x16_headers.py
    python -B tests/m14/x17_capture.py evidence/x17/qa/fixtures.json
    python -B tests/m14/x18_stage.py
    python -B tests/m14/x20_mapping.py
    python -B tests/m14/x31_host.py
    python -B tests/m14/x36_fixed_native.py

## Acceptance still missing

The native helper must actually execute with the isolation and page protections intact. Copying an installer is not execution. No X36.11 work or release is included here.

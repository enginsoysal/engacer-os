# Private PE32 header protections

Two processes on a single installed development guest exercise the private main-module header through dynamically resolved VirtualProtect. The i386 caller inspects MZ, changes a reserved DWORD at offset 0x38 to a challenge-derived value, and verifies the value after restoring read-only protection. The field begins at zero again in process two. The immutable installed PE hash is checked independently in the stopped V6 snapshots.

The caller requests RX, RWX and two spans outside the header, then attempts to use the read-only header itself and address 1 as old-protection outputs. The next valid transition must see read-only protection. After restoration the header must again be rejected as an output. These tests check refusal to grant execution through this API. They do not execute header bytes or cover x64.

Run python -B verify.py for replay against V6 snapshots, CPU entry samples and negative controls. Rebuild with fixtures.py and rebuild.py for hdr32 using Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../head36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.

# X36.11 · Loaded modules in private temporary folders

Development ESP bf4ef688b6148d1a8151c3f8a31f1fc1c15c0a589f3e01181de89df73d23112c, 703aaa80f3c151a594904e49abb80b4192332474. No ISO acceptance.

The loader retains a native path under the product and principal. A shared conversion now recovers a Windows Temp path only for that product and user. This changes neither access grants nor reference counts. Other virtual directories and general path canonicalization are outside this test.

[Module tests](modules) use a compiled DLL copied into a private directory by the guest. The verifier checks computed outputs, both filename encodings, wrong paths, other users, borrowed handles, single release, installed and private bytes and second-process cleanup. [Processor](regression) and [identifier](guid) regressions are separate guests. [Static inventory](frontier.log) is only a direct import check.

From the source root run python tests/m14/x36_modtemp.py and python tests/m14/x36_modname.py for the host checks in [host.log](host.log).

[Supplier observations](vendor) show one initial miss, one actual load and six successful full-path lookups at 0x50000000 per measured first child. Each of four children now has one map and one explicit unmap. All still exit 2. A verifier that expected the former absence of an unmap and a fixed temp suffix had to change. The verifier now checks the lifecycle and distinct actual directories. The cleanup sample count also had to reflect that only the second process performs deletion. Both changes were checked against the original observations.

Eight independent boots. 598 report mutations per ABI and two missing cleanup samples rejected. No storage error 1117 observed.

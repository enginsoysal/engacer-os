# X36.11 startup information on PE32 and PE32+

Two separately compiled freestanding callers resolve GetStartupInfoA and GetStartupInfoW, then reject a missing name. Each MSI is installed on its own clean installed-disk clone. Two parent processes per guest write distinct reports. Run python verify.py from this directory. The CPU trace can repeat identical entry addresses. Process IDs, exits and the two files establish separate parent runs.

Each parent verifies its default input, output and error handles. It starts one same-width and one cross-width helper with three different inheritable pipe ends and STARTF_USESTDHANDLES. Each helper reports the complete A and W structures with nonzero guard bytes around both, plus GetStdHandle results. The A input is used to read a randomized challenge. A transformed response and the startup fields are sent through the W output. A different transformation is sent through the A error handle. The verifier checks layout, field values, guard bytes, matching inherited token values, exact data on both return pipes, process status and exit codes. CPU samples confirm both execution modes. This tests the default and redirected console profile, not every startup option.

Run summarize.py ../dev36 --save after a new local trial to prepare filtered CPU records. Full register state stays local. These are development ESP tests without a new ISO.

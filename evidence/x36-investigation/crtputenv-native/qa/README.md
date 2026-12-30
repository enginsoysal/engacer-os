# Environment update and snapshot tests

A synthetic AMD64 package in QEMU creates an initial Win32 value, initializes the two CRT environment snapshots and then calls _putenv. It checks values containing an equals sign and a Unicode character, deletion by an empty value, fresh insertion, a longer sibling name, four invalid inputs and null input to _wgetenv. It performs another 80 seeded updates. The caller changes its input immediately after each update to check that the runtime retained its own value.

The four read paths are getenv, _wgetenv, GetEnvironmentVariableA and GetEnvironmentVariableW. The caller checks both initial snapshots after replacements, removals and invalid updates. The narrow API uses the guest UTF-8 convention. These tests do not claim parity with all other code pages.

Run python -B verify.py for replay. It requires the synthetic package identity, static imports, machine entry, disk evidence and 131 rejected changes including a simulated storage error 1117.

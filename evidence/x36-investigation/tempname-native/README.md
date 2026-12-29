# X36.11 · Temporary files and full paths

Source 9e5280703091adffa6fa099c56621b5181d5f215, development ESP 8326c9da1a0b1182a288e962fd3ebac9846058eed8797eff5a938d57ed80dc55. Full paths use the existing resolver. The runtimes share temporary name formatting. Automatic allocation opens with CREATE_NEW, retries name collisions and closes the file. A caller-supplied nonzero ID only requests the name.

[Independent guest and disk observations](temporary) cover two processes per ABI. For each, the host inspected V6 for two empty files under the product and principal, a 128-byte challenge in the first with the second still empty, deletion and no shared copy. Omitting disk observations failed verification. The tests rejected 3084 modified reports. The legacy 260-unit name buffer remains specific to this API. These tests do not establish crash recovery or unlimited paths.

[String regression](regression) and [original helpers](vendor) use the same OS. All four isolated setup requests stopped before entry at KERNEL32.dll!GetDiskFreeSpaceW. Each helper lacks ten of 165 static bindings. No ISO or complete installation. Run python -B verify.py in each accepted kit.

Six independent QEMU boots, 3944 altered reports rejected, no indication of storage error 1117.

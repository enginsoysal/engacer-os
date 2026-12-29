# X36.11 · Existing profile ancestors and real plug-in loading

Source 8752f9905dc30c3561dc1016c93273d9a6d06637, development ESP SHA-256 99e3b4b50a6aeceb4214059c0ec1b8b75bf394a70803cf518322c3761b831c17.

[Independent x86 and AMD64 probes](paths) query existing directories, including mixed case. Both C:\Users and the current user root return ERROR_ALREADY_EXISTS on creation and report the directory bit. Removal remains denied. An independently seeded file under a different profile remains inaccessible and unchanged. Creating and removing a new subdirectory and temporary content works within the permitted profile. The initial counter expected two DeleteFileW calls for single-process cleanup. The corrected instrument documents that one call, preserves the earlier version and rejects 636 report mutations. [Language and user regression](regression). [Host path policy](x29.log) detected all 20 mutations.

[Original isolated helpers](vendor) reach the actual PE32 entries, then map and unmap the private System.dll nine times per child, 36 pairs overall. Mapping is only an intermediate loader step. Follow-up return measurements found error 126 and no usable handle. The two vendor observation sets now retain SHA-256 and length instead of embedded plug-in bytes. No missing [static imports](frontier.log). Both suppliers still exit with code 2. Compare the earlier [plug-in initialization failure](../uiprof-native/diagnosis) on the preceding build. No end-to-end installation or release ISO is claimed.

[Original Firefox MSI observation](msi-before) is an additional project-lead measurement on the preceding build. This measures the separate outer installer by opening it in Files. A time limit interrupted extraction. A successful write proves neither child execution nor a complete installation.

Run python -B verify.py per accepted kit and python -B frontier.py here. Run python -B tests/m14/x29_host.py at repository root.

[Additional diagnosis](diagnosis) covers two more independent QEMU boots, 404 QMP frame observations and two message structures. Thunderbird requests Windows 10 x64 or newer. The observed Firefox text was empty. These measurements do not establish that both stop for the same reason.

Eight independent boots plus one separate project-lead observation on the earlier build. No storage error 1117 observed.


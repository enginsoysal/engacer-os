# Isolated AMD64 start with the original library list
Run python -B verify.py for replay. To independently recheck the original package, use python -B prepare.py <original-msi> <7z>. The stopped guest fixture has 35 original PE files plus dependentlibs.list. The pre-boot catalogue is checked against the earlier control with only developer runtime files and the one extra original list file allowed to differ.

This boot reached nss3.dll and Engacer's wsock32.dll. The first unresolved import recorded was __stdio_common_vsscanf. Diagnostics stopped after 24 unresolved imports. The 80 separate unavailable-on-call entries do not establish which providers would have been invoked. Exit status 1 rejects this launch. This is not an installation or browser success claim.

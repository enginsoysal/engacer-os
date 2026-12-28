# Private DLL search policy

Each architecture installs a two-component MSI with peer.dll beside the probe and marker.dll under plugins. The observer checks actual DLL locations and digests before execution. Both expose the same callable symbol with different transformations over a random host challenge. Each successful load calls the export and unloads the module before the next basename lookup.

The probe obtains the application path via GetModuleFileNameW. It tests default behavior and the selected plugin directory, user-only, an invalid request preserving user-only, application-only, system-only, all, empty directory, re-addition, NULL and user-only again. Another process must start with the defaults. This only tests the specified private app search paths.

Run python -B verify.py for replay against V6 snapshots, CPU entry samples and negative controls. Rebuild with fixtures.py and rebuild.py for dld32 and dld64 using Windows Python 3.12 with msilib and the repository build dependencies. watch.py expects ../dld36build.log, ../dev36, the donor snapshot and repository tools. There is no ISO. The donor disk and full CPU logs are excluded.

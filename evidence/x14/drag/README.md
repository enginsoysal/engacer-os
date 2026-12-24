# X14C | Drag a file out of 7-Zip and cancel a matching drag

This runner uses the stock 7-Zip 26.06 x64 MSI in third_party/7zip. On a stopped copy of the clean installation it stages that MSI, a ZIP archive and a separate plain input. Every guest boot is from disk without ISO media. The tests use QEMU pointer and keyboard events. They read window records, pointer capture, process output and guest logs to observe behavior. The host checks both V6 metadata banks after QEMU stops, validates the selected catalog and CRCs, then compares user files by name and SHA-256 and the desktop copy byte for byte. The ZIP reference is Python's zipfile reader. No destination is prefilled.

## Verify the saved observations

Run python -B verify.py from this directory. The checker requires a matching drop and Escape pair. It rejects modified copies of evidence in memory, including corrupt bytes and a lost cancellation. The storage detector is checked with synthetic positive markers. Offline checking shows internal consistency, not live execution.

## Repeat the guest test

Use the tested source checkout, build tools, Python 3.12 and QEMU prerequisites in the release procedure. Copy this directory to a writable test directory outside the clean checkout. Use the same disk installed from the pinned ISO with its matching build manifest, map and ELF files. Run these commands from the source checkout. Use new output directory names. Never run with -O.

    python -B C:/temp/drag/run.py C:/temp/base fresh C:/temp/drag/install
    python -B C:/temp/drag/trial.py C:/temp/base fresh zip-drop archive drop
    python -B C:/temp/drag/trial.py C:/temp/base fresh zip-cancel archive cancel
    python -B C:/temp/drag/trial.py C:/temp/base fresh file-drop plain drop
    python -B C:/temp/drag/trial.py C:/temp/base fresh file-cancel plain cancel

For newly randomized data omit C:/temp/drag/install. Compare the newly recorded pin in fresh/source.json to the release. From C:/temp/drag check new observations with:

    python -B -c "from verify import *; print(inspect(w/'fresh',[w/n for n in ('zip-drop','zip-cancel','file-drop','file-cancel')]))"

## Interpretation

The drop and cancel runs use separate clones of the same installed disk. The app opens Documents. For the archive case it opens the ZIP and drags the sole member. The pointer travels from the real list row to an empty desktop position at 1210,680 on a 1280×800 desktop. The cancel case sends Escape while the primary button is held. The list must already have released capture before the mouse button is released. After release the runner exercises 7-Zip again by navigating from the archive to Documents or opening the ZIP from Documents. Screenshots, title changes, capture values and serial logs distinguish usable navigation from a process that died after copying. Copying is successful only when the file is exact and the process continues. The runner stops the live VM after observing navigation. It does not test a graceful shutdown.

The comparison covers user files. Internal 7-Zip registry and temporary directory metadata can change during normal application use. The original source, the desktop and any other user paths must remain unchanged except for the expected new desktop file on a successful drop. The isolated test volume contains no personal documents. QEMU argument files replace test paths with TEST_DIRECTORY.

The tested destination is the desktop. Folders, multiple selection, overwrite, files above 64 MiB, drag into 7-Zip and arbitrary applications are outside this run. The optional lookup for GetActiveProcessorCount may report an unavailable provider export during archive opening.

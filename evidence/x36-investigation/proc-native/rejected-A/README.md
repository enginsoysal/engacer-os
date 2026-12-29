# REJECTED. AMD64 rejects WM_APP + 41 on the restored control.

verify.py must fail on guest health. Run rejected.py to check both observed failures, the callback trace and the initial forwarded progress images. Both AMD64 processes follow the first-run input branch because the application exits before writing report.bin.

# Independent window procedure tests

Two processes per installed guest install a window procedure from the application's own executable on a real progress control. The caller tests pointer-width userdata, style, a UTF-16 title, null callbacks, a private message with high argument bits and an independently calculated return value. It forwards progress writes and reads through the original procedure, then restores that procedure. Further messages must leave the application's private counters unchanged. Tests after destruction use the former window handle.

The QEMU CPU filter includes the PE entry and the exported callback obtained independently from the guest binary headers. The verifier requires user mode execution at both addresses and verifies exact progress widths from QMP screen captures before and after restoring the old procedure. It also checks the relevant i386 control entries. Replay verify.py with Python and Pillow. Use ENGACER_QA_BASE for the installed guest base when repeating developer boots. The clipboard regression and supplier import boundary have separate kits.


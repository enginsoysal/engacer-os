# Independent message box tests

Each disposable developer guest launches a Windows test process twice. The caller passes a size-checked MSGBOXPARAMSW, tests invalid descriptors and types, then waits for three actual user choices. The first and last calls are indirect Yes/No, the middle call direct OK/Cancel.

The host locates the active dialog from the guest window table. It captures the actual QMP framebuffer and waits for visible content before sending Enter, Escape, Enter. The expected responses are No (7), Cancel (2), Yes (6). The caller sleeps between dialogs so the host can record disappearance. The first pair shares a caption. The second pair shares body text. The check compares both regions independently, verifies the seeded caption against the live window structure and rejects replayed frames and an altered key. The body check compares pixels and does not perform OCR.

Use Python and Pillow to run verify.py without optimization. Rebuilding the developer tests uses ENGACER_QA_BASE for the installed guest base. The companion supplier trials report their own import boundary.

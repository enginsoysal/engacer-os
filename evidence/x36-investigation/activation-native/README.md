# X36.11 · In-process ShellLink activation

Source a5f95cdbfccfead7aba07344a56d731716e045be, development ESP ed4393e8f2810695cc3fe5af761fc4c4. Four independent QEMU boots, no observed 1117. No ISO.

[Object calls](objects/README.md) include pre-initialization and post-cleanup failures, wrong interface, reference accounting, IUnknown identity, independent objects and reads of actual target bytes after GetPath. Four guest processes on two architectures created and released 40 additional instances apiece. 932 mutations and two wrong topologies rejected. The x86 scope is selected in-memory ShellLink methods. No persistence, general COM server or shortcut launch claim.

[Original children](vendor/README.md) both stop twice at IIDFromString before entry. Run python -B verify.py in each evidence directory for offline replay.

# Failed volume fixture link
Before QEMU, tests/m14/fixture1.py failed to link the isolated host fixture. No guest or I/O health claim for this attempt. Run python -B rejected.py for the recorded failure. To reproduce at the recorded commit, run fixture1.library() in the normal test environment. The proposed guest test PE was already built and is identified by fixtures.json.

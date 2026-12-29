# REJECTED. AMD64 client pixels absent on the first two transitions.

verify.py must fail on the original acceptance criteria. Run rejected.py to reproduce both failures, verify the frame hashes, and check the remaining observations.

# Independent child-control probes

Two processes per installed guest each create two parent windows with the same pair of seeded numeric control IDs. One parent is visible. Each contains a STATIC control and a BS_AUTOCHECKBOX child. Readback tests cover the original text, a seeded UTF-16 replacement, truncation, an unchanged sibling, missing IDs, invalid check states and destroyed child handles. The second parent must survive teardown of the first.

The QMP frame sequence must change only in the label rectangle, then the checkbox indicator rectangle. Clearing with SendDlgItemMessageW must restore the previous client pixels exactly. A stale frame substituted at each transition must fail. A frame taken after exit checks disappearance. The screen test inspects changed regions. UTF-16 content is checked separately from guest bytes.

Run verify.py without optimization using Python and Pillow. These are development disk observations. Rebuilding the developer tests uses ENGACER_QA_BASE for the installed guest base. Dialog regression and original helper import boundaries use separate evidence kits.


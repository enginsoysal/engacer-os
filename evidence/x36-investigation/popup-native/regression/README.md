# Independent menu tree probes

Two processes per installed guest each create two menu trees. A three-level tree and a two-level tree contain the same seeded command ID. The caller changes item state via a nested command ID and reads the old state via position, then tests the reverse direction. Both trees must maintain separate state. The caller also checks each count and ID, missing commands, missing positions, direct and indirect cycles, recursive destruction, stale handles and a new menu after destruction.

The check requires x86 user mode entries for each tested function plus process entry and x64 process entry. It checks guest reports and process exits independently. This group covers menu data and lifetime only. No popup interaction is claimed. Run verify.py with Python without optimization. Rebuilding the developer tests uses ENGACER_QA_BASE for the installed guest base. Separate kits cover display metrics and the supplier import boundary.

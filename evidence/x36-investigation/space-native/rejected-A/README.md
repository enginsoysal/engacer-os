# Volume occupancy and cleanup

QEMU boots a separate V6 clone for each architecture. Each probe process observes the root C drive and the default drive twice in each of three phases: baseline, a newly written file of 8,193 or more bytes, and after deletion. The second launch writes a longer file. Invalid drive and non-directory calls use distinct output canaries.

The host pauses guest execution for consistent disk sampling, verifies GPT partition limits and CRCs of the V6 metadata banks, then selects the most recent valid bank. The replay derives total 4,096-byte allocation units from measured partition sectors excluding 1,696 V6 metadata/reserved units. Occupied space is independently computed by rounding up every file, including the challenge-driven payload. The verifier requires repeated samples of each stable generation, the same other files and digests, exact payload size and digest, and restoration of volume occupancy. It also checks the guest-reported eight sectors per unit and 512-byte sectors against this V6 disk layout.

Replay with python -B verify.py. Negative checks include omitted samples, unrelated content changes, incorrect allocation size, jointly altered guest counts, reversed history, per-field report changes and false CPU topology. This is a development boot, not an ISO acceptance test.
Rejected payload-only accounting. Run python -B rejected.py. The replay expected only payload allocation. Additional metadata is captured in a separate repeat using the same PEs.

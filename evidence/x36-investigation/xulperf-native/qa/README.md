# AMD64 live performance counters
Replay with python -B verify.py. Compare six samples with global memory status, touching 1024 separate pages, creating two events and a suspended child before collecting a final sample after cleanup. The guest has no standby file cache or paged kernel. Negative tests alter call results, guards, counters and guest provenance.

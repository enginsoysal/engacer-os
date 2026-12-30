# Thread-local C locale state

An AMD64 synthetic MSI launches a native program in a QEMU development guest. The caller switches its main thread to private locale mode and starts a worker. That worker starts in shared mode, enables a distinct private instance and waits while the parent returns to shared mode. The worker checks its retained local mode and data pointers before returning to shared storage, then leaves private mode enabled on termination. A subsequent thread is required to start in shared mode. This checks fresh state without claiming that the allocator reused a specific slot.

Each thread checks the C locale name, numeric punctuation and character classifications, including all 257 elements against the initial table. The test verifies both the returned previous mode and queried current mode. Mode 3 and unsupported special startup mode -1 must fail with EINVAL without changing private mode. No other locale is claimed.

Run python -B verify.py for replay. It requires the synthetic package identity, static imports, guest CPU and disk evidence and 67 detected changes to recorded state, including missing runtime metadata, missing CPU data and an injected 1117 storage error.

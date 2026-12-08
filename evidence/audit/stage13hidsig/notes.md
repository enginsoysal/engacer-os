The user-mode executable is the unchanged stage13hidbus caller.
The fixture is the same binary as in the failed stage13hidrec run.
On that image the callback reached completion and event signaling
returned -87. The kernel rejected synchronization calls held at
simulated DISPATCH_LEVEL. The new image permits an owned event to be
signaled at that level without allowing a wait. The same driver now
passes both the deferred D3 and inline D0 followed by native readback.

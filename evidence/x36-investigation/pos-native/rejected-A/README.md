# REJECTED. AMD64 stale progress pixels after resize

Run python -B verify.py for the original failure. Run python -B rejected.py to observe both AMD64 failures while retaining the other checks. Expected right and bottom exclusive coordinates were (809,510) and (729,516). Observed (901,512) and (796,518), also after hide/show. Both i386 cases passed. This is diagnostic evidence only.

# Independent SetWindowPos and ShowWindow probes

Each ABI runs a fresh caller twice against a real visible top-level msctls_progress32. Inputs are derived from the archived challenge. It records visibility, outer and client bounds and the retained progress value before and after new bounds, move-only, size-only, combined no-op flags, hide and show. It checks previous visibility, rejected sizes -1 and 16385, an unsupported flag bit, stale handles and an unavailable procedure. Only the initial frame uses UpdateWindow on AMD64. No redraw is requested by the caller after movement, resizing or revealing.

QMP samples the framebuffer while each step is held for 4.5 guest seconds except the no-op, which is checked via readback. The independent measurement identifies the solid progress fill across a fixed screen area and requires exact bounds consistent with a 1px frame, a client origin at (x+1,y+40) and a 2px control border. The ordered observations must include full disappearance and restoration. Negative controls perturb each distinct measured width by one pixel and suppress the hidden observation. Additional checks include execution at CPL3, report mutations, processor topology and storage failure markers. These tests cover this specific window configuration and flag set.

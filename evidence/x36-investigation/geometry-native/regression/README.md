# Small-window geometry regression

Use python -B verify.py with Pillow. The caller, challenge and original MSI inputs are unchanged from the earlier small-window test. The client now excludes two horizontal border pixels, the 40-pixel title area and the one-pixel bottom border. The independent measurement was fixed before launch: a 400 by 48 window contains a 398 by 7 client and a 394 by 3 fill area. The four expected widths are 94, 299, 315, 90 pixels at positions 24, 76, 80 and 23 percent. All pixels within the colored rectangle and all four immediately adjacent edges are checked. Stale pixels after cleanup are a failure. The former 396 by 5 client-fill results remain separate for historical comparison.

The previous probe monitors six control entry points on x86, plus the caller on each platform. Two Windows processes run per installed development boot. No release ISO is covered.

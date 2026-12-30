# X36.11 — first observed XUL mapping

Development build 27db4fd843e8ed486531c2d07d90c648de39d3d0, boot dd04c52830469cf0f0ece15b90e775ac. Run python -B isolated/verify.py. This isolated diagnostic launch uses the original browser, 34 PE libraries and dependentlibs.list. It maps xul.dll (181129216 image bytes), reports 200 on-call warnings across the run and reaches the diagnostic cutoff at 24 missing imports. Exit 1. This is a lower bound. No browser window or installation is certified.

Run python -B regression/verify.py for the separate 67-case C-locale narrow input regression on the same development build. No 1117 observed. File stream and abort checks are separate and were rejected on this build.

The user-mode caller is the unchanged stage13hidbus fixture caller
(cbe208f6b91bb59b0c39470f8d971f1d7b0b2f7322c00a29d517cad47eec756e).
The first attempt failed to close a prior desktop window before the
driver ran. The same test on a fresh clone of the same installed image
then exited with status zero.

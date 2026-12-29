# Embedded PE resources and rendered pixels

The independently built x86 and AMD64 probes embed an RT_BITMAP 172 and RT_GROUP_ICON 349 pointing to an RT_ICON. fixtures.py constructs asymmetric 32-bpp bottom-up DIBs from challenge.bin and uses llvm-rc. The icon uses zero alpha and a 1-bit AND mask. The bitmap uses an explicit non-gray mask key. Headers and rebuild logs identify each image. No external image files are passed to the guest.

The same challenge is used to predict each QMP pixel directly in screen coordinates. The bitmap is drawn from an image list after deleting its source. A native 16x16 icon is drawn at 16x16 and 32x32. A second 32x32 icon is scaled while loading and drawn at its intrinsic size after destroying the original. Each rectangle includes a one-pixel guard. A rejected stale icon draw must leave its region unchanged. The second launch shifts the pattern by 53 rows. Run python -B verify.py for replay. No general PNG, animated icon, or supplier installation claim.

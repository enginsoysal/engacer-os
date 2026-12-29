# Independent Windows text probes

Two small Windows applications import COMCTL32 ordinal 17 and dynamically resolve USER32 and GDI32 exports. They run twice in QEMU from disposable copies of an installed development disk. The observations identify the source, runtime binaries and guest disk. These tests cover the development build.

Each run uses a seeded foreground, background and two digits. It paints one transparent and one opaque UTF-16 line with a literal ampersand and an acute accent. The second launch changes the first character. The probe compares calculated bounds with measured extents, checks state transitions, and rejects invalid parameters and released handles. QMP captures must show the blank background before the text. The independent pixel check compares the centered drawing to TextOutW, the clipped drawing to an exact crop of it, and an accented line to an unaccented control. It checks every remaining client pixel.

Run verify.py and negative.py with Python and Pillow from the evidence directory. The latter alters pixels in three places per observation. This exercises the default font in single-line mode only.

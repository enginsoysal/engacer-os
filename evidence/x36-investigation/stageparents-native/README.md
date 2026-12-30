# X36.11 — existing directory identity during setup

Source 1d8d775dc41092d4f40e10656de8c77ba1335e46. Diagnostic development ESP 0cb9cbd01f7a166b7dbc9556944bdf0d2fefbc2e28c9042ef81327979c2a3fe1, build 025749fb88858d5cd28e6b476c86973f. Same recipe as ../diagchild-native/msi/diagchild36.py. No ISO.

Independent QEMU reviewer, ten boots. See regression and setupD for the four accepted x86/x64 measurements. Ordinary profile tests rejected 636 altered reports. The setup probe writes a fresh challenge to private Temp, reads it back and exits with a checksum. The expected failed job with code 0x388832b2 is a test of those bytes only. The live V6 samples include the empty creation and the subsequent 128-byte content on both architectures. Existing parent directories remained present and protected files unchanged. No observed 1117.

Run verify.py in each accepted kit. Run rejected.py in each rejected kit. Six earlier boots are retained. The Files interaction only selected the executable, the next pair assumed all failed removals returned 5, and the first sampler missed the completed write. The last two pairs used identical guest programs. Missing private projections can report 3. The V6 checks independently require the original data to survive.

The two vendor import lists are reused static inputs. This test does not certify third-party installation.

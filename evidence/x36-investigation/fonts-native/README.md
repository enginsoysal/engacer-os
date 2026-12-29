# X36.11 · Font selection and text rendering

Source 401df8f35f1a811fed55e4699ac00e1fbe8568ea, development ESP c6d789c19088ac97f7cfb0295c14cabbf80bb617f682dde8e50914ba8a04de87. A shared LOGFONTW mapping selects a native strike. Selection and reference counts are tracked per drawing context. The tests cover the native font family and available strikes, not arbitrary font files, rotated or italic text or general GDI object selection.

[Rejected layout](rejected-A) allocated 34 pixels for a 35-pixel line. Run rejected.py to reproduce. [Independent tests](fonts) used separated cells on the same OS, swapped selections in two DCs, restored stock fonts and verified the text and measured bounds. The initial negative control used an outdated coordinate (initial-controls.py). The corrected control requires a real pixel change. Both ABIs measured heights of 18, 35 and 20 pixels, with widths 85/165/96 and 83/162/94 for the two inputs. The font tests rejected 444 report and 28 pixel mutations.

[Resource image regression](regression) and [original helpers](vendor) were tested separately. Both helpers stop at KERNEL32.dll!lstrcpyA on both launches. Missing static imports per helper: 16 of 165. Run python -B verify.py inside each accepted kit. Neither application was installed. No release ISO.

Six accepted boots and two rejected measurement boots. No indication of storage error 1117.

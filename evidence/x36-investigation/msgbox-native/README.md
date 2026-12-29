# X36.11 · Modal window choices

Developer build 770f546fa54f15930a1ee16c104a776282dd4772. See layout.log for the linked kernel. Trimmed ESP SHA-256 fbef6bad225a286acccdfb1b3a7946041b40ed16db1d55d794e7a114570c089a.

[Independent dialog probes](dialogs) exercise MessageBoxIndirectW and MessageBoxW in two processes per architecture. QMP captures text, captions and dismissal. Enter, Escape and Enter produced No (7), Cancel (2) and Yes (6) with different default buttons. Replay and key mutations must fail. [Formatting regression](regression). The backgrounds and text margins differ. The keyboard test does not establish mouse operation, arbitrary text wrapping, language, callbacks, icons or resource lookup.

[Original setup executables](vendor) stop before entry at USER32.dll!GetDlgItemTextW. Run python frontier.py to reproduce the static count (57 absent of 165 per helper). A binding does not prove execution. No successful installation or final ISO.

Six guest boots. No storage error 1117 observed. Independent checks rejected altered reports, topology, images and keys.

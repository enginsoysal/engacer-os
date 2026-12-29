# X36.11 · Visible system cursors

Developer source 030f10e37352ff07e1263c61f9384287f320dc20. Trimmed ESP SHA-256 85b1f9bfccae48e7114cd11ed30d2c66b3b82c83a4b475c470b935e3c502a43b. See layout.log for kernel identity.

[Independent cursor probes](shapes) call LoadCursorW and SetCursor on i386 and AMD64. Images from QMP show an arrow, text cursor, four resize shapes, hiding and restoration. One process moves the pointer during changes. A second leaves it stationary after placement. Geometry and pixel checks rejected 28 altered observations. Invalid handles and unavailable resources are checked separately. Support here is limited to these six stock forms. This does not prove loading arbitrary cursor resources. [Procedure regression](regression).

[Original helpers](vendor) were started separately and still stop before entry at USER32.dll!SetWindowPos. Run python frontier.py for 32 absent static bindings of 165. No completed installation or release ISO.

No storage error 1117 observed in six boots. Including regressions the verifier rejected 600 altered reports, 36 image mutations and six changed CPU topologies.

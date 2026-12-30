# AMD64 file ownership and wide output
Run python -B verify.py for replay. Use python -B oracle.py on Windows to repeat the UCRT C-locale formatting oracle. The guest transfers a CreateFileW handle to a CRT descriptor, writes through both views, and closes the descriptor. Subsequent writes and closure on the original handle and duplicate descriptor close must fail. Separate setbuf operations check the caller buffer, guard bytes, pointer motion, flush and an unbuffered append. The V6 catalogue is checked for both fixture outputs and UTF-16 binary file bytes. The formatting tests include secure buffer limits, guards, embedded nulls and options 0, 1, 2 and 4.

## Rejected build
The strict verifier fails. Run python -B rejected.py for independent reproduction. Windows returned different counts or errno in six short buffer cases for the secure wide-string function with options 1 and 2, and four of these also had different buffer contents. The guest returned -1 and errno 34 for all six.
The first rejection replay accepted a changed buffer already known to differ from Windows. The final replay compares every failed buffer exactly in each mutation check.

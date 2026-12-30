# X36.11 — installer retest after the first 27 AMD64 contract imports

Source f82e7e99038c4aca87a39e47084327338891e113. Development ESP fa50806ef19cd00f0ed4f208b0569f65a45eafa40b8a61946d44c4d7c2c24e16. Disposable enlarged 4 GiB test volume as in shelloutput-native. No release ISO.
Run python -B msi/verify.py and python -B cold/verify.py. The comparison baseline msi/prior.json is the unmodified shelloutput-native/msi/observation.json. No supplier binaries included.

All 76 extracted files and 75 provisional product files matched the reference by length and digest across samples. This is not a simultaneous or durable snapshot. Both AMD64 child processes failed with code 1 despite the wrapper returning zero. The job correctly failed. Neither the 27 old missing-import messages nor error 1117 recurred. The two diagnostics each stopped after 24 distinct entries. These 24 entries are imports of MSVCP140.dll. The actual count may be higher. Fifteen other symbols were marked unavailable on call. That is a refusal, not implementation. The last mapped module alone cannot identify the importer. The log does not prove execution of the browser entry point.

Independent cold boot: no application or recovery entry, no intact extracted binaries. Ninety-three file metadata records and one install generation remain, totalling 51344 bytes. This is not proof of complete rollback or successful reinstall.

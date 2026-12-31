# X36.11 — current process working set

Independent AMD64 QEMU development boot a5081639cd493ef164650a9e930ed4ab on c4df35b73c57b460814c1334a861f22cea6f5315. K32QueryWorkingSet reported 500 entries, 500 after protection change and 497 after releasing three pages. The test samples four specific pages, the protection of each, unchanged 12,288 bytes, the retained allocation, short length and invalid handle. Only the current AMD64 address space is supported. No remote process or cross-process sharing claim.

Run python -B qa/verify.py. 515 mutations rejected. No marker for 1117.

Reference: [QueryWorkingSet](https://learn.microsoft.com/en-us/windows/win32/api/psapi/nf-psapi-queryworkingset) and [PSAPI_WORKING_SET_BLOCK](https://learn.microsoft.com/en-us/windows/win32/api/psapi/ns-psapi-psapi_working_set_block).

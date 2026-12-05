# Engacer OS anti-Potemkin audit

Project progress and audit progress are independent. The M14 roadmap records
10 of its 17 stages as complete (59%, rounded). This counts stage statuses
documented in the roadmap. The audit verifies the underlying claims separately.

## Audit coverage

An area counts as verified when its claim inventory, representative positive
and negative checks, and responses to confirmed findings are recorded.

| Area | State |
| --- | --- |
| Test validity and evidence provenance | In progress |
| Build, boot and artifact identity | Pending |
| Kernel scheduling, paging and isolation | Pending |
| Storage, installation and recovery | Pending |
| Windows loader, API behavior and original applications | Pending |
| Native desktop applications and visible state | Pending |
| Devices, acceleration and virtual hardware | Pending |
| Distribution, release and documentation claims | Pending |

## Round 1 — Optimized tests and fault injection

The private-service test put the DLL removal and installer preview inside
Python assertions. Python optimization skipped both operations. Thirty
assertions in that suite were converted to unconditional checks so the
fixture operations and result gates remain active.

Initial text search flagged 35 Python test files with assertions containing
possible side effects. These are review candidates.

Verification in progress: run the installed two-AppId VirGL and private
service lifecycle suite under Python optimization. Audit coverage is still
0 of 8 areas verified end to end.

The follow-up syntax-tree inventory parsed 993 Python test files and found
11,039 remaining assertions. It flagged 118 assertions in 34 files based on
a shortlist of function names that may perform work. This narrower scan
includes multiline expressions. Each candidate still needs review. The
private-service scenario now checks the DLL is absent in the running guest
before repair and hashes the restored bytes against the original MSI payload.

The first optimized VM run reached the repair sequence and then timed out
waiting for an idle CPU while a GPU client was running. That run supplies
no passing end-to-end report. The observer now waits for consumed input
edges during active GPU work. An already-running VM still uses the
earlier observer, so its outcome will be recorded separately.

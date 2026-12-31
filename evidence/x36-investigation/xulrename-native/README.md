# X36.11 — native registry subtree rename

Independent AMD64 QEMU development boot fdffc3fb2f480030ad00218f8861c0fe from a2c187d37292d12a405e545be5deacd3bd1bd7ed. Rename by subkey and by handle kept nested data and live handles. A prefix sibling survived and the new names and values persisted across cold boot. Denied read-only access and rejected an existing target. The V6 record rewrite uses one catalog commit. Scope is flat app-owned HKCU records. Legacy directory-backed records, setup staging and machine hives are excluded. This does not claim a power-cut test.

Replay with python -B qa/verify.py. 516 mutations rejected. No marker for 1117.

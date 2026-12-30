# X36.11 — native package identity

Development boot 2a7c38bc3e7efc7a1f9c0309b5bde71a (29a0f8704b3e27afa5e7ce32c70d0284da26dc90). The regular profile returns no package identity for an MSI and rejects the signed MSIX with an untrusted test publisher.
Dedicated profile boot 38f87feb69d9efa618fcebd9c0083ff2 (commit c74906ff9344afe00db3b33eabd736270d0e0fcb) tested the same guest PE in that signed MSIX with an ephemeral pin only in that distro. Full package name and application user model ID matched independent Windows calculations. This covers the supported single desktop application manifest. Each replay rejected 515 mutations and observed no storage error 1117.

Run python -B msi/verify.py and python -B msix/verify.py.

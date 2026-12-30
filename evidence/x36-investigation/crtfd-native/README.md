# X36.11 — native descriptor writes and file modes

Independent AMD64 QEMU boot ab01e6945224980f4f7e66d7634b6fe3 on f07700d312dcee1b53d92f23db624f8d492f3080. Run python qa/verify.py. Four files were independently read from disk, including explicit mode overrides and text and binary defaults. 87 mutations rejected. No 1117 observed.

The mode implementation supports text and binary. The Windows wide-text default mode is not supported. The test does not establish hardware power-loss durability. No release image.

# X36.11 — native embedded PE version resources

Independent QEMU. A (b5edb4589606bbcf74e3b9e286d96bc1b52c3ba5, build f3a49aa8e5e2c5a0eee4993fc4647633) was rejected. See rejected-A/results/rejected.py for the failed x64 qualified System32 name and the incorrect expectation that x86 should report missing rather than denied for an out-of-scope Documents path. The earlier product-root policy in kernel/windows8/pe32_dll25.inc explicitly denies that path.

B (ee352e8ae50a59dafee89594021df8552d4d5f3c, build cdbba344e2319d6a69d9857a196e9b46, trimmed ESP ad034f5768e7e921a6722710b86e7f06e50c14b154c09e0c13ef73e480cb2110) resolves the exact system paths and rejects wrong paths. The two guests read real version fields and report malformed, absent and missing inputs. The measured neutral data match the Windows oracle. Required bytes are 344/340, Windows advertises 692/684. No padding added to force equality. 1020 altered reports and 526 regression mutations rejected. Both isolated supplier setups still exit 0xffffffff. No observed 1117 across the twelve boots.

Host results in v36results.json use tests/m14/version147_host.py with explicit paths for _7z.exe, the original setup.exe and version.dll because the previous Research cache is unavailable. The first run exposed rejection of a real fixed record with structure version zero. After accepting zero with a valid signature and length, 6577 checks passed on those three inputs. A separate cmd.exe comparison to the default Windows API failed. Run cmdversion36.py on Windows after the host test. The embedded string matches native Windows neutral output, the localized view differs. No external localized resource merging is claimed. No ISO.

The full MSI run uses build A and is measured separately.

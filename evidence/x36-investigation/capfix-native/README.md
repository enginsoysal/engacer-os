# X36.11 — undersized Windows version resource reads

Source 88c2062255dfd6210aec45f3db22612989c70e1f. Development ESP c8bb016a70ab444cb1edb534c17ab20d5848cb1144ef55b53bf8bce1f4eef6b2. The preceding contract-native failure remains recorded. The shared implementation now refuses to write a prefix shorter than the root value, including its UTF-16 key and alignment. The earlier tests incorrectly required success at a capacity of one byte.

Replay python -B amd64/verify.py and python -B i386/verify.py. See the architecture folders for test details and limitations. The AMD64 comparison covers the original 14 imported contracts. The i386 test checks error 122, untouched destination and surrounding bytes, and complete raw version data. No observed 1117. Two separate QEMU boots, no ISO.

Host: python tests/m14/version147_host.py with 7z.exe, extracted original Firefox setup.exe and Windows version.dll as positional paths, 6598 checks including malformed inputs. See host.json. These tests do not establish Windows parity for intermediate truncation, localized data or total buffer size. The native API still reports the raw resource size.

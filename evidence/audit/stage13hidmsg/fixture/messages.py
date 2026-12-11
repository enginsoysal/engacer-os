import struct
from pathlib import Path

messages = []
for text in ("Device accepted", "Queue ready"):
    payload = (text + "\0").encode("utf-16-le")
    payload += bytes((-len(payload)) % 4)
    messages.append(struct.pack("<HH", 4 + len(payload), 1) + payload)
Path(__file__).with_name("messages.bin").write_bytes(
    struct.pack("<IIII", 1, 0x7B19, 0x7B1A, 16) + b"".join(messages)
)

from pathlib import Path
import struct,secrets
w=Path(__file__).parent
(w/'id.h').write_text('#define DOC_ID L"TimeQA-'+secrets.token_hex(7)+'.bin"\n')
values=[130000000000000000+i*91000000000000+1+secrets.randbelow(9000000000000) for i in range(5)]
(w/'challenge.bin').write_bytes(struct.pack('<5Q',*values)+secrets.token_bytes(7336))


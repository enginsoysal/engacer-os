from pathlib import Path
import struct,hashlib,sys,json
w=Path(__file__).parent
image=Path(sys.argv[1]).read_bytes()
sha=lambda data:hashlib.sha256(data).hexdigest()
pe=struct.unpack_from('<I',image,60)[0]
assert image[:2]==b'MZ' and image[pe:pe+4]==b'PE\0\0'
sections=struct.unpack_from('<H',image,pe+6)[0]
first=pe+24+struct.unpack_from('<H',image,pe+20)[0]
table=[struct.unpack_from('<8s4I',image,first+i*40)for i in range(sections)]
[(name,sz,rva,size,off)]=[r for r in table if r[0].rstrip(b'\0')==b'.text']
code=image[off:off+sz]
assert len(code)==sz and size>=sz
result={'dll_sha256':sha(image),'section':'.text','rva':rva,'size':sz,'text_sha256':sha(code)}
if (w/'section.json').exists():assert json.loads((w/'section.json').read_text())==result
else:(w/'section.json').write_text(json.dumps(result,indent=2))
print(result)

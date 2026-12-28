from pathlib import Path
import tempfile,hashlib,sys,subprocess,msilib,json
w=Path(__file__).resolve().parent
import struct
if not __debug__:raise RuntimeError('No -O')
out={}
for short in ['firefox','thunderbird']:
 src=(Path(sys.argv[1])/(short+'.msi')).resolve()
 vendor=json.loads((w/(short+'-vendor.json')).read_bytes())
 blob=src.read_bytes()
 assert hashlib.sha256(blob).hexdigest()==vendor['sha256'] and hashlib.sha512(blob).hexdigest()==vendor['line'].split()[0]
 db=msilib.OpenDatabase(str(src),msilib.MSIDBOPEN_READONLY)
 def rows(query,n):
     v=db.OpenView(query)
     v.Execute(None)
     data=[]
     while (r:=v.Fetch()):
         data.append([r.GetString(i+1) for i in range(n)])
     v.Close()
     return data
 product,=rows("SELECT `Value` FROM `Property` WHERE `Property`='ProductCode'",1)
 name,kind,key,args=rows("SELECT `Action`,`Type`,`Source`,`Target` FROM `CustomAction` WHERE `Action`='RunInstallNoDir'",4)[0]
 seq,=rows("SELECT `Sequence` FROM `InstallExecuteSequence` WHERE `Action`='RunInstallNoDir'",1)
 assert key=='WrappedExe'
 with tempfile.TemporaryDirectory() as tmp:
     stream='Binary.'+key
     subprocess.run(['C:/Program Files/7-Zip/7z.exe','x','-y',src,stream,'-o'+tmp],stdout=subprocess.DEVNULL,check=True)
     b=(Path(tmp)/stream).read_bytes()
     pe=int.from_bytes(b[60:64],'little')
     assert b[pe:pe+6]==b'PE\0\0\x4c\x01'

 assert b[pe+24:pe+26]==b'\x0b\x01' and int(kind)==3074
 n=struct.unpack_from('<H',b,pe+6)[0]
 start=pe+24+struct.unpack_from('<H',b,pe+20)[0]
 size=struct.unpack_from('<I',b,pe+24+56)[0]
 sections=[]
 for i in range(n):
    sec,sz,rva,rawlen,offset,flags=struct.unpack_from('<8sIIII12xI',b,start+40*i)
    assert rawlen+offset<=len(b) and sz+rva<=size
    sections.append(dict(name=sec.rstrip(b'\0').decode(),size=sz,rva=hex(rva),rawOffset=offset,rawBytes=rawlen,flags=hex(flags),WX=(flags&0xa0000000)==0xa0000000))
 out['seal'+short]=dict(msi=vendor['sha256'],bytes=len(blob),filename=vendor['line'].split('/')[-1],product=product[0],name=name,kind=int(kind),key=key,sequence=int(seq[0]),streamBytes=len(b),stream=hashlib.sha256(b).hexdigest(),machine='i386',image=size,base=struct.unpack_from('<I',b,pe+52)[0],entry=struct.unpack_from('<I',b,pe+40)[0],headers=struct.unpack_from('<I',b,pe+24+60)[0],tableEnd=start+40*n,sections=sections)
 print(short,sections,size)
if '--save' in sys.argv:(w/'reference.json').write_text(json.dumps(out,indent=2)+'\n')
else:assert json.loads((w/'reference.json').read_bytes())==out


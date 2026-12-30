from pathlib import Path
import sys,subprocess,hashlib,zipfile,os,json
w=Path(__file__).parent
repo=Path.cwd()
sys.path.insert(0,str(repo/'tests/m14'))
from appx_sign1412_fixture import sign
from cryptography.hazmat.primitives import hashes
sdk=sorted((Path(os.environ['ProgramFiles(x86)'])/'Windows Kits/10/bin').glob('*/x64/makeappx.exe'))[-1]
source=w/'pkg'
source.mkdir(exist_ok=False)
seven='C:/Program Files/7-Zip/7z.exe'
subprocess.run([seven,'x','-o'+str(w/'dump'),str(w/'vri64/inputs/vriqa.msi')],stdout=subprocess.DEVNULL,check=True)
subprocess.run([seven,'x','-o'+str(w/'dump'),str(w/'dump/PayloadCab')],stdout=subprocess.DEVNULL,check=True)
raw=(w/'dump/Payload0').read_bytes()
sha=lambda b:hashlib.sha256(b).hexdigest()
assert sha(raw)==json.loads((w/'vri64/fixtures.json').read_text())['vriqa']['files']['vriqa.exe']
(source/'vriqa.exe').write_bytes(raw)
sample=zipfile.ZipFile(repo/'tests/m14/fixtures/msix-layout-base.msix').read('AppxManifest.xml').decode()
manifest=sample.replace('Engacer.PrivateDesktop','Engacer.IndependentProbe').replace('Probe.exe','vriqa.exe').replace('Id="Main"','Id="Desk42"').replace('Version="1.0.0.0"','Version="3.5.17.91"')
(source/'AppxManifest.xml').write_text(manifest,encoding='utf-8')
pkg=w/'vriqa.msix'
subprocess.run([sdk,'pack','/nv','/d',source,'/p',pkg],check=True,stdout=subprocess.DEVNULL)
cert=sign(sdk.with_name('signtool.exe'),pkg,valid_days=30)
print('public pin',cert.fingerprint(hashes.SHA256()).hex())
print('msix',sha(pkg.read_bytes()))
print(manifest[85:255],manifest[485:612])
a='0123456789abcdefghjkmnpqrstvwxyz'
v=int.from_bytes(hashlib.sha256('CN=Engacer'.encode('utf-16le')).digest()[:8],'big')<<1
pub=''.join(a[(v>>(5*(12-j)))&31] for j in range(13))
print(pub)


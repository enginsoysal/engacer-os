"""Pinned owner identity loading and isolated signing; no global certificate store."""
from datetime import datetime,timezone
from pathlib import Path
import hashlib,os,subprocess,tempfile
from cryptography import x509
from cryptography.hazmat.primitives import serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.hazmat.primitives.serialization import pkcs12
from cryptography.x509.oid import ExtendedKeyUsageOID

def load_identity(path,password,expected_sha256):
    if len(expected_sha256)!=64 or any(c not in '0123456789abcdef' for c in expected_sha256):
        raise ValueError('A lowercase SHA-256 owner certificate pin is required')
    key,cert,chain=pkcs12.load_key_and_certificates(Path(path).read_bytes(),password)
    if not isinstance(key,rsa.RSAPrivateKey) or key.key_size<2048 or cert is None:
        raise ValueError('Owner PFX requires an RSA signing key of at least 2048 bits and its certificate')
    if key.public_key().public_numbers()!=cert.public_key().public_numbers():raise ValueError('Owner key/certificate mismatch')
    now=datetime.now(timezone.utc)
    if not cert.not_valid_before_utc<=now<cert.not_valid_after_utc:raise ValueError('Owner certificate is not currently valid')
    if ExtendedKeyUsageOID.CODE_SIGNING not in cert.extensions.get_extension_for_class(x509.ExtendedKeyUsage).value:
        raise ValueError('Owner certificate lacks code-signing usage')
    if hashlib.sha256(cert.public_bytes(serialization.Encoding.DER)).hexdigest()!=expected_sha256:
        raise ValueError('Owner certificate differs from the approved pin')
    return key,cert

def sign_image(signer,image,key,cert,work):
    # SignTool cannot receive a PFX password through stdin. Keep passwords out of
    # argv by creating a short-lived PFX in an owner-only directory instead.
    if os.name!='nt':raise RuntimeError('This pinned signing adapter requires Windows')
    sid=subprocess.run(['whoami','/user','/fo','csv','/nh'],check=True,capture_output=True,text=True).stdout.strip().split(',')[-1].strip('"')
    if not sid.startswith('S-1-') or any(c not in 'S-0123456789' for c in sid):raise RuntimeError('Cannot identify signing account SID')
    with tempfile.TemporaryDirectory(prefix='private-sign-',dir=work) as directory:
        subprocess.run(['icacls',directory,'/inheritance:r','/grant:r','*'+sid+':(OI)(CI)F'],check=True,capture_output=True)
        pfx=Path(directory)/'one-use.pfx'
        try:
            pfx.write_bytes(pkcs12.serialize_key_and_certificates(b'engine-owner',key,cert,None,serialization.NoEncryption()))
            subprocess.run([str(signer),'sign','/fd','SHA256','/f',str(pfx),str(image)],check=True,capture_output=True)
        finally:
            if pfx.exists():pfx.unlink()


def streaming_efi_builder(key,cert):
    """Return the signed EFI builder for the installed and live M14 paths."""
    import json
    from m1 import ROOT,pinned_tools

    tools=pinned_tools()
    signer=Path('C:/Program Files (x86)/Windows Kits/10/bin/10.0.22621.0/x64/signtool.exe')
    lock=json.loads((ROOT/'tools/security-toolchain.json').read_text(encoding='utf-8'))
    if hashlib.sha256(signer.read_bytes()).hexdigest()!=lock['files']['signtool']['sha256']:
        raise RuntimeError('SignTool differs from lock')

    def build(kernel,init,build_id,*,live):
        if len(build_id)!=32 or any(ch not in '0123456789abcdef' for ch in build_id):
            raise ValueError('Invalid native build identity')
        with tempfile.TemporaryDirectory(prefix='engacer-owner-efi-') as directory:
            work=Path(directory)
            (work/'build.h').write_text('#define BUILD_ID "'+build_id+'"\n',encoding='ascii')
            declarations=[]
            for name,data in (('kernel',kernel),('init',init)):
                digest=','.join(map(str,hashlib.sha256(data).digest()))
                declarations.append('static const unsigned char trusted_'+name+'_sha256[32]={'+digest+'};')
            (work/'payload-digests.h').write_text('\n'.join(declarations)+'\n',encoding='ascii')
            defines=['-DENGINE_'+name for name in (
                'SECURE_PAYLOAD','M2','M3','M4','M45','M5','M6','M7','M71','M72',
                'M73','M74','M75','M8','M9','M92','M10','M11','M12','M13','M14','M51')]
            if live:
                defines.append('-DENGINE_SETUP_MEDIA75')
            objects=[]
            for filename in ('boot/uefi/loader.c','boot/uefi/payload_trust.c',
                             'runtime/sha256.c','runtime/memory.c','boot/uefi/handoff.S'):
                output=work/(Path(filename).stem+'.obj')
                subprocess.run([tools['clang'],'--target=x86_64-pc-windows-msvc','-O2',
                                '-ffreestanding','-fno-builtin','-fno-stack-protector',
                                '-mno-red-zone','-mgeneral-regs-only','-Wall','-Wextra','-Werror',
                                '-I'+str(ROOT/'include'),'-I'+str(work),*defines,
                                '-c',str(ROOT/filename),'-o',str(output)],check=True)
                objects.append(output)
            loader=work/'BOOTX64.EFI'
            subprocess.run([tools['lld-link'],'/subsystem:efi_application','/entry:efi_main',
                            '/nodefaultlib','/timestamp:0','/out:'+str(loader),*objects],check=True)
            sign_image(signer,loader,key,cert,work)
            return loader.read_bytes()

    return build

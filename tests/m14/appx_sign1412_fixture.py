"""Create a disposable code-signing certificate for Windows SignTool fixtures."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from datetime import datetime, timedelta, timezone

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import rsa
from cryptography.hazmat.primitives.serialization import pkcs12
from cryptography.x509.oid import ExtendedKeyUsageOID, NameOID


def sign(signtool, package, valid_days=1):
    key = rsa.generate_private_key(public_exponent=65537, key_size=2048)
    name = x509.Name([x509.NameAttribute(NameOID.COMMON_NAME, "Engacer")])
    now = datetime.now(timezone.utc)
    certificate = (x509.CertificateBuilder().subject_name(name).issuer_name(name)
                   .public_key(key.public_key()).serial_number(x509.random_serial_number())
                   .not_valid_before(now - timedelta(days=1))
                   .not_valid_after(now + timedelta(days=valid_days))
                   .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.CODE_SIGNING]), False)
                   .sign(key, hashes.SHA256()))
    with TemporaryDirectory() as work:
        key_file = Path(work) / "fixture.pfx"
        key_file.write_bytes(pkcs12.serialize_key_and_certificates(
            b"fixture", key, certificate, None, serialization.NoEncryption()))
        subprocess.run([str(signtool), "sign", "/fd", "SHA256", "/f", str(key_file),
                        str(package)], check=True, stdout=subprocess.DEVNULL)
    return certificate

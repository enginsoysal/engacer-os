"""Live, loopback-only TLS endpoint for the Windows x64 HTTPS acceptance run."""
from datetime import datetime, timedelta, timezone
from http.server import HTTPServer
from ipaddress import ip_address
from pathlib import Path
import ssl
from tempfile import TemporaryDirectory
from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.x509.oid import NameOID, ExtendedKeyUsageOID

IP="10.0.2.2"


def issue(label,now,parent=None,case=None):
    key=ec.generate_private_key(ec.SECP256R1())
    name=x509.Name([x509.NameAttribute(NameOID.COMMON_NAME,label)])
    issuer,signer=(parent[0].subject,parent[1]) if parent else (name,key)
    expired=case=="expired"
    b=(x509.CertificateBuilder().subject_name(name).issuer_name(issuer)
       .serial_number(x509.random_serial_number()).public_key(key.public_key())
       .not_valid_before(now-timedelta(days=5 if parent else 10))
       .not_valid_after(now+timedelta(days=-2 if expired else 2 if parent else 10))
       .add_extension(x509.BasicConstraints(ca=not parent,path_length=None),critical=True))
    if parent:
        address="192.0.2.7" if case=="wrongip" else IP
        b=(b.add_extension(x509.SubjectAlternativeName([x509.IPAddress(ip_address(address))]),False)
           .add_extension(x509.ExtendedKeyUsage([ExtendedKeyUsageOID.SERVER_AUTH]),False))
    return b.sign(signer,hashes.SHA256()),key


def pem(cert):
    return cert.public_bytes(serialization.Encoding.PEM)


class HTTPS(HTTPServer):
    def configure(self,case):
        now=datetime.now(timezone.utc)
        anchor=issue("Local test root",now)
        issuer=issue("Other test root",now) if case=="untrusted" else anchor
        leaf,key=issue("HTTPS endpoint",now,issuer,case)
        self.evidence=dict(at=now.isoformat(),trusted=pem(anchor[0]).decode(),
                           issuer=pem(issuer[0]).decode(),leaf=pem(leaf).decode(),handshakes=[])
        self.context=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        self.context.minimum_version=ssl.TLSVersion.TLSv1_2
        with TemporaryDirectory() as tmp:
            path=Path(tmp)/"ephemeral.pem"
            path.write_bytes(pem(leaf)+key.private_bytes(serialization.Encoding.PEM,
                             serialization.PrivateFormat.PKCS8,serialization.NoEncryption()))
            self.context.load_cert_chain(path)
        return pem(anchor[0])

    def get_request(self):
        raw,addr=super().get_request()
        raw.settimeout(45)
        try:
            tls=self.context.wrap_socket(raw,server_side=True)
        except OSError as exc:
            self.evidence["handshakes"].append(dict(error=str(exc)))
            raw.close()
            raise
        self.evidence["handshakes"].append(dict(version=tls.version(),cipher=tls.cipher()[0]))
        return tls,addr

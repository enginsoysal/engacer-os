"""Exercise the native AppX archive reader on stored and compressed members."""
import base64
import ctypes as c
from datetime import datetime, timedelta, timezone
import hashlib
import io
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory
import zipfile
import xml.etree.ElementTree as ET
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.asymmetric import padding, utils

from appx_sign1412_fixture import sign


class Archive(c.Structure):
    _fields_ = [("data", c.c_void_p), ("start", c.c_size_t), ("cursor", c.c_size_t),
                ("end", c.c_size_t), ("remaining", c.c_uint)]


class Member(c.Structure):
    _fields_ = [("source", c.c_void_p), ("compressed", c.c_size_t), ("bytes", c.c_size_t),
                ("crc", c.c_uint), ("method", c.c_uint), ("name", c.c_char * 208)]


class Identity(c.Structure):
    _fields_ = [("name", c.c_char * 51), ("publisher", c.c_char * 256),
                ("version", c.c_uint16 * 4)]


class Dependencies(c.Structure):
    _fields_ = [("count", c.c_uint), ("framework", c.c_uint), ("packages", Identity * 8)]


class Desktop(c.Structure):
    _fields_ = [("identity", Identity), ("code", c.c_char * 39), ("executable", c.c_char * 208)]


class InstallPlan(c.Structure):
    _fields_ = [("desktop", Desktop), ("files", c.c_uint), ("payload_bytes", c.c_uint64)]


class Signature(c.Structure):
    _fields_ = [(name, c.c_void_p) for name in
                ("table", "content", "signers", "certificates")] + [
                    (name, c.c_size_t) for name in
                    ("table_bytes", "content_bytes", "signer_bytes", "certificate_bytes")]


class Signer(c.Structure):
    _fields_ = [("issuer", c.c_void_p), ("signature", c.c_void_p),
                ("issuer_bytes", c.c_size_t), ("signature_bytes", c.c_size_t),
                ("attributes_sha256", c.c_uint8 * 32)]


root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "tools/build"))
from bearssl import DEFINES, RSA_VERIFY_SOURCES

with TemporaryDirectory() as work:
    dll = Path(work) / "appx.dll"
    subprocess.run(["clang", "-O2", "-std=c17", "-Wall", "-Wextra", "-Werror", "-shared",
                    "-Iinclude", "-Ithird_party/bearssl-port", "-Ithird_party/bearssl/inc", "-Ithird_party/bearssl/src",
                    *[f"-D{name}={value}" for name, value in DEFINES.items()], "-Ithird_party/miniz", "-Ithird_party/miniz-port",
                    "-include", "third_party/miniz-port/config74.h",
                    "user/windows8/appx-archive1412.c", "third_party/miniz/miniz_tinfl.c", "runtime/sha256.c", *RSA_VERIFY_SOURCES,
                    "-Wl,/export:appx_open1412,/export:appx_next1412,/export:appx_extract1412,/export:appx_verify_member1412,/export:appx_read_identity1412,/export:appx_verify_package1412,/export:appx_verify_dependencies1412,/export:appx_framework_matches1412,/export:appx_verify_signed_records1412,/export:appx_read_signature1412,/export:appx_read_signer1412,/export:appx_verify_rsa1412,/export:appx_check_signature1412,/export:appx_trust_leaf1412,/export:appx_check_signature_policy1412,/export:appx_read_desktop1412,/export:appx_plan_desktop1412",
                    "-o", str(dll)], cwd=root, check=True)
    lib = c.CDLL(str(dll))
    try:
        output = io.BytesIO()
        members = [("AppxManifest.xml", b"<Package/>", zipfile.ZIP_STORED),
                   ("VFS/ProgramFilesX64/App.exe", b"payload" * 12000, zipfile.ZIP_DEFLATED)]
        with zipfile.ZipFile(output, "w") as archive:
            for name, data, method in members:
                archive.writestr(name, data, compress_type=method)
        raw = output.getvalue()
        end = len(raw) - 22
        count, central_bytes, central = struct.unpack_from("<HII", raw, end + 10)
        zip64 = (raw[:end]
                 + struct.pack("<IQ2H2I4Q", 0x06064b50, 44, 45, 45, 0, 0,
                               count, count, central_bytes, central)
                 + struct.pack("<IIQI", 0x07064b50, 0, end, 1) + raw[end:])
        for data in (raw, zip64):
            cursor = Archive()
            assert lib.appx_open1412(c.byref(cursor), data, c.c_size_t(len(data)))
            for name, expected, _ in members:
                member = Member()
                assert lib.appx_next1412(c.byref(cursor), c.byref(member))
                assert member.name.decode() == name
                result = c.create_string_buffer(member.bytes)
                assert lib.appx_extract1412(c.byref(member), result, c.c_size_t(member.bytes))
                assert result.raw == expected
                member.crc ^= 1
                assert not lib.appx_extract1412(c.byref(member), result, c.c_size_t(member.bytes))
            assert not lib.appx_next1412(c.byref(cursor), c.byref(Member()))
        for bad in (raw[:-1], raw[:end] + bytes(22)):
            assert not lib.appx_open1412(c.byref(Archive()), bad, c.c_size_t(len(bad)))
        sdk = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10/bin"
        packagers = sorted(sdk.glob("*/x64/makeappx.exe"))
        if packagers:
            package_root = Path(work) / "package"
            package_root.mkdir()
            (package_root / "App.exe").write_bytes(members[1][1])
            manifest = b"""<Package xmlns="http://schemas.microsoft.com/appx/manifest/foundation/windows10">
      <Identity Name="Engacer.ArchiveTest" Publisher="CN=Engacer" Version="1.0.0.0" ProcessorArchitecture="x64"/>
      <Properties><DisplayName>Archive Test</DisplayName><PublisherDisplayName>Engacer</PublisherDisplayName><Logo>Logo.png</Logo></Properties>
      <Dependencies><TargetDeviceFamily Name="Windows.Desktop" MinVersion="10.0.17763.0" MaxVersionTested="10.0.22621.0"/></Dependencies>
    </Package>"""
            (package_root / "AppxManifest.xml").write_bytes(manifest)
            package = Path(work) / "fixture.msix"
            subprocess.run([str(packagers[-1]), "pack", "/nv", "/d", str(package_root),
                            "/p", str(package)], check=True, stdout=subprocess.DEVNULL)
            data = package.read_bytes()
            cursor = Archive()
            assert lib.appx_open1412(c.byref(cursor), data, c.c_size_t(len(data)))
            seen = {}
            while cursor.remaining:
                member = Member()
                assert lib.appx_next1412(c.byref(cursor), c.byref(member)), sorted(seen)
                result = c.create_string_buffer(member.bytes)
                assert lib.appx_extract1412(c.byref(member), result, c.c_size_t(member.bytes)), member.name
                seen[member.name] = result.raw
            assert seen[b"AppxManifest.xml"] == manifest
            assert seen[b"App.exe"] == members[1][1]
            assert b"AppxBlockMap.xml" in seen and b"[Content_Types].xml" in seen
            identity = Identity()
            read_identity = lib.appx_read_identity1412

            def read_manifest(data):
                return read_identity(data, c.c_size_t(len(data)), c.byref(identity))

            assert read_manifest(seen[b"AppxManifest.xml"])
            assert identity.name == b"Engacer.ArchiveTest" and identity.publisher == b"CN=Engacer"
            assert tuple(identity.version) == (1, 0, 0, 0)
            for incorrect in (
                manifest.replace(b'"x64"', b'"x86"'),
                manifest.replace(b'"1.0.0.0"', b'"1.0.65536.0"'),
                manifest.replace(b'<Identity ', b'<Identity xmlns="urn:other" '),
                manifest.replace(b'<Identity ', b'<Identity ResourceId="Extra" '),
                manifest.replace(b'</Package>', b'</Unexpected>'),
                manifest.replace(b'<Properties>', b'<Properties><Missing>'),
            ):
                assert not read_manifest(incorrect)
            desktop = Desktop()
            launch = (b'<Applications><Application Id="Main" Executable="VFS'
                      + bytes([92]) + b'App.exe" EntryPoint="Windows.FullTrustApplication">'
                      + b'<uap:VisualElements xmlns:uap="http://schemas.microsoft.com/appx/manifest/uap/windows10" '
                      + b'DisplayName="Archive Test" Description="Archive Test" BackgroundColor="transparent" '
                      + b'Square150x150Logo="Logo.png" Square44x44Logo="Logo.png"/>'
                      + b'</Application></Applications>'
                      + b'<Capabilities><rescap:Capability xmlns:rescap="http://schemas.microsoft.com/appx/manifest/foundation/windows10/restrictedcapabilities" '
                      + b'Name="runFullTrust"/></Capabilities>')
            desktop_manifest = manifest.replace(b"</Package>", launch + b"</Package>")

            def read_desktop(xml):
                return lib.appx_read_desktop1412(xml, c.c_size_t(len(xml)), c.byref(desktop))

            assert read_desktop(desktop_manifest)
            assert desktop.executable == b"VFS/App.exe"
            code = desktop.code
            assert len(code) == 38 and code[15:16] == b"8"
            assert read_desktop(desktop_manifest.replace(b"1.0.0.0", b"2.3.4.5"))
            assert desktop.code == code
            assert read_desktop(desktop_manifest.replace(b"CN=Engacer", b"CN=Other"))
            assert desktop.code != code
            assert not read_desktop(manifest)
            assert not read_desktop(desktop_manifest.replace(b"VFS", b".."))
            assert not read_desktop(desktop_manifest.replace(
                b"</Dependencies>", b'<PackageDependency Name="Dependency"/></Dependencies>'))
            assert not read_desktop(desktop_manifest.replace(b"Windows.FullTrustApplication", b"Other.Entry"))
            block_map = seen[b"AppxBlockMap.xml"]
            namespace = "{http://schemas.microsoft.com/appx/2010/blockmap}"
            verify = lib.appx_verify_member1412
            def check(xml, name, content):
                return verify(xml, c.c_size_t(len(xml)), name, content, c.c_size_t(len(content)))

            for entry in ET.fromstring(block_map).findall(namespace + "File"):
                name = entry.attrib["Name"].replace(chr(92), "/").encode()
                payload = seen[name]
                assert check(block_map, name, payload), name
                damaged = payload[:-1] + bytes([payload[-1] ^ 1])
                assert not check(block_map, name, damaged)
                assert not check(block_map, b"missing.exe", payload)
                assert not check(block_map[:-2], name, payload)
                bad_map = block_map.replace(b"xmlenc#sha256", b"xmlenc#sha512", 1)
                assert not check(bad_map, name, payload)
            map_buffer = c.create_string_buffer(8192)
            payload_buffer = c.create_string_buffer(128 * 1024)

            dependencies = Dependencies()
            declaration = (b'<PackageDependency Name="Engacer.Framework" Publisher="CN=Engacer &amp; Partners" '
                           b'MinVersion="2.3.4.5"/>')
            for index, (rows, expected) in enumerate((
                (declaration, True),
                (declaration + declaration.replace(b"Engacer.Framework", b"engacer.framework"), False),
            )):
                with_dependencies = manifest.replace(b"</Dependencies>", rows + b"</Dependencies>")
                (package_root / "AppxManifest.xml").write_bytes(with_dependencies)
                dependency_package = Path(work) / f"dependencies-{index}.msix"
                subprocess.run([str(packagers[-1]), "pack", "/nv", "/d", str(package_root),
                                "/p", str(dependency_package)], check=True, stdout=subprocess.DEVNULL)
                raw_dependencies = dependency_package.read_bytes()
                verified = lib.appx_verify_dependencies1412(
                    raw_dependencies, c.c_size_t(len(raw_dependencies)), map_buffer, c.c_size_t(len(map_buffer)),
                    payload_buffer, c.c_size_t(len(payload_buffer)), c.byref(identity), c.byref(dependencies))
                assert bool(verified) is expected
                if expected:
                    assert dependencies.count == 1
                    assert dependencies.packages[0].name == b"Engacer.Framework"
                    assert dependencies.packages[0].publisher == b"CN=Engacer & Partners"
                    assert tuple(dependencies.packages[0].version) == (2, 3, 4, 5)
            framework_manifest = manifest.replace(b"Engacer.ArchiveTest", b"Engacer.Framework")
            framework_manifest = framework_manifest.replace(b"CN=Engacer", b"CN=Engacer &amp; Partners")
            framework_manifest = framework_manifest.replace(b'Version="1.0.0.0"', b'Version="2.3.4.5"')
            framework_manifest = framework_manifest.replace(b"</Properties>", b"<Framework>true</Framework></Properties>")
            (package_root / "AppxManifest.xml").write_bytes(framework_manifest)
            framework_package = Path(work) / "framework-candidate.msix"
            subprocess.run([str(packagers[-1]), "pack", "/nv", "/d", str(package_root),
                            "/p", str(framework_package)], check=True, stdout=subprocess.DEVNULL)
            framework_bytes = framework_package.read_bytes()
            candidate = Identity()
            candidate_manifest = Dependencies()
            assert lib.appx_verify_dependencies1412(
                framework_bytes, c.c_size_t(len(framework_bytes)), map_buffer, c.c_size_t(len(map_buffer)),
                payload_buffer, c.c_size_t(len(payload_buffer)), c.byref(candidate), c.byref(candidate_manifest))
            required = Identity(b"engacer.framework", b"CN=Engacer & Partners", (2, 3, 4, 5))
            def matches():
                return lib.appx_framework_matches1412(
                    c.byref(required), c.byref(candidate), c.byref(candidate_manifest))
            assert candidate_manifest.framework and matches()
            candidate.version[3] = 4
            assert not matches()
            candidate.version[2] = 5
            assert matches()
            candidate.publisher = b"CN=Other"
            assert not matches()
            candidate.publisher = required.publisher
            candidate_manifest.framework = 0
            assert not matches()
            (package_root / "AppxManifest.xml").write_bytes(manifest)

            def verify_package(package):
                return lib.appx_verify_package1412(
                    package, c.c_size_t(len(package)), map_buffer, c.c_size_t(len(map_buffer)),
                    payload_buffer, c.c_size_t(len(payload_buffer)), c.byref(identity))

            def repack(contents):
                result = io.BytesIO()
                with zipfile.ZipFile(result, "w", zipfile.ZIP_DEFLATED) as archive:
                    for key, value in contents.items():
                        archive.writestr(key.decode(), value)
                return result.getvalue()

            assert verify_package(data)
            assert verify_package(repack(seen))
            assert not verify_package(repack(seen | {b"App.exe": b"x" + seen[b"App.exe"][1:]}))
            assert not verify_package(repack(seen | {b"app.EXE": seen[b"App.exe"]}))
            assert not verify_package(repack(seen | {b"unmapped.dll": b"extra"}))
            assert not verify_package(repack({key: value for key, value in seen.items()
                                              if key != b"App.exe"}))
            native_source = Path(work) / "desktop.c"
            native_source.write_text("void entry(void) { for (;;) {} }", encoding="ascii")
            executable = package_root / "VFS/App.exe"
            executable.parent.mkdir()
            subprocess.run(["clang", "--target=x86_64-pc-windows-msvc", "-fuse-ld=lld",
                            "-nostdlib", "-Wl,/entry:entry,/subsystem:console", str(native_source),
                            "-o", str(executable)], check=True)
            native_exe = executable.read_bytes()
            (package_root / "AppxManifest.xml").write_bytes(desktop_manifest)
            desktop_package = Path(work) / "desktop.msix"

            subprocess.run([str(packagers[-1]), "pack", "/nv", "/d", str(package_root),
                            "/p", str(desktop_package)], check=True, stdout=subprocess.DEVNULL)

            def plan_desktop(data):
                planned = InstallPlan()
                if lib.appx_plan_desktop1412(
                        data, c.c_size_t(len(data)), map_buffer, c.c_size_t(len(map_buffer)),
                        payload_buffer, c.c_size_t(len(payload_buffer)), c.byref(planned)):
                    return planned
                return None

            plan = plan_desktop(desktop_package.read_bytes())
            assert plan and plan.desktop.executable == b"VFS/App.exe" and plan.desktop.code == code
            assert plan.files == 3 and plan.payload_bytes == len(desktop_manifest) + len(native_exe) + len(members[1][1])
            wrong_machine = bytearray(native_exe)
            pe = struct.unpack_from("<I", wrong_machine, 60)[0]
            struct.pack_into("<H", wrong_machine, pe + 4, 0x14c)
            with zipfile.ZipFile(desktop_package) as archive:
                files = {name.encode(): archive.read(name) for name in archive.namelist()}
            block_map = files[b"AppxBlockMap.xml"]
            old_hash = base64.b64encode(hashlib.sha256(native_exe).digest())
            wrong_hash = base64.b64encode(hashlib.sha256(wrong_machine).digest())
            assert block_map.count(old_hash) == 1
            wrong_package = repack(files | {b"VFS/App.exe": wrong_machine,
                                           b"AppxBlockMap.xml": block_map.replace(old_hash, wrong_hash)})
            assert verify_package(wrong_package)
            assert plan_desktop(wrong_package) is None
            first = block_map.index(b'<File Name="VFS' + bytes([92]) + b'App.exe"')
            last = block_map.index(b"</File>", first) + len(b"</File>")
            del files[b"VFS/App.exe"]
            files[b"AppxBlockMap.xml"] = block_map[:first] + block_map[last:]
            missing_package = repack(files)
            assert verify_package(missing_package)
            assert plan_desktop(missing_package) is None
            signtool = packagers[-1].with_name("signtool.exe")
            if signtool.exists():
                certificate = sign(signtool, package)
                signed = package.read_bytes()
                with zipfile.ZipFile(package) as archive:
                    p7x = archive.read("AppxSignature.p7x")
                signature = Signature()
                envelope = c.create_string_buffer(p7x)
                read_signature = lib.appx_read_signature1412
                assert read_signature(envelope, c.c_size_t(len(p7x)), c.byref(signature))
                table = c.string_at(signature.table, signature.table_bytes)
                assert table.startswith(b"APPXAXPC")
                assert not read_signature(envelope, c.c_size_t(len(p7x) - 1), c.byref(Signature()))
                assert not read_signature(b"ZZZZ" + p7x[4:], c.c_size_t(len(p7x)), c.byref(Signature()))
                signer = Signer()
                assert lib.appx_read_signer1412(c.byref(signature), c.byref(signer))
                certificate.public_key().verify(c.string_at(signer.signature, signer.signature_bytes),
                                                bytes(signer.attributes_sha256),
                                                padding.PKCS1v15(), utils.Prehashed(hashes.SHA256()))
                corrupt = c.c_uint8.from_address(signature.table + signature.table_bytes - 1)
                corrupt.value ^= 1
                assert not lib.appx_read_signer1412(c.byref(signature), c.byref(Signer()))
                corrupt.value ^= 1
                certificate_view, certificate_size = c.c_void_p(), c.c_size_t()
                verify_rsa = lib.appx_verify_rsa1412
                assert verify_rsa(c.byref(signature), c.byref(certificate_view), c.byref(certificate_size))
                assert c.string_at(certificate_view, certificate_size.value) == certificate.public_bytes(
                    serialization.Encoding.DER)
                der = c.string_at(certificate_view, certificate_size.value)
                fingerprint = hashlib.sha256(der).digest()
                now = datetime.now(timezone.utc)

                def trusted(cert, pin, date):
                    utc = c.c_uint64(int(date.strftime("%Y%m%d%H%M%S")))
                    return lib.appx_trust_leaf1412(cert, c.c_size_t(len(cert)), pin, utc)

                assert trusted(der, fingerprint, now)
                assert not trusted(der, bytes(32), now)
                assert not trusted(der, fingerprint, now - timedelta(days=2))
                assert not trusted(der, fingerprint, now + timedelta(days=2))
                code_signing = bytes.fromhex("06082b06010505070303")
                assert der.count(code_signing) == 1
                server_auth = der.replace(code_signing, code_signing[:-1] + bytes([1]))
                assert not trusted(server_auth, hashlib.sha256(server_auth).digest(), now)
                encrypted = c.c_uint8.from_address(signer.signature)
                encrypted.value ^= 1
                assert not verify_rsa(c.byref(signature), c.byref(certificate_view), c.byref(certificate_size))
                encrypted.value ^= 1
                verify_records = lib.appx_verify_signed_records1412

                def check_records(data, digests):
                    return verify_records(data, c.c_size_t(len(data)), digests,
                                          c.c_size_t(len(digests)), payload_buffer,
                                          c.c_size_t(len(payload_buffer)))

                check_signature = lib.appx_check_signature1412
                envelope_buffer = c.create_string_buffer(64 * 1024)

                def check_publisher(data, publisher):
                    return check_signature(data, c.c_size_t(len(data)), publisher,
                                           envelope_buffer, c.c_size_t(len(envelope_buffer)),
                                           payload_buffer, c.c_size_t(len(payload_buffer)))

                def check_policy(package, pin, date):
                    utc = c.c_uint64(int(date.strftime("%Y%m%d%H%M%S")))
                    return lib.appx_check_signature_policy1412(
                        package, c.c_size_t(len(package)), b"CN=Engacer",
                        envelope_buffer, c.c_size_t(len(envelope_buffer)), payload_buffer,
                        c.c_size_t(len(payload_buffer)), pin, c.c_size_t(1), utc)

                assert check_policy(signed, fingerprint, now) == 2
                assert check_policy(signed, bytes(32), now) == 1
                assert check_policy(signed, fingerprint, now + timedelta(days=2)) == 1
                assert check_policy(data, fingerprint, now) == 0
                assert check_publisher(signed, b"CN=Engacer") == 1
                assert check_publisher(signed, b"CN=Other") == -1
                assert check_publisher(signed, b"CN=Engacer, O=Other") == -1
                assert check_publisher(data, b"CN=Engacer") == 0
                assert check_records(signed, table)
                assert not check_records(signed, table[:44] + bytes([table[44] ^ 1]) + table[45:])
                central = Archive()
                assert lib.appx_open1412(c.byref(central), signed, c.c_size_t(len(signed)))
                altered = bytearray(signed)
                altered[central.start + 14] ^= 1
                assert not check_records(bytes(altered), table)
                assert not check_records(signed, table[:-1])
                assert not check_records(signed, table[:-1] + bytes([table[-1] ^ 1]))
                assert not check_records(signed[:10] + bytes([signed[10] ^ 1]) + signed[11:], table)
                print("Windows SignTool APPX file-record, central-directory and footprint digests verified.")
            print("Windows SDK MakeAppx package contents and SHA-256 block hashes verified.")
    finally:
        c.windll.kernel32.FreeLibrary(c.c_void_p(lib._handle))
print("AppX archive ZIP32/ZIP64, Stored/Deflate and CRC checks passed.")

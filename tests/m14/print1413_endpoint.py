"""Loopback-only test printer that checks an actual PDF and returns an IPP reply."""
from contextlib import contextmanager
import hashlib
from http.server import BaseHTTPRequestHandler, HTTPServer, ThreadingHTTPServer
import ssl
import struct
from threading import Thread
import time

HOST = "printer.engine.test"
PORT = 16313


def sample_pdf(label=b"Engacer M14.13 IPPS test"):
    stream = b"BT /F1 14 Tf 50 750 Td (" + label + b") Tj ET\n"
    objects = (
        b"<< /Type /Catalog /Pages 2 0 R >>",
        b"<< /Type /Pages /Kids [3 0 R] /Count 1 >>",
        b"<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>",
        b"<< /Length " + str(len(stream)).encode() + b" >>\nstream\n" + stream + b"endstream",
        b"<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>",
    )
    pdf = bytearray(b"%PDF-1.4\n")
    offsets = []
    for index, value in enumerate(objects, 1):
        offsets.append(len(pdf))
        pdf.extend(f"{index} 0 obj\n".encode() + value + b"\nendobj\n")
    xref = len(pdf)
    pdf.extend(b"xref\n0 6\n0000000000 65535 f \n")
    for offset in offsets:
        pdf.extend(f"{offset:010d} 00000 n \n".encode())
    pdf.extend(f"trailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n{xref}\n%%EOF\n".encode())
    return bytes(pdf)


def attribute(tag, name, value):
    return struct.pack(">BH", tag, len(name)) + name + struct.pack(">H", len(value)) + value


@contextmanager
def printer(certs, out, control=None, documents=None, interrupted=None, job_names=None):
    jobs = []
    uri = f"ipps://{HOST}:{PORT}/ipp/print".encode()
    common = (b"\x01" + attribute(0x47, b"attributes-charset", b"utf-8")
              + attribute(0x48, b"attributes-natural-language", b"en"))
    request_prefix = common + attribute(0x45, b"printer-uri", uri)
    document_format = attribute(0x49, b"document-format", b"application/pdf") + b"\x03"
    class Endpoint(BaseHTTPRequestHandler):
        def do_POST(self):
            if (self.path != "/ipp/print" or self.headers.get("Host") != f"{HOST}:{PORT}" or
                self.headers.get_content_type() != "application/ipp"):
                self.send_error(400)
                return
            size = int(self.headers.get("Content-Length", "0"))
            if size < 8 or size > 4096:
                self.send_error(400)
                return
            body = self.rfile.read(size)
            if len(body) != size or body[:2] != b"\x01\x01":
                self.send_error(400)
                return
            operation = struct.unpack_from(">H", body, 2)[0]
            job_id = len(jobs) + 1
            reply = b"\x01\x01\x00\x00" + body[4:8] + common
            expected = (sample_pdf() if documents is None else
                        documents[job_id - 1] if job_id <= len(documents) else None)
            job_name = None
            if operation == 2 and job_names is not None:
                if job_id > len(job_names):
                    self.send_error(400)
                    return
                job_name = job_names[job_id - 1]
            name_attribute = attribute(0x42, b"job-name", job_name.encode("utf-8")) if job_name is not None else b""
            request = request_prefix + name_attribute + document_format
            if operation == 2 and expected is not None and body[8:] == request + expected:
                received = body[8 + len(request):]
                digest = hashlib.sha256(received).hexdigest()
                if interrupted is not None and not interrupted:
                    interrupted.append(digest)
                    time.sleep(5)
                    return
                (out / "received.pdf").write_bytes(received)
                jobs.append(dict(request_id=struct.unpack_from(">I", body, 4)[0],
                                 tls=self.connection.version(), bytes=len(received),
                                 sha256=digest))
                if job_name is not None:
                    jobs[-1]["job_name"] = job_name
            elif control is not None and operation in (8, 9) and jobs:
                job_id = len(jobs)
                target = (common + attribute(0x45, b"printer-uri", uri)
                          + attribute(0x21, b"job-id", struct.pack(">I", job_id)) + b"\x03")
                if body[8:] != target:
                    self.send_error(400)
                    return
                control.append(dict(operation=operation, printer_job_id=job_id))
            else:
                self.send_error(400)
                return
            if operation != 8:
                reply += (b"\x02" + attribute(0x45, b"job-uri", uri + b"/" + str(job_id).encode())
                          + attribute(0x21, b"job-id", struct.pack(">I", job_id))
                          + attribute(0x23, b"job-state", struct.pack(">I", 3 if job_id % 2 else 9)))
            reply += b"\x03"
            self.send_response(200)
            self.send_header("Content-Type", "application/ipp")
            self.send_header("Content-Length", str(len(reply)))
            self.end_headers()
            self.wfile.write(reply)

    server_type = HTTPServer if interrupted is None else ThreadingHTTPServer
    with server_type(("127.0.0.1", PORT), Endpoint) as server:
        config = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        config.minimum_version = config.maximum_version = ssl.TLSVersion.TLSv1_2
        config.load_cert_chain(certs / "peer.pem", certs / "peer-private.pem")
        server.socket = config.wrap_socket(server.socket, server_side=True)
        worker = Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            yield jobs
        finally:
            server.shutdown()
            worker.join()

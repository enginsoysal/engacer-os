"""Check M14.13 IPP bytes against independent RFC 8010 encodings."""
import ctypes as c
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def require(condition, detail):
    if not condition:
        raise AssertionError(detail)


def attribute(tag, name, value):
    return struct.pack(">BH", tag, len(name)) + name + struct.pack(">H", len(value)) + value


def transport(out, tools):
    sources = (
        "kernel/printing/ipp1413.c", "kernel/printing/transport1413.c",
        "kernel/network/http.c", "kernel/network/wire.c", "runtime/memory.c",
        "tests/m14/ipp1413_transport_host.c",
    )
    objects = []
    for source in sources:
        obj = out / (Path(source).stem + "-transport.obj")
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
                 "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
                 "-mno-stack-arg-probe", "-DENGINE_M74", "-DENGINE_M9", "-DENGINE_M14",
                 "-I", ROOT / "include", "-c", ROOT / source, "-o", obj])
        objects.append(obj)
    dll = out / "transport.dll"
    command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
             "/out:" + str(dll), *objects])
    lib = c.CDLL(str(dll))
    lib.run_print1413.restype = c.c_uint
    result = lib.run_print1413()
    require(result == 0, f"Print transport assertion {result}")
    lib.request_data1413.restype = c.c_void_p
    lib.request_bytes1413.restype = c.c_uint
    prefix, payload = c.string_at(lib.request_data1413(), lib.request_bytes1413()).split(b"\r\n\r\n", 1)
    require(prefix.startswith(b"POST /ipp/print HTTP/1.1\r\nHost: printer.test:631\r\n"), 'HTTP destination and Host header differ')
    require(b"\r\nContent-Type: application/ipp\r\n" in prefix, 'HTTP content type is missing')
    require(b"\r\nContent-Length: " + str(len(payload)).encode() + b"\r\n" in prefix, 'HTTP content length does not match the payload')
    require(payload.startswith(struct.pack(">BBHI", 1, 1, 2, 7)), 'IPP Print-Job header differs')
    require(attribute(0x42, b"job-name", b"Wire title") in payload, "Submitted job name differs")
    require(payload.endswith(b"\x03%PDF-1.4\nPrint test\n"), 'Submitted PDF bytes differ')
    print("PASS IPPS transport with short writes, fragmented reply and owner arbitration")


def spool_owner(out, tools):
    objects = []
    for source in ("tests/m14/print1413_owner_host.c", "runtime/memory.c"):
        obj = out / (Path(source).stem + "-owner.obj")
        command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
                 "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
                 "-I", ROOT / "include", "-c", ROOT / source, "-o", obj])
        objects.append(obj)
    dll = out / "spool-owner.dll"
    command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
             "/out:" + str(dll), *objects])
    lib = c.CDLL(str(dll))
    lib.print_owner1413.restype = c.c_uint
    result = lib.print_owner1413()
    require(result == 0, f"Print ownership assertion {result}")
    print("PASS printer job IDs and handles stay private across independent process spaces")


def main():
    out = ROOT / "build/m14-native/stage13/ipp-host"
    out.mkdir(parents=True, exist_ok=True)
    obj = out / "ipp.obj"
    dll = out / "ipp.dll"
    tools = pinned_tools()
    command([tools["clang"], "--target=x86_64-pc-windows-msvc", "-O2", "-Wall", "-Wextra",
             "-Werror", "-ffreestanding", "-fno-builtin", "-fno-stack-protector",
             "-I", ROOT / "include", "-c", ROOT / "kernel/printing/ipp1413.c", "-o", obj])
    command([tools["lld-link"], "/dll", "/noentry", "/nodefaultlib", "/timestamp:0",
             "/export:ipp1413_request", "/export:ipp1413_response", "/out:" + str(dll), obj])
    lib = c.CDLL(str(dll))
    request = lib.ipp1413_request
    request.argtypes = [c.c_void_p, c.c_uint, c.c_uint, c.c_uint32, c.c_char_p, c.c_uint32, c.c_char_p, c.c_char_p]
    request.restype = c.c_uint

    class Reply(c.Structure):
        _fields_ = [("job_id", c.c_uint32), ("job_state", c.c_uint32), ("status_code", c.c_uint16)]

    response = lib.ipp1413_response
    response.argtypes = [c.c_char_p, c.c_uint, c.c_uint32, c.POINTER(Reply)]
    response.restype = c.c_uint

    uri = b"ipp://printer.test/ipp/print"
    format_name = b"application/pdf"
    buf = c.create_string_buffer(1024)
    request_id = 0x11223344
    header = lambda op: struct.pack(">BBHI", 1, 1, op, request_id)
    common = (b"\x01" + attribute(0x47, b"attributes-charset", b"utf-8")
              + attribute(0x48, b"attributes-natural-language", b"en"))
    prefix = common + attribute(0x45, b"printer-uri", uri)
    title = "Afdruk \u20ac".encode()
    for operation, job_id, mime, name, extra in (
        (2, 0, format_name, title, attribute(0x42, b"job-name", title) + attribute(0x49, b"document-format", format_name)),
        (8, 41, None, None, attribute(0x21, b"job-id", struct.pack(">I", 41))),
        (9, 41, None, None, attribute(0x21, b"job-id", struct.pack(">I", 41))),
    ):
        expected = header(operation) + prefix + extra + b"\x03"
        used = request(buf, len(expected), operation, request_id, uri, job_id, mime, name)
        require(used == len(expected) and buf.raw[:used] == expected, 'IPP request differs from the independent encoding')
        for capacity in range(used):
            require(not request(buf, capacity, operation, request_id, uri, job_id, mime, name), 'IPP request accepted an undersized buffer')
    require(not request(buf, len(buf), 2, request_id, b"http://printer.test", 0, format_name, None), 'Non-IPP printer URI was accepted')
    require(not request(buf, len(buf), 2, 0, uri, 0, format_name, None), 'Zero IPP request ID was accepted')
    require(not request(buf, len(buf), 2, request_id, uri, 0, b"application/pdf\r", None), 'Control characters were accepted in the MIME value')
    require(not request(buf, len(buf), 8, request_id, uri, 0, None, None), 'A job-control request omitted its job ID')

    require(not request(buf, len(buf), 2, request_id, uri, 0, format_name, b"x" * 256), "Oversized job name was accepted")
    require(not request(buf, len(buf), 8, request_id, uri, 41, None, title), "Job query accepted a print-only name")

    accepted = (header(0) + common + b"\x02"
                + attribute(0x21, b"job-id", struct.pack(">I", 41))
                + attribute(0x23, b"job-state", struct.pack(">I", 9)) + b"\x03")
    result = Reply()
    require(response(accepted, len(accepted), request_id, c.byref(result)), 'Valid printer response was rejected')
    require((result.job_id, result.job_state, result.status_code) == (41, 9, 0), 'Accepted job identity, status or state differs')
    for length in range(len(accepted)):
        require(not response(accepted, length, request_id, c.byref(result)), 'Truncated printer response was accepted')
    for payload, rid in ((accepted, request_id + 1), (accepted + b"extra", request_id),
                         (accepted[:-5] + b"\0\0\0\x02\x03", request_id)):
        require(not response(payload, len(payload), rid, c.byref(result)), 'Invalid printer response was accepted')
    rejected = header(0x0400) + common + b"\x03"
    require(response(rejected, len(rejected), request_id, c.byref(result)), 'Valid printer refusal response was rejected')
    require((result.job_id, result.job_state, result.status_code) == (0, 0, 0x0400), 'Printer refusal status or default fields differ')
    print("PASS IPP/1.1 Print-Job, Get-Job-Attributes, Cancel-Job and response bounds")
    transport(out, tools)
    spool_owner(out, tools)


if __name__ == "__main__":
    main()

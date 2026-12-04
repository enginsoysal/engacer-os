"""Check M14.13 IPP bytes against independent RFC 8010 encodings."""
import ctypes as c
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/build"))
from m1 import command, pinned_tools


def attribute(tag, name, value):
    return struct.pack(">BH", tag, len(name)) + name + struct.pack(">H", len(value)) + value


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
    request.argtypes = [c.c_void_p, c.c_uint, c.c_uint, c.c_uint32, c.c_char_p, c.c_uint32, c.c_char_p]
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
    for operation, job_id, mime, extra in (
        (2, 0, format_name, attribute(0x49, b"document-format", format_name)),
        (8, 41, None, attribute(0x21, b"job-id", struct.pack(">I", 41))),
        (9, 41, None, attribute(0x21, b"job-id", struct.pack(">I", 41))),
    ):
        expected = header(operation) + prefix + extra + b"\x03"
        used = request(buf, len(expected), operation, request_id, uri, job_id, mime)
        assert used == len(expected) and buf.raw[:used] == expected
        for capacity in range(used):
            assert not request(buf, capacity, operation, request_id, uri, job_id, mime)
    assert not request(buf, len(buf), 2, request_id, b"http://printer.test", 0, format_name)
    assert not request(buf, len(buf), 2, 0, uri, 0, format_name)
    assert not request(buf, len(buf), 2, request_id, uri, 0, b"application/pdf\r")
    assert not request(buf, len(buf), 8, request_id, uri, 0, None)

    accepted = (header(0) + common + b"\x02"
                + attribute(0x21, b"job-id", struct.pack(">I", 41))
                + attribute(0x23, b"job-state", struct.pack(">I", 9)) + b"\x03")
    result = Reply()
    assert response(accepted, len(accepted), request_id, c.byref(result))
    assert (result.job_id, result.job_state, result.status_code) == (41, 9, 0)
    for length in range(len(accepted)):
        assert not response(accepted, length, request_id, c.byref(result))
    for payload, rid in ((accepted, request_id + 1), (accepted + b"extra", request_id),
                         (accepted[:-5] + b"\0\0\0\x02\x03", request_id)):
        assert not response(payload, len(payload), rid, c.byref(result))
    rejected = header(0x0400) + common + b"\x03"
    assert response(rejected, len(rejected), request_id, c.byref(result))
    assert (result.job_id, result.job_state, result.status_code) == (0, 0, 0x0400)
    print("PASS IPP/1.1 Print-Job, Get-Job-Attributes, Cancel-Job and response bounds")


if __name__ == "__main__":
    main()

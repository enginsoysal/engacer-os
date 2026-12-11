"""Read Ethernet/IP/TCP payload counts from a QEMU pcap without using its endpoint."""
import hashlib
import struct


def inspect_capture(path, port):
    data = path.read_bytes()
    byte_order = {b"\xd4\xc3\xb2\xa1": "<", b"\xa1\xb2\xc3\xd4": ">"}.get(data[:4])
    if not byte_order or len(data) < 24 or struct.unpack_from(byte_order + "I", data, 20)[0] != 1:
        raise ValueError(f"{path.name} is not an Ethernet pcap")
    offset = 24
    outbound = inbound = frames = 0
    while offset < len(data):
        if len(data) - offset < 16:
            raise ValueError("Truncated packet record")
        _, _, captured, wire = struct.unpack_from(byte_order + "4I", data, offset)
        offset += 16
        end = offset + captured
        if captured > wire or end > len(data):
            raise ValueError("Invalid packet record length")
        packet = data[offset:end]
        offset = end
        frames += 1
        if len(packet) < 54 or packet[12:14] != b"\x08\x00" or packet[23] != 6:
            continue
        ip_header = (packet[14] & 15) * 4
        tcp = 14 + ip_header
        if ip_header < 20 or tcp + 20 > len(packet):
            continue
        source_port, destination_port = struct.unpack_from(">2H", packet, tcp)
        tcp_header = (packet[tcp + 12] >> 4) * 4
        ip_bytes = struct.unpack_from(">H", packet, 16)[0]
        if tcp_header < 20 or ip_bytes <= ip_header + tcp_header or tcp + tcp_header >= len(packet):
            continue
        outbound += destination_port == port
        inbound += source_port == port
    return dict(name=path.name, sha256=hashlib.sha256(data).hexdigest(),
                ethernet_frames=frames, outgoing_tcp_payload_frames=outbound,
                incoming_tcp_payload_frames=inbound)

import struct
from pathlib import Path


def make_fixture_pe(path: Path, seed: int = 0x5EED) -> None:
    dos = bytearray(64)
    dos[0:2] = b"MZ"
    struct.pack_into("<I", dos, 0x3C, 64)

    pe = bytearray(24 + 20 + 112)
    pe[0:4] = b"PE\x00\x00"
    struct.pack_into("<HHIIIHH", pe, 4, 0x8664, 3, seed, 0, 0, 112, 0x22)
    o = 24
    struct.pack_into("<H", pe, o, 0x20B)
    struct.pack_into("<BB", pe, o + 2, 14, 0)
    struct.pack_into("<I", pe, o + 16, 0x1000)
    struct.pack_into("<Q", pe, o + 24, 0x140000000)
    struct.pack_into("<I", pe, o + 56, 0x8000)
    struct.pack_into("<I", pe, o + 60, 0x400)
    struct.pack_into("<I", pe, o + 108, 16)

    text = bytes(range(256)) * 8
    rdata = bytes([0x41]) * 2048
    data = bytes(512) + bytes(range(256)) * 2
    blobs = [(".text", text, 0x60000020), (".rdata", rdata, 0x40000040), (".data", data, 0xC0000040)]
    file_off = 0x400
    rva = 0x1000
    sec_off = o + 112
    body = bytearray()
    for name, blob, chars in blobs:
        hdr = bytearray(40)
        hdr[0:len(name)] = name.encode()
        struct.pack_into("<IIII", hdr, 8, len(blob), rva, len(blob), file_off)
        struct.pack_into("<I", hdr, 36, chars)
        pe[sec_off:sec_off + 40] = hdr
        sec_off += 40
        body += blob
        file_off += len(blob)
        rva += (len(blob) + 0xFFF) & ~0xFFF

    raw = bytes(dos) + bytes(pe)
    raw += bytes(0x400 - len(raw))
    Path(path).write_bytes(raw + bytes(body))


if __name__ == "__main__":
    make_fixture_pe(Path("fixture.exe"))

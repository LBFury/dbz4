"""Minimal reader/writer for the containers of the game: STPZ (compressed), STPK (pack), SPR3/SPRP."""
import struct
import sys


def _lz(src, out):
    pos = 0
    end = len(src)
    while pos < end:
        value = src[pos]
        pos += 1
        size = value >> 1
        if value & 1:
            distance = src[pos]
            pos += 1
            start = len(out) - distance
            if distance >= size:
                out += out[start:start + size]
            else:
                chunk = bytes(out[start:])
                out += (chunk * (size // distance + 1))[:size]
        else:
            out += src[pos:pos + size]
            pos += size


def decompress(data):
    """Returns the STPK inside of an STPZ, or the data itself if it isn't compressed."""
    if data[:4] != b"STPZ":
        return data
    assert data[16:20] == b"0DCS", data[16:20]
    total, _, _ = struct.unpack("<3I", data[20:32])
    out = bytearray()
    pos = 32
    while len(out) < total:
        tag = data[pos:pos + 4]
        size, compressed, _ = struct.unpack("<3I", data[pos + 4:pos + 16])
        if tag != b"0LCS":
            raise ValueError("unsupported block %r" % tag)
        before = len(out)
        _lz(data[pos + 16:pos + compressed], out)
        assert len(out) - before == size, (len(out) - before, size)
        pos += compressed
    return bytes(out)


def entries(stpk):
    """[(name, offset, size)] of an STPK."""
    if stpk[:4] != b"STPK":
        return []
    count = struct.unpack(">I", stpk[8:12])[0]
    result = []
    for i in range(count):
        offset, size = struct.unpack(">2I", stpk[16 + i * 48:24 + i * 48])
        name = stpk[32 + i * 48:64 + i * 48].split(b"\0")[0].decode("latin1")
        result.append((name, offset, size))
    return result


def tree(data, depth=0, limit=3):
    for name, offset, size in entries(data):
        child = data[offset:offset + size]
        yield depth, name, size, child
        if depth < limit and child[:4] in (b"STPK", b"STPZ"):
            yield from tree(decompress(child), depth + 1, limit)


if __name__ == "__main__":
    for path in sys.argv[1:]:
        data = decompress(open(path, "rb").read())
        print(path, len(data), data[:4])
        for depth, name, size, child in tree(data):
            print("  " * (depth + 1) + "%-36s %9d %r" % (name, size, child[:4]))

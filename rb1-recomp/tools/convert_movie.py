"""Convert op.wmv to op.rbv, playable without any OS codec (for Proton / Steam Deck).

Usage: python convert_movie.py <dump_wmv_nv12.exe> <op.wmv> <op.rbv> [quality]

Each plane is stored as a grayscale JPEG, so video-range YUV values are kept as
they are, with no RGB conversion. The format is described in
src/graphics/d3d12/host_wmv_decoder.cpp of the SDK.
"""
import io
import os
import struct
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

from PIL import Image

WIDTH, HEIGHT = 1280, 720
CHROMA = (WIDTH // 2, HEIGHT // 2)
FRAME_BYTES = WIDTH * HEIGHT * 3 // 2


def jpeg(size, data, quality):
    out = io.BytesIO()
    Image.frombytes("L", size, data).save(out, "JPEG", quality=quality, optimize=True)
    return out.getvalue()


def encode(frame, quality):
    chroma = frame[WIDTH * HEIGHT:]
    planes = (
        jpeg((WIDTH, HEIGHT), frame[: WIDTH * HEIGHT], quality),
        jpeg(CHROMA, chroma[0::2], quality),
        jpeg(CHROMA, chroma[1::2], quality),
    )
    return struct.pack("<3I", *map(len, planes)) + b"".join(planes)


def main():
    dumper, source, target = sys.argv[1:4]
    quality = int(sys.argv[4]) if len(sys.argv) > 4 else 90
    temporary = target + ".part"
    frames = 0
    process = subprocess.Popen([dumper, source], stdout=subprocess.PIPE)
    with open(temporary, "wb") as out, ThreadPoolExecutor(3) as pool:
        out.write(b"RBV1" + struct.pack("<3I", WIDTH, HEIGHT, 0))
        ended = False
        while not ended:
            batch = []
            for _ in range(12):
                frame = process.stdout.read(FRAME_BYTES)
                if len(frame) != FRAME_BYTES:
                    ended = True
                    break
                batch.append(frame)
            for data in pool.map(lambda f: encode(f, quality), batch):
                out.write(data)
                frames += 1
        if process.wait() != 0 or not frames:
            raise SystemExit("decoding failed")
        out.seek(12)
        out.write(struct.pack("<I", frames))
    os.replace(temporary, target)
    print(f"{frames} frames, {os.path.getsize(target) / 1048576:.1f} MiB")


if __name__ == "__main__":
    main()

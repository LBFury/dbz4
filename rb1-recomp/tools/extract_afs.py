#!/usr/bin/env python3
"""Extract CRI AFS archives to editable directory-backed archives.

The tool deliberately does not accept disc images.  It only processes an
already extracted, personally owned copy and never includes game data in this
repository.  The resulting directory has every original payload, a small AFS
header blob, and a text manifest that lets VirtualAfs reproduce the byte range
layout expected by the original loader.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import shutil
import struct
import sys
from typing import BinaryIO

AFS_MAGIC = b"AFS\0"
AFL_MAGIC = b"AFL\0\x01\0\0\0\xff\xff\xff\xff"
ALIGNMENT = 0x800
COPY_CHUNK = 4 * 1024 * 1024


class ArchiveFormatError(ValueError):
    pass


def read_exact(stream: BinaryIO, length: int) -> bytes:
    data = stream.read(length)
    if len(data) != length:
        raise ArchiveFormatError("unexpected end of file")
    return data


def read_afs_table(path: Path) -> list[tuple[int, int]]:
    with path.open("rb") as stream:
        header = read_exact(stream, 8)
        magic, count = header[:4], struct.unpack_from("<I", header, 4)[0]
        if magic != AFS_MAGIC:
            raise ArchiveFormatError(f"{path} is not an AFS archive")
        if count == 0 or count > 1_000_000:
            raise ArchiveFormatError(f"{path} has an invalid entry count ({count})")
        archive_size = path.stat().st_size
        rows: list[tuple[int, int]] = []
        for index in range(count):
            offset, size = struct.unpack("<II", read_exact(stream, 8))
            if offset % ALIGNMENT:
                raise ArchiveFormatError(f"entry {index} has an unaligned offset 0x{offset:X}")
            if offset + size > archive_size:
                raise ArchiveFormatError(f"entry {index} exceeds archive length")
            rows.append((offset, size))
    return rows


def read_afl_names(path: Path) -> list[str]:
    with path.open("rb") as stream:
        if read_exact(stream, 12) != AFL_MAGIC:
            raise ArchiveFormatError(f"{path} is not a supported AFL index")
        count = struct.unpack("<I", read_exact(stream, 4))[0]
        if count > 1_000_000:
            raise ArchiveFormatError(f"{path} has an invalid entry count ({count})")
        names = []
        for index in range(count):
            raw = read_exact(stream, 32).split(b"\0", 1)[0]
            try:
                name = raw.decode("utf-8")
            except UnicodeDecodeError as error:
                raise ArchiveFormatError(f"AFL name {index} is not UTF-8") from error
            names.append(name)
    return names


def safe_name(name: str, index: int) -> Path:
    normalized = name.replace("\\", "/")
    candidate = PurePosixPath(normalized)
    if not name or candidate.is_absolute() or any(part in ("", ".", "..") for part in candidate.parts):
        return Path(f"__unnamed_{index:05d}.bin")
    # Filesystem separators are only accepted as a deliberate nested path.
    return Path(*candidate.parts)


def first_payload_offset(entries: list[tuple[int, int]]) -> int:
    return min(offset for offset, _ in entries)


def copy_range(source: BinaryIO, destination: BinaryIO, offset: int, size: int) -> str:
    source.seek(offset)
    remaining = size
    digest = hashlib.sha256()
    while remaining:
        block = read_exact(source, min(COPY_CHUNK, remaining))
        destination.write(block)
        digest.update(block)
        remaining -= len(block)
    return digest.hexdigest()


def write_manifest(output_path: Path, archive_path: Path, archive_size: int, header_size: int,
                   footer_offset: int, manifest: list[dict[str, object]]) -> None:
    footer_path = output_path / ".afs-footer.bin"
    document = {
        "format": "rb1-directory-afs-v1",
        "archive_name": archive_path.name,
        "archive_size": archive_size,
        "entry_count": len(manifest),
        "header_size": header_size,
        "footer_offset": footer_offset,
        "footer_size": footer_path.stat().st_size,
        "footer_sha256": sha256_file(footer_path),
        "entries": manifest,
    }
    (output_path / ".afs-manifest.json").write_text(
        json.dumps(document, indent=2) + "\n", encoding="utf-8")
    with (output_path / ".afs-manifest.tsv").open("w", newline="\n", encoding="utf-8") as stream:
        stream.write("# rb1-directory-afs-v1\n")
        stream.write(f"# archive_size={archive_size}\n")
        stream.write(f"# footer_offset={footer_offset}\n")
        for item in manifest:
            stream.write(f"{item['offset']}\t{item['size']}\t{item['name']}\n")


def extract(archive_path: Path, index_path: Path, output_path: Path, overwrite: bool) -> None:
    entries = read_afs_table(archive_path)
    names = read_afl_names(index_path)
    if len(entries) != len(names):
        raise ArchiveFormatError(
            f"AFS/AFL entry mismatch: archive has {len(entries)}, index has {len(names)}")
    if output_path.exists():
        if not overwrite:
            raise ArchiveFormatError(f"output already exists: {output_path} (pass --overwrite to replace it)")
        if not output_path.is_dir():
            raise ArchiveFormatError(f"output is not a directory: {output_path}")
        shutil.rmtree(output_path)
    output_path.mkdir(parents=True)

    header_size = first_payload_offset(entries)
    manifest: list[dict[str, object]] = []
    seen: set[str] = set()
    with archive_path.open("rb") as source:
        (output_path / ".afs-header.bin").write_bytes(read_exact(source, header_size))
        for index, ((offset, size), name) in enumerate(zip(entries, names)):
            relative = safe_name(name, index)
            key = relative.as_posix().casefold()
            if key in seen:
                stem = relative.stem or f"entry_{index:05d}"
                relative = relative.with_name(f"{stem}__{index:05d}{relative.suffix}")
                key = relative.as_posix().casefold()
            seen.add(key)
            destination_path = output_path / relative
            destination_path.parent.mkdir(parents=True, exist_ok=True)
            with destination_path.open("wb") as destination:
                digest = copy_range(source, destination, offset, size)
            manifest.append({
                "index": index,
                "name": relative.as_posix(),
                "original_name": name,
                "offset": offset,
                "size": size,
                "sha256": digest,
            })
            if index % 128 == 0 or index + 1 == len(entries):
                print(f"{archive_path.name}: {index + 1}/{len(entries)}", flush=True)

    archive_size = archive_path.stat().st_size
    footer_offset = max(offset + size for offset, size in entries)
    with archive_path.open("rb") as source:
        source.seek(footer_offset)
        (output_path / ".afs-footer.bin").write_bytes(read_exact(source, archive_size - footer_offset))
    write_manifest(output_path, archive_path, archive_size, header_size, footer_offset, manifest)


def seal(directory: Path, archive_path: Path) -> None:
    manifest_path = directory / ".afs-manifest.json"
    document = json.loads(manifest_path.read_text(encoding="utf-8"))
    if document.get("format") != "rb1-directory-afs-v1":
        raise ArchiveFormatError(f"unsupported manifest: {manifest_path}")
    entries = document["entries"]
    footer_offset = max(item["offset"] + item["size"] for item in entries)
    archive_size = archive_path.stat().st_size
    if footer_offset > archive_size:
        raise ArchiveFormatError(f"manifest exceeds archive length: {archive_path}")
    with archive_path.open("rb") as source:
        source.seek(footer_offset)
        (directory / ".afs-footer.bin").write_bytes(read_exact(source, archive_size - footer_offset))
    write_manifest(directory, archive_path, archive_size, document["header_size"], footer_offset, entries)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        while block := stream.read(COPY_CHUNK):
            digest.update(block)
    return digest.hexdigest()


def require_zero_range(stream: BinaryIO, start: int, size: int, label: str) -> None:
    stream.seek(start)
    remaining = size
    while remaining:
        block = read_exact(stream, min(COPY_CHUNK, remaining))
        if any(block):
            raise ArchiveFormatError(f"non-zero alignment data in {label}")
        remaining -= len(block)


def sha256_range(stream: BinaryIO, start: int, size: int) -> str:
    stream.seek(start)
    remaining = size
    digest = hashlib.sha256()
    while remaining:
        block = read_exact(stream, min(COPY_CHUNK, remaining))
        digest.update(block)
        remaining -= len(block)
    return digest.hexdigest()


def verify(directory: Path, against: Path | None = None) -> None:
    manifest_path = directory / ".afs-manifest.json"
    document = json.loads(manifest_path.read_text(encoding="utf-8"))
    if document.get("format") != "rb1-directory-afs-v1":
        raise ArchiveFormatError(f"unsupported manifest: {manifest_path}")
    if not (directory / ".afs-header.bin").is_file():
        raise ArchiveFormatError(f"missing header blob: {directory}")
    footer_path = directory / ".afs-footer.bin"
    if not footer_path.is_file() or sha256_file(footer_path) != document.get("footer_sha256"):
        raise ArchiveFormatError(f"missing or invalid footer blob: {directory}")
    for item in document["entries"]:
        path = directory / item["name"]
        if not path.is_file():
            raise ArchiveFormatError(f"missing payload: {path}")
        if path.stat().st_size != item["size"]:
            raise ArchiveFormatError(f"size mismatch: {path}")
        digest = sha256_file(path)
        if digest != item["sha256"]:
            raise ArchiveFormatError(f"hash mismatch: {path}")
    if against is not None:
        if against.stat().st_size != document["archive_size"]:
            raise ArchiveFormatError(f"archive size mismatch: {against}")
        header = (directory / ".afs-header.bin").read_bytes()
        with against.open("rb") as source:
            if read_exact(source, len(header)) != header:
                raise ArchiveFormatError(f"header mismatch: {against}")
            cursor = len(header)
            for item in document["entries"]:
                offset, size = item["offset"], item["size"]
                if offset < cursor:
                    raise ArchiveFormatError(f"overlapping manifest entry {item['name']}")
                require_zero_range(source, cursor, offset - cursor, f"gap before {item['name']}")
                if sha256_range(source, offset, size) != item["sha256"]:
                    raise ArchiveFormatError(f"source payload mismatch: {item['name']}")
                cursor = offset + size
            footer_offset = document["footer_offset"]
            require_zero_range(source, cursor, footer_offset - cursor, "gap before archive footer")
            if read_exact(source, document["footer_size"]) != footer_path.read_bytes():
                raise ArchiveFormatError(f"footer mismatch: {against}")
        print(f"virtual AFS layout matches {against}")
    print(f"verified {directory}: {len(document['entries'])} files")


def make_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    unpack = commands.add_parser("extract", help="extract one AFS archive to a folder")
    unpack.add_argument("--archive", required=True, type=Path)
    unpack.add_argument("--index", required=True, type=Path)
    unpack.add_argument("--output", required=True, type=Path)
    unpack.add_argument("--overwrite", action="store_true")
    check = commands.add_parser("verify", help="verify hashes in one extracted folder")
    check.add_argument("--directory", required=True, type=Path)
    check.add_argument("--against", type=Path,
                       help="also prove that headers, offsets and alignment recreate this AFS")
    seal_command = commands.add_parser("seal", help="add the trailing AFS table to an existing folder")
    seal_command.add_argument("--directory", required=True, type=Path)
    seal_command.add_argument("--archive", required=True, type=Path)
    return parser


def main() -> int:
    args = make_parser().parse_args()
    try:
        if args.command == "extract":
            extract(args.archive, args.index, args.output, args.overwrite)
        elif args.command == "verify":
            verify(args.directory, args.against)
        else:
            seal(args.directory, args.archive)
    except (ArchiveFormatError, OSError, json.JSONDecodeError) as error:
        print(f"error: {error}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())

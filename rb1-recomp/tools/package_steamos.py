"""Builds the native SteamOS package (ZIP with Unix permissions) from a staging folder.

    python package_steamos.py <staging folder> <output.zip> [--strip <llvm-strip>]

Explorer and 7-Zip on Windows can't store the executable permission, so the archive is written here.
Logs and caches of other backends are not included. The archive is verified after writing it.
"""
import argparse
import os
import shutil
import stat
import subprocess
import sys
import tempfile
import time
import zipfile

EXECUTABLES = {"rb1", "rb1-launcher", "rb1.sh", "rb1-medir.sh"}
STRIP = {"rb1", "librexruntime.so", "librexgpu-xenos-rb1.so"}
EXCLUDED_DIRS = {"logs"}
EXCLUDED_SUFFIXES = (".d3d12.xpso", ".log", ".csv")
# Already compressed or small enough not to be worth it.
STORED_SUFFIXES = (".wmv", ".rbv", ".xma", ".zip")


def iterate(root):
    for folder, dirs, files in os.walk(root, followlinks=True):
        relative = os.path.relpath(folder, root).replace("\\", "/")
        dirs[:] = sorted(d for d in dirs if not (relative == "." and d in EXCLUDED_DIRS))
        for name in sorted(files):
            if name.endswith(EXCLUDED_SUFFIXES):
                continue
            path = os.path.join(folder, name)
            yield path, name if relative == "." else relative + "/" + name


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("staging")
    parser.add_argument("output")
    parser.add_argument("--strip")
    args = parser.parse_args()
    root_name = os.path.splitext(os.path.basename(args.output))[0]
    temp = tempfile.mkdtemp(dir=os.path.dirname(os.path.abspath(args.output)))
    start = time.time()
    expected = {}
    try:
        with zipfile.ZipFile(args.output, "w", allowZip64=True) as archive:
            # The folder for the logs must exist.
            info = zipfile.ZipInfo(root_name + "/logs/", time.localtime()[:6])
            info.create_system = 3
            info.external_attr = ((stat.S_IFDIR | 0o755) << 16) | 0x10
            archive.writestr(info, b"")
            for path, relative in iterate(args.staging):
                source = path
                if args.strip and relative in STRIP:
                    source = os.path.join(temp, os.path.basename(relative))
                    subprocess.run([args.strip, "--strip-unneeded", "-o", source, path], check=True)
                info = zipfile.ZipInfo(root_name + "/" + relative,
                                       time.localtime(os.path.getmtime(path))[:6])
                info.create_system = 3
                mode = 0o755 if relative in EXECUTABLES or relative.endswith(".so") else 0o644
                info.external_attr = (stat.S_IFREG | mode) << 16
                info.compress_type = (zipfile.ZIP_STORED if relative.endswith(STORED_SUFFIXES)
                                      else zipfile.ZIP_DEFLATED)
                info.compress_level = 1
                info.file_size = os.path.getsize(source)
                expected[info.filename] = info.file_size
                with open(source, "rb") as data, archive.open(info, "w") as target:
                    shutil.copyfileobj(data, target, 1 << 20)
        with zipfile.ZipFile(args.output) as archive:
            bad = archive.testzip()
            names = {i.filename: i for i in archive.infolist() if not i.is_dir()}
        if bad or set(names) != set(expected) or any(
                names[n].file_size != s for n, s in expected.items()):
            sys.exit("ZIP incorrecto: %s" % bad)
        for name in EXECUTABLES:
            full = root_name + "/" + name
            if full in names and not (names[full].external_attr >> 16) & 0o111:
                sys.exit("sin permiso de ejecucion: " + full)
        print("%d archivos, %.2f GB -> %.2f GB, %.0f s" %
              (len(expected), sum(expected.values()) / 1e9, os.path.getsize(args.output) / 1e9,
               time.time() - start))
    finally:
        for name in os.listdir(temp):
            os.remove(os.path.join(temp, name))
        os.rmdir(temp)


if __name__ == "__main__":
    main()

"""Builds the packages of a release: Windows (.zip), Linux and SteamOS (.tar.gz).

    python tools/make_release.py --version 1.0.0 [--win out/win-release] [--linux out/linux-release]
                                 [--out out/releases] [--only windows,linux,steamos]

The packages have the programs, the installer (rb1-launcher) and its AFL indexes, but no file of
the game: the player prepares them from an ISO of their own. The Steam API libraries come from the
Steamworks SDK (redistributable_bin). Each package is one folder (RB1-Windows, RB1-Linux,
RB1-SteamOS) and has version.json, which the game and the launcher use to look for updates.
data/buttons and data/textures go in as buttons/ and textures/ (--no-textures leaves them out).
"""
import argparse
import hashlib
import io
import json
import os
import pathlib
import stat
import subprocess
import sys
import tarfile
import time
import zipfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
PORT = ROOT.parent.parent
REPO = "LBFury/dbz4"

WINDOWS_FILES = ["rb1.exe", "rb1-launcher.exe", "librexruntime.dll", "rexgpu-xenos-rb1.dll",
                 "libc++.dll", "libunwind.dll", "libwinpthread-1.dll"]
LINUX_FILES = ["rb1", "rb1-launcher", "librexruntime.so", "librexgpu-xenos-rb1.so"]
LINUX_STRIP = set(LINUX_FILES)
EXECUTABLES = {"rb1", "rb1-launcher", "rb1.sh", "rb1-medir.sh"}

TOML_COMMON = """\
# Ajustes del port. Editar con el juego cerrado. / Settings of the port. Edit with the game closed.
# Opciones > Pantalla dentro del juego (userdata/display.cfg) tiene prioridad sobre este fichero.
# Options > Screen in the game (userdata/display.cfg) has priority over this file.
fullscreen = true
# Resolucion interna: 1 nativa; 2 o 3 mas nitida si la grafica puede.
# Internal resolution: 1 native; 2 or 3 sharper if the graphics card can.
resolution_scale = 1
# Al abrir el juego, buscar una version nueva en GitHub. / Look for a new version on GitHub.
check_for_updates = true
"""
TOML = {
    "windows": TOML_COMMON + "clear_memory_page_state = true\n",
    "linux": TOML_COMMON,
    "steamos": TOML_COMMON + """\
# 0: alto de la imagen segun la pantalla (1280x800 en la Deck). 720: 16:9 con franjas.
picture_height = 0
# Acompasa el juego con el refresco de la pantalla, para que cada refresco tenga su fotograma.
match_display_refresh = true
""",
}


def readme(package, version):
    path = ROOT / "tools" / "release" / ("LEEME-%s.txt" % package)
    text = path.read_text(encoding="utf-8")
    return text.replace("{version}", version).replace("{repo}", REPO)


def default_strip():
    path = PORT / "tools/portable/llvm-mingw-20260826/llvm-mingw-20260826-ucrt-x86_64/bin/llvm-strip.exe"
    return str(path) if path.exists() else None


def collect(package, args):
    """(path in the package, source file or bytes) of every file."""
    entries = []
    steam = pathlib.Path(args.steamworks)
    if package == "windows":
        build = pathlib.Path(args.win)
        entries += [(name, build / name) for name in WINDOWS_FILES]
        entries.append(("steam_api64.dll", steam / "win64" / "steam_api64.dll"))
    else:
        build = pathlib.Path(args.linux)
        entries += [(name, build / name) for name in LINUX_FILES]
        entries.append(("libsteam_api.so", steam / "linux64" / "libsteam_api.so"))
        entries.append(("rb1.sh", ROOT / "tools" / "rb1.sh"))
        entries.append(("icon.bmp", ROOT / "res" / "icon.bmp"))
        entries.append(("rb1.png", ROOT / "res" / "rb1_512.png"))
        if package == "steamos":
            entries.append(("rb1-medir.sh", ROOT / "tools" / "rb1-medir.sh"))
    for afl in sorted((ROOT / "launcher" / "afl").glob("*.afl")):
        entries.append(("afl/" + afl.name, afl))
    if not args.no_textures:
        # Button styles (PS3, SteamOS) and labels ("Online battle", "Steam Party") of data/.
        for folder in ("buttons", "textures"):
            for path in sorted((ROOT / "data" / folder).rglob("*")):
                if path.is_file():
                    entries.append((folder + "/" + path.relative_to(ROOT / "data" / folder).as_posix(), path))
    version = {"version": args.version, "package": package, "repo": REPO}
    entries.append(("version.json", (json.dumps(version) + "\n").encode()))
    entries.append(("rb1.toml", TOML[package].encode()))
    entries.append(("LEEME.txt", readme(package, args.version).encode()))
    missing = [str(source) for _, source in entries if isinstance(source, pathlib.Path) and not source.is_file()]
    if missing:
        sys.exit("Faltan archivos:\n  " + "\n  ".join(missing))
    return entries


def data_of(name, source, strip, temp):
    if isinstance(source, bytes):
        return source
    if strip and name in LINUX_STRIP:
        temp.mkdir(parents=True, exist_ok=True)
        stripped = temp / name
        subprocess.run([strip, "--strip-unneeded", "-o", str(stripped), str(source)], check=True)
        data = stripped.read_bytes()
        stripped.unlink()
        return data
    return source.read_bytes()


def build(package, args):
    folder = {"windows": "RB1-Windows", "linux": "RB1-Linux", "steamos": "RB1-SteamOS"}[package]
    entries = collect(package, args)
    out = pathlib.Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    temp = out / (".strip-" + package)
    now = time.time()
    if package == "windows":
        archive = out / ("%s-v%s.zip" % (folder, args.version))
        with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for name, source in entries:
                info = zipfile.ZipInfo(folder + "/" + name, time.localtime(now)[:6])
                info.compress_type = zipfile.ZIP_DEFLATED
                info.external_attr = (stat.S_IFREG | 0o644) << 16
                z.writestr(info, data_of(name, source, None, temp))
        with zipfile.ZipFile(archive) as z:
            if z.testzip() is not None:
                sys.exit("ZIP incorrecto: " + str(archive))
            count = len(z.namelist())
    else:
        archive = out / ("%s-v%s.tar.gz" % (folder, args.version))
        with tarfile.open(archive, "w:gz", compresslevel=9) as tar:
            def add_dir(name):
                info = tarfile.TarInfo(name)
                info.type = tarfile.DIRTYPE
                info.mode = 0o755
                info.mtime = now
                tar.addfile(info)
            add_dir(folder)
            add_dir(folder + "/afl")
            add_dir(folder + "/logs")
            for name, source in entries:
                data = data_of(name, source, args.strip, temp)
                info = tarfile.TarInfo(folder + "/" + name)
                info.size = len(data)
                info.mtime = now
                executable = name in EXECUTABLES or name.endswith(".so")
                info.mode = 0o755 if executable else 0o644
                tar.addfile(info, io.BytesIO(data))
        with tarfile.open(archive) as tar:
            members = {m.name: m for m in tar.getmembers()}
            count = sum(1 for m in members.values() if m.isfile())
            for name in EXECUTABLES:
                member = members.get(folder + "/" + name)
                if member and not member.mode & 0o111:
                    sys.exit("Sin permiso de ejecucion: " + member.name)
    if temp.exists():
        temp.rmdir()
    digest = hashlib.sha256(archive.read_bytes()).hexdigest()
    print("%-28s %3d archivos  %6.1f MB  sha256 %s" % (archive.name, count, archive.stat().st_size / 1e6, digest))
    return archive, digest


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--version", required=True)
    parser.add_argument("--win", default=str(ROOT / "out" / "win-release"))
    parser.add_argument("--linux", default=str(ROOT / "out" / "linux-release"))
    parser.add_argument("--out", default=str(ROOT / "out" / "releases"))
    parser.add_argument("--steamworks", default=str(PORT / "tools/portable/steamworks/sdk/redistributable_bin"))
    parser.add_argument("--strip", default=default_strip(), help="llvm-strip for the Linux binaries")
    parser.add_argument("--only", default="windows,linux,steamos")
    parser.add_argument("--no-textures", action="store_true",
                        help="leave out data/buttons and data/textures (the game then uses the Xbox ones)")
    args = parser.parse_args()
    results = [build(package, args) for package in args.only.split(",")]
    sums = pathlib.Path(args.out) / ("SHA256SUMS-v%s.txt" % args.version)
    sums.write_text("".join("%s  %s\n" % (digest, archive.name) for archive, digest in results))


if __name__ == "__main__":
    main()

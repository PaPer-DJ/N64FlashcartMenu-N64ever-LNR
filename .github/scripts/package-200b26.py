"""Assemble the tested menu and the complete standalone SC64 build sources."""
from pathlib import Path
import hashlib
import json
import lzma
import shutil
import struct
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[2]
TAG = "v2.0.0-beta.26"
PREFIX = "N64ever-LNR-" + TAG
DOCS = ROOT / "docs" / TAG
ROM_HASH = "57984099ec8c76d391ef029f15696d330b1bf54df08d1b8818fdcd25161657c4"
SOURCE_HASH = "d783cf01eef4912398b7496a67eb76f9e4c8b2f6614d1a1cf7d6a666b027dae0"
GUIDES = ("LEEME-README.txt", "Manual-N64everLNR.pdf", "GUIA-RAPIDA.pdf")


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def sources(base, tree):
    if digest(base) != SOURCE_HASH:
        raise ValueError("Incorrect v1.5.2 source archive")
    tree.mkdir()
    subprocess.run(["tar", "-xzf", str(base), "-C", str(tree)], check=True)
    subprocess.run(["git", "apply", "--whitespace=nowarn",
                    str(ROOT / "docs/v2.0.0-beta.7/rspq.patch")], cwd=tree, check=True)
    entries = json.loads((DOCS / "source-hashes.json").read_text())
    for name, expected in entries.items():
        dest = tree / name
        if not dest.resolve().is_relative_to(tree):
            raise ValueError(name)
        if not name.startswith("libdragon/"):
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(ROOT / name, dest)
        if digest(dest) != expected:
            raise ValueError("Source mismatch for " + name)
    for name in ("tests/reproduce_200b26.sh", "COMPILAR-BETA26.txt",
                 "RELEASE-NOTES.md", "README.md", "LEEME.txt"):
        shutil.copy2(ROOT / name, tree / name)
    shutil.copyfile(ROOT / "COMPILAR-BETA26.txt", tree / "BUILD-SOURCE.txt")
    shutil.copyfile(DOCS / "pack/LEEME-README.txt", tree / "LEEME-README.txt")
    shutil.copytree(DOCS / "pack/Licenses", tree / "Licenses", dirs_exist_ok=True)
    (tree / "docs" / TAG).mkdir(parents=True, exist_ok=True)
    for name in ("source-hashes.json", "PRUEBAS.txt"):
        shutil.copyfile(DOCS / name, tree / "docs" / TAG / name)
    print("Verified", len(entries), "build and test files")


def restore_rom(tree, stage):
    # Reuse the unchanged DragonFS resources supplied with the pinned sources.
    # The four modules and symbol files are already embedded in the delta.
    rom = bytearray(lzma.decompress((DOCS / "sc64menu.delta.xz").read_bytes()))
    pos = rom.index(b"DragonFS 2.1") - 12
    offset, = struct.unpack_from(">I", rom, pos+8)
    n, strings = struct.unpack_from(">II", rom, pos+offset)
    if n != 2782 or len(rom) != 46497792:
        raise ValueError("Unexpected DragonFS layout")
    for i in range(n):
        _, record, addr, size = struct.unpack_from(">4I", rom, pos+offset+8+i*16)
        start = pos + strings + (record & 0xFFFFF)
        key = rom[start:start+(record >> 20)-1].decode("ascii").lstrip("/")
        if key in {"lnr_ss.dso", "lnr_ss.dso.sym", "lnr_flac.dso", "lnr_flac.dso.sym"}:
            continue
        path = (tree / "filesystem" / key).resolve()
        begin = pos + addr
        if not path.is_relative_to(tree / "filesystem") or path.stat().st_size != size:
            raise ValueError(key)
        if rom[begin:begin+size] != bytes(size):
            raise ValueError("Unexpected occupied range in " + key)
        rom[begin:begin+size] = path.read_bytes()
    if hashlib.sha256(rom).hexdigest() != ROM_HASH:
        raise ValueError("The ROM differs from the tested build")
    (stage / "sc64menu.n64").write_bytes(rom)


def pack(stage, target):
    manifest = stage / "Docs/SHA256SUMS.txt"
    expected = manifest.read_text(encoding="ascii")
    files = sorted(p for p in stage.rglob("*") if p.is_file())
    actual = "".join(f"{digest(p)}  {p.relative_to(stage)}\n" for p in files if p != manifest)
    if actual != expected or len(files) != 108:
        raise ValueError("Unexpected files or checksums in the FULL package")
    with zipfile.ZipFile(target, "x", allowZip64=False) as archive:
        for path in sorted(files, key=lambda p: (p.parent != stage, str(p))):
            if path.is_symlink():
                raise ValueError(path)
            info = zipfile.ZipInfo(path.relative_to(stage).as_posix(), (2026, 12, 30, 2, 0, 0))
            info.create_system = 3
            info.external_attr = (0o100755 if path.suffix == ".sh" else 0o100644) << 16
            archive.writestr(info, path.read_bytes(), compress_type=zipfile.ZIP_DEFLATED,
                             compresslevel=9)
    with zipfile.ZipFile(target) as archive:
        if archive.testzip() or any(archive.read(p.relative_to(stage).as_posix()) != p.read_bytes()
                                    for p in files):
            raise ValueError("Package verification failed")
    print("Verified", len(files), "FULL files including", ROM_HASH)


def main():
    base, out = (Path(arg).resolve() for arg in sys.argv[1:])
    out.mkdir(parents=True, exist_ok=True)
    tree = out / "source"
    stage = out / "stage"
    sources(base / "base.tar.gz", tree)
    shutil.copytree(DOCS / "pack", stage)
    shutil.copyfile(ROOT / "tools/lnr-music/win64/LNR-Music.exe",
                    stage / "Tools/LNR-Music-Converter/LNR-Music.exe")
    restore_rom(tree, stage)
    pack(stage, out / (PREFIX + "-FULL-SC64.zip"))
    for name in GUIDES:
        shutil.copyfile(stage / name, out / name)
    shutil.copyfile(DOCS / "PRUEBAS.txt", out / "PRUEBAS.txt")
    subprocess.run(["tar", "--sort=name", "--owner=0", "--group=0",
                    "--mtime=2026-12-30 01:00:00 UTC", "-czf", str(out / (PREFIX + "-source.tar.gz")),
                    "-C", str(tree), "."], check=True)
    sums = "".join(f"{digest(p)}  {p.name}\n" for p in sorted(out.iterdir()) if p.is_file())
    (out / "SHA256SUMS.txt").write_text(sums)


if __name__ == "__main__":
    main()

#!/usr/bin/env python3
"""Builds the Knulli sysroot: Debian 12 (bookworm) arm64 headers and libraries.

    python3 scripts/knulli/debian-sysroot.py <download dir> <sysroot>

Debian 12's glibc (2.36) is older than Knulli's, so what links against it runs
on Knulli. SDL2 is only linked against: Knulli's own libSDL2 (with its Mali
framebuffer driver) is the one the game loads. Each package is checked against
the SHA-256 Debian's package list gives.
"""

import hashlib
import io
import lzma
import os
import sys
import tarfile
import urllib.request

MIRROR = "https://deb.debian.org/debian"
PACKAGES = [
    "libc6", "libc6-dev", "linux-libc-dev", "libgcc-s1", "libgcc-12-dev", "libstdc++6",
    "libstdc++-12-dev", "libatomic1", "zlib1g", "zlib1g-dev", "libsdl2-2.0-0", "libsdl2-dev",
]


def fetch(url, path):
    if not os.path.exists(path):
        print("download", url.rsplit("/", 1)[1], flush=True)
        with urllib.request.urlopen(url, timeout=120) as response, open(path + ".part", "wb") as out:
            while True:
                chunk = response.read(1 << 20)
                if not chunk:
                    break
                out.write(chunk)
        os.replace(path + ".part", path)
    with open(path, "rb") as f:
        return f.read()


def package_index(downloads):
    raw = lzma.decompress(fetch(f"{MIRROR}/dists/bookworm/main/binary-arm64/Packages.xz",
                                os.path.join(downloads, "Packages.xz")))
    index = {}
    for stanza in raw.decode("utf-8").split("\n\n"):
        fields = {}
        for line in stanza.splitlines():
            if line and not line.startswith(" ") and ": " in line:
                key, value = line.split(": ", 1)
                fields[key] = value
        if "Package" in fields:
            index[fields["Package"]] = fields
    return index


def data_tar(deb):
    """The data.tar.* member of a .deb (an ar archive)."""
    if not deb.startswith(b"!<arch>\n"):
        raise ValueError("not a .deb")
    pos = 8
    while pos < len(deb):
        name = deb[pos:pos + 16].decode().strip().rstrip("/")
        size = int(deb[pos + 48:pos + 58].decode().strip())
        body = deb[pos + 60:pos + 60 + size]
        if name.startswith("data.tar"):
            return name, body
        pos += 60 + size + (size & 1)
    raise ValueError("no data.tar in .deb")


def inside(sysroot, name):
    """The member's path in the sysroot; refuses absolute paths and '..'."""
    name = os.path.normpath(name.lstrip("./") if name.startswith("./") else name)
    if name in (".", "") or os.path.isabs(name) or name.split(os.sep)[0] == "..":
        return None
    return os.path.join(sysroot, name)


def extract(deb, sysroot):
    """Files, folders and links only. A link to an absolute path (/lib/...)
    points inside the sysroot instead of the Mac."""
    name, body = data_tar(deb)
    mode = {"data.tar.xz": "r:xz", "data.tar.gz": "r:gz", "data.tar": "r:"}.get(name)
    if mode is None:
        raise ValueError(f"unsupported {name}")
    with tarfile.open(fileobj=io.BytesIO(body), mode=mode) as tar:
        for member in tar.getmembers():
            if member.name.startswith(("./usr/share/doc", "./usr/share/man", "./usr/share/lintian")):
                continue
            path = inside(sysroot, member.name)
            if path is None:
                continue
            if member.isdir():
                os.makedirs(path, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(path), exist_ok=True)
            if os.path.lexists(path):
                os.remove(path)
            if member.issym():
                target = member.linkname
                if os.path.isabs(target):
                    target = os.path.relpath(os.path.join(sysroot, target.lstrip("/")), os.path.dirname(path))
                os.symlink(target, path)
            elif member.islnk():
                source = inside(sysroot, member.linkname)
                if source and os.path.exists(source):
                    with open(source, "rb") as src, open(path, "wb") as out:
                        out.write(src.read())
            elif member.isfile():
                with tar.extractfile(member) as src, open(path, "wb") as out:
                    out.write(src.read())
                os.chmod(path, member.mode & 0o755)


def main():
    downloads, sysroot = sys.argv[1], sys.argv[2]
    os.makedirs(downloads, exist_ok=True)
    os.makedirs(sysroot, exist_ok=True)
    index = package_index(downloads)
    for package in PACKAGES:
        fields = index[package]
        path = os.path.join(downloads, os.path.basename(fields["Filename"]))
        deb = fetch(f"{MIRROR}/{fields['Filename']}", path)
        if hashlib.sha256(deb).hexdigest() != fields["SHA256"]:
            os.remove(path)
            raise SystemExit(f"{package}: SHA-256 mismatch")
        extract(deb, sysroot)
        print(f"{package} {fields['Version']}", flush=True)


if __name__ == "__main__":
    main()

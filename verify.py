"""Check linked x86 function bodies against a user's Hitman 2 v1.01 PC files."""

import argparse
from dataclasses import dataclass
import gzip
from hashlib import sha256
from pathlib import Path
import re
import struct
import sys
import zlib


ROOT = Path(__file__).resolve().parent


@dataclass(frozen=True)
class Target:
    image: str
    table: str
    base: int
    count: int
    text_sha256: str
    table_sha256: str


GAME = Target("hitman2.exe", "hitman2", 0x400000, 17146,
              "f3e584d4029c06b0a4ce8f02b73d547fe2afa4f140aba8cbe21be8032b19c26f",
              "b3a58451ab9e0cfa662d6e01e207a1db2fd65364e75bd105f9ce818f74feb672")
RENDERER = Target("RenderD3D.dll", "render-d3d", 0x10000000, 1307,
                  "9e6eaa71b09e995a8396149eadf617d62faab4ed18f58fcb8f7844035529856b",
                  "c7b9e2cbda702bd4eba350b255023c0c3c1562e7229b37a1035276269d83f939")


def read_text(path, target):
    """Read the virtual .text extent, excluding on-disk alignment bytes."""
    data = path.read_bytes()
    if data[:2] != b"MZ" or len(data) < 64:
        raise ValueError(f"{path} is not a Windows executable")
    pe, = struct.unpack_from("<I", data, 60)
    if data[pe:pe + 4] != b"PE\0\0":
        raise ValueError(f"{path} has no PE header")
    machine, count, size, flags, magic = struct.unpack_from("<HH12xHHH", data, pe + 4)
    if machine != 0x14C or magic != 0x10B or bool(flags & 0x2000) != (target == RENDERER):
        raise ValueError(f"{path} is not the expected x86 image for {target.image}")
    base, = struct.unpack_from("<I", data, pe + 24 + 28)
    if base != target.base:
        raise ValueError(f"{path} has an unexpected image base 0x{base:x}")
    for i in range(count):
        name, length, rva, raw, offset = struct.unpack_from("<8sIIII", data, pe + 24 + size + 40 * i)
        if name.startswith(b"UPX"):
            raise ValueError(f"{path} is UPX-packed. Unpack a copy first.")
        if name.rstrip(b"\0") == b".text":
            if not 0 < length <= raw or offset + raw > len(data):
                raise ValueError(f"{path} has an invalid or truncated .text section")
            return base + rva, data[offset:offset + length]
    raise ValueError(f"{path} has no .text section")


def adjusted_body(original, va, operands):
    """Compute every expected byte, including the precise link-time operands."""
    body = bytearray(original)
    end = 0
    for field in operands.split():
        match = re.fullmatch(r"([0-9a-f]+)([AR])([0-9a-f]+)", field)
        if not match:
            raise ValueError(f"Invalid relocation {field}")
        offset, kind, address = match.groups()
        offset, address = int(offset, 16), int(address, 16)
        if offset < end or offset + 4 > len(body):
            raise ValueError(f"Invalid relocation position at 0x{va + offset:x}")
        end = offset + 4
        if kind == "R":
            address = (address - (va + end)) & 0xffffffff
        struct.pack_into("<I", body, offset, address)
    return body


def verify(target, reference, build_dir):
    base, retail = read_text(reference, target)
    if sha256(retail).hexdigest() != target.text_sha256:
        raise ValueError(f"{reference} has the wrong .text SHA-256. Use the original PC v1.01 files.")
    linked_base, linked = read_text(build_dir / target.image, target)
    table = ROOT / "verification" / (target.table + ".tsv.gz")
    rows = gzip.decompress(table.read_bytes())
    if sha256(rows).hexdigest() != target.table_sha256:
        raise ValueError(f"Verification table has changed. Restore {table.name}.")

    # A few functions have more than one span. Count each function only once.
    functions, changed, failures = set(), set(), set()
    for row in rows.decode("utf-8").splitlines():
        entry, source, dest, length, name, fixups = row.split("\t")
        address, va, n = int(source, 16), int(dest, 16), int(length)
        functions.add(entry)
        a, b = address - base, va - linked_base
        if a < 0 or a + n > len(retail) or b < 0 or b + n > len(linked):
            raise ValueError(f"Mapped span at 0x{address:x} or 0x{va:x} is outside .text")
        original, candidate = retail[a:a + n], linked[b:b + n]
        if candidate != original:
            changed.add(entry)
        expected = adjusted_body(original, va, fixups)
        if expected != candidate:
            if entry not in failures and len(failures) < 10:
                pos = next(i for i in range(n) if expected[i] != candidate[i])
                print(f"  {name} (0x{entry})  retail 0x{address+pos:x}  linked 0x{va+pos:x}"
                      f"  expected {expected[pos]:02x}, got {candidate[pos]:02x}")
            failures.add(entry)
    if len(functions) != target.count:
        raise ValueError(f"Expected {target.count} functions in {table.name}")
    print(f"{target.image}  {len(functions - failures):,}/{target.count:,} mapped functions match"
          f"  ({len(functions - changed):,} identical before relocation)")
    return not failures


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--exe", type=Path, help="original v1.01 EXE, unpacked with UPX")
    parser.add_argument("--dll", type=Path, help="original v1.01 RenderD3D.dll")
    parser.add_argument("--build-dir", type=Path, default=ROOT / "build", help="directory with the rebuilt files")
    args = parser.parse_args()
    if not (args.exe or args.dll):
        parser.error("provide --exe and/or --dll with paths to your reference files")
    passed = True
    for target, path in [(GAME, args.exe), (RENDERER, args.dll)]:
        if path is None:
            continue
        try:
            if not verify(target, path, args.build_dir):
                passed = False
        except (OSError, EOFError, ValueError, struct.error, zlib.error) as error:
            print(f"{target.image} verification failed: {error}", file=sys.stderr)
            passed = False
    return 0 if passed else 1


if __name__ == "__main__":
    sys.exit(main())

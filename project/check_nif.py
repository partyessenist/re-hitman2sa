"""Check a full retail-format DumpNifLib file against the C++ registrations."""

import argparse
import hashlib
from pathlib import Path
import re
import struct
import sys


SRC = Path(__file__).resolve().parents[1] / "src"


def declarations():
    # Keep one source of truth for aliases, spelling and inherited slot order.
    owners, local, parents = {}, {}, {}
    for rel in ("engine/ScriptInterfaces/scriptfactory.cpp", "hitman2/_HM2_interfaces/hm2scriptfactory.cpp"):
        source = (SRC / rel).read_text(encoding="utf-8")
        for name, owner in re.findall(r'X\("(\w+)",\s*(\w+)\)', source):
            owners[name.lower()] = owner

    call = re.compile(r'REGISTER_SCRIPT_CALL\(\w+,\s*"(\w+)",\s*"([^"]*)",\s*"([^"]*)"\);')
    for path in SRC.rglob("*_if.cpp"):
        source = path.read_text(encoding="utf-8")
        definition = re.search(r"void (\w+)::addMethodDefinitions\(", source)
        if not definition:
            continue
        owner = definition[1]
        local[owner] = call.findall(source)
        if len(local[owner]) != source.count("REGISTER_SCRIPT_CALL("):
            raise ValueError(f"Unrecognized registration in {path}")
        parent = re.search(r"(\w+)::addMethodDefinitions\(methods\);", source)
        if parent:
            parents[owner] = parent[1]

    if len(owners) != 18 or set(owners.values()) != set(local) or sum(map(len, local.values())) != 469:
        raise ValueError("Expected 18 game interfaces and 469 local slots")
    result = {}
    for name, owner in owners.items():
        slots = result[name] = []
        seen = set()
        while owner:
            if owner in seen:
                raise ValueError(f"Circular inheritance in {name}")
            seen.add(owner)
            slots.extend(local[owner])
            owner = parents.get(owner)
    return result


def check(data):
    expected = declarations()
    pos = 16

    def word():
        nonlocal pos
        value, = struct.unpack_from("<I", data, pos)
        pos += 4
        return value

    def string():
        nonlocal pos
        end = data.index(b"\0", pos)
        value = data[pos:end].decode("ascii")
        pos = end + 1
        return value

    def signature(where):
        text, width, count = string(), word(), word()
        fields = text.split(",") if text else []
        if count != len(fields):
            raise ValueError(f"{where} has the wrong number of type indices")
        total = 0
        for field in fields:
            index = word()
            tokens = field.split()
            if index >= len(types) or len(tokens) != 2 or tokens[0].lower() != types[index][0].lower():
                raise ValueError(f"{where} has an incorrect type index for {field}")
            total += types[index][1]
        if total != width:
            raise ValueError(f"{where} has an incorrect byte count")
        return text

    if word() != 30:
        raise ValueError("Expected the retail v1.01 type registry")
    types = []
    for _ in range(30):
        name = string()
        _, _, width, _, handle = (word() for _ in range(5))
        if handle not in (0, 1):
            raise ValueError(f"Invalid handle marker for {name}")
        if handle:
            for _ in range(4):
                string()
        types.append((name, width))

    builtins = {"string": 12, "usertype": 4}
    count = 0
    for name, _ in types:
        key = name.lower()
        methods = expected.pop(key, None)
        size = len(methods) if methods is not None else builtins.pop(key, None)
        if word() != int(size is not None):
            raise ValueError(f"Unexpected factory marker for {name}")
        if size is None:
            continue
        actual = word()
        if actual != size:
            raise ValueError(f"{name} has {actual} methods, expected {size}. Use the --full-nif EXE.")
        for i in range(size):
            where = f"{name}[{i}]"
            if word() != i:
                raise ValueError(f"Wrong slot at {where}")
            method = string(), signature(where), signature(where)
            if methods is not None and method != methods[i]:
                raise ValueError(f"{where} differs from its declaration in the source")
            count += 1
    if expected or builtins or count != 968 or pos != len(data):
        raise ValueError("Incomplete library or unexpected trailing bytes")
    if hashlib.md5(data[16:], usedforsecurity=False).digest() != data[:16]:
        raise ValueError("Registry checksum mismatch")
    print("Verified 952 game method records across 18 interfaces, 16 built-ins and the registry checksum.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path, help="NIL file written by the --full-nif EXE")
    try:
        check(parser.parse_args().file.read_bytes())
    except (OSError, ValueError, struct.error) as error:
        sys.exit(f"NIF check failed: {error}")

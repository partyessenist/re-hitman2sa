"""Assemble the original library search order with VC6 LIB and LINK."""

from pathlib import Path
import shutil
import struct
import subprocess


PROJECT = Path(__file__).resolve().parent
SRC = PROJECT.parent / "src"


def response(path, args):
    text = "".join(subprocess.list2cmdline([str(arg)]) + "\n" for arg in args)
    path.write_text(text, encoding="mbcs")
    return "@" + path.name


def archive_inputs(tc, inputs):
    direct, libraries = [], {}
    for unit in inputs:
        if unit.group == "objects":
            direct.append(unit.obj)
        else:
            libraries.setdefault(unit.group, []).append(unit.obj)
    for name, members in libraries.items():
        cmd = ["/nologo", "/machine:ix86", "/brepro", "/out:" + name, *members]
        tc.run("lib.exe", [response(tc.out / (name + ".rsp"), cmd)], log=tc.out / (name + ".log"))
    return direct, list(libraries)


def import_library(tc, definition, name):
    tc.run("lib.exe", ["/nologo", "/machine:ix86", "/link50compat", "/brepro",
                       "/def:" + str(definition), "/out:" + name + ".lib"], log=tc.out / (name + ".log"))


def exports(obj):
    # __declspec(dllexport) goes into the COFF .drectve section.
    data = obj.read_bytes()
    count = struct.unpack_from("<H", data, 2)[0]
    for i in range(count):
        name, size, offset = struct.unpack_from("<8s8xII", data, 20 + i * 40)
        if name != b".drectve":
            continue
        for arg in data[offset:offset + size].split():
            if arg.upper().startswith(b"/EXPORT:"):
                symbol, _, kind = arg[8:].decode("ascii").partition(",")
                if kind not in ("", "DATA"):
                    raise ValueError(f"Unknown export {arg!r} in {obj}")
                yield symbol.removeprefix("_"), kind


def newline_alias(path):
    # VC6 inline assembly cannot spell a compiler-generated literal name.
    # This empty COFF section binds a weak external to the pooled newline.
    alias = b"_g_sysComNewline\0"
    target = b"??_C@_01BJG@?6?$AA@\0"
    names = struct.pack("<I", 4 + len(alias) + len(target)) + alias + target
    header = struct.pack("<HHIIIHH", 0x14C, 1, 0, 60, 3, 0, 0)
    section = struct.pack("<8sIIIIIIHHI", b".text", 0, 0, 0, 60, 0, 0, 0, 0, 0x60000020)
    weak = struct.pack("<IIIhHBB", 0, 4, 0, 0, 0, 105, 1)
    binding = struct.pack("<II10x", 2, 3)
    external = struct.pack("<IIIhHBB", 0, 4 + len(alias), 0, 0, 0, 2, 0)
    path.write_bytes(header + section + weak + binding + external + names)


def game(tc, inputs, paths, icon):
    direct, libraries = archive_inputs(tc, inputs)
    for name in ("eax", "p5dll"):
        import_library(tc, PROJECT / (name + ".def"), name)

    # NAME keeps LIB from applying a DLL directive to the executable.
    symbols = dict(entry for unit in inputs for entry in exports(unit.obj))
    lines = ["NAME hitman2.exe", "EXPORTS"]
    for name, kind in sorted(symbols.items()):
        lines.append("    " + name + (" DATA" if kind else ""))
    definition = tc.out / "hitman2.def"
    definition.write_text("\n".join(lines) + "\n", encoding="ascii")
    import_library(tc, definition, "hitman2")
    newline_alias(tc.out / "syscom-newline.obj")

    flags = ["/fo", "hitman2.res"]
    if icon:
        shutil.copyfile(icon, tc.out / "Hitman2.ico")
        flags += ["/d", "REH2_ORIGINAL_ICON", "/i", str(tc.out)]
    tc.run("rc.exe", [*flags, SRC / "hitman2/hitman2.rc"])

    sdk = paths["dx8"] / "lib"
    libs = ["GDI32.LIB", "USER32.LIB", "ADVAPI32.LIB", "eax.lib", "p5dll.lib",
            "LIBC.LIB", "KERNEL32.LIB", "nifregistry.lib", sdk / "dsound.lib",
            "vorbis.lib", "ogg.lib", "dieselpower.lib", "zstdlib.lib", sdk / "dxguid.lib",
            sdk / "dinput8.lib", "diformat.lib", "zlib.lib", "sdl_module.lib", "sdl_engine.lib",
            "sdl_runtime.lib", "sdl_shared.lib", "soundengine.lib", "expat.lib", "drawing.lib",
            "OLDNAMES.LIB"]
    if not set(libraries).issubset(libs):
        raise ValueError("An engine library is missing from the game link")
    return ["/subsystem:windows", "/opt:icf,3", "hitman2.exp", "hitman2.res",
            *direct, "syscom-newline.obj", *libs]


def renderer(tc, inputs, paths):
    import_library(tc, PROJECT / "hitman2.def", "hitman2")
    direct, libraries = archive_inputs(tc, inputs)
    owner, = [unit.obj for unit in inputs if unit.source.name == "RenderD3D.cpp"]
    tc.run("lib.exe", ["/nologo", "/machine:ix86", "/brepro", "/def", "/name:RenderD3D.dll",
                       "/out:RenderD3D.lib", owner], log=tc.out / "exports.log")
    sdk = paths["dx8"] / "lib"
    return ["/dll", "/opt:icf", "RenderD3D.exp", *direct, "user32.lib", "gdi32.lib",
            sdk / "d3d8.lib", sdk / "d3dx8.lib", sdk / "dxerr8.lib", "hitman2.lib",
            *libraries, "LIBC.LIB", "OLDNAMES.LIB", "kernel32.lib"]


def build(tc, inputs, paths, icon):
    if tc.target == "hitman2":
        name = "hitman2.exe"
        args = game(tc, inputs, paths, icon)
    else:
        name = "RenderD3D.dll"
        args = renderer(tc, inputs, paths)
    print(f"Linking {name}", flush=True)
    cmd = ["/nologo", "/brepro", "/nodefaultlib", "/opt:ref", "/incremental:no",
           "/machine:ix86", "/map:" + Path(name).stem + ".map", "/out:" + name, *args]
    tc.run("link.exe", [response(tc.out / "link.rsp", cmd)], log=tc.out / "link.log")
    (tc.out / name).replace(tc.out.parent / name)

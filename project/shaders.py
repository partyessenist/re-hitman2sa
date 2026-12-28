"""Build the renderer's VS 1.1 and PS 1.0 programs with DirectX 8 debug information."""

from pathlib import Path
import re
import struct
import subprocess


def legacy_debug(program, source):
    """Preserve the SDK instruction stream and regenerate source-level comments.

    SDK 0.91 emits an assembler banner, FILE, and one LINE per instruction.
    The game uses FILE, a LINE for each physical line through EOF and another
    for each statement. Treat the register legend's semicolon comments as
    statements. For block comments, emit an extra start marker and skip the closing
    line. Both conventions are provisional reconstructions of the debug info.
    """
    version, = struct.unpack_from("<I", program)
    if version not in (0xFFFE0101, 0xFFFF0100):
        raise ValueError("Expected VS 1.1 or PS 1.0")
    out = bytearray(program[:4])
    pos = 4
    lines = source.split("\n")
    line = 0

    def advance(stop):
        nonlocal line
        if not line <= stop <= len(lines):
            raise ValueError("Unexpected shader line number")
        while line < stop:
            line += 1
            marker = struct.pack("<I4sI", 0x2FFFE, b"LINE", line)
            text = lines[line - 1].strip()
            if not text.endswith("*/"):
                out.extend(marker)
            if text.startswith((";", "/*")):
                out.extend(marker)

    while pos < len(program):
        token, = struct.unpack_from("<I", program, pos)
        if token == 0xFFFF:
            if pos + 4 != len(program):
                raise ValueError("Trailing shader data")
            advance(len(lines))
            out.extend(program[pos:])
            return out
        if token & 0xFFFF == 0xFFFE:
            end = pos + 4 + 4 * (token >> 16)
            comment = program[pos + 4:end]
            if comment.startswith(b"LINE"):
                advance(struct.unpack_from("<I", comment, 4)[0])
            elif comment.startswith(b"D3DX8 Shader Assembler Version "):
                pos = end
                continue
        else:
            # Shader parameters have bit 31 set. Keep the whole instruction.
            end = pos + 4
            while end < len(program) and program[end + 3] & 0x80:
                end += 4
        out.extend(program[pos:end])
        pos = end
    raise ValueError("Missing shader end token")


def assemble(run, root, directory):
    sources = {
        "g_shaderProgram": "vsmps.vsh",
        "g_shaderMpsDp3": "vsmpsdp3.vsh",
        "g_shaderPsDp3": "psdp3.psh",
        "g_shaderPsBeml": "psbeml.vsh",
    }
    directory.mkdir(exist_ok=True, parents=True)
    driver = directory / "assemble_vsh.exe"
    src = Path(__file__).with_name("assemble_vsh.cpp")
    run("cl.exe", ["/nologo", "/MT", src, "/Fo" + str(driver.with_suffix(".obj")),
                   "/Fe" + str(driver), "d3dx8.lib", "d3d8.lib", "user32.lib", "gdi32.lib",
                   "winmm.lib", "advapi32.lib"], log=driver.with_suffix(".log"))

    programs = {}
    for symbol, name in sources.items():
        shader = root / "src/engine/drawing/_d3d/Shaders" / name
        relative = ".\\" + shader.parent.name + "\\" + shader.name
        source = shader.read_text(encoding="ascii")
        # SDK 0.91 rejects block comments. Preserve the physical line numbers.
        prepared = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), source, flags=re.S)
        path = directory / relative
        path.parent.mkdir(exist_ok=True)
        path.write_text(prepared, encoding="ascii")
        result = subprocess.run([str(driver), relative], cwd=directory, stdout=subprocess.PIPE)
        if result.returncode:
            raise ValueError(f"Could not assemble {shader}")
        programs[symbol] = legacy_debug(result.stdout, source)

    includes = directory / "include"
    includes.mkdir(exist_ok=True)
    with (includes / "shaders.h").open("w", encoding="ascii") as output:
        print("// Generated from shader sources with D3DXAssembleShaderFromFile.", file=output)
        for symbol, program in programs.items():
            print(f"DWORD {symbol}[] = {{", file=output)
            for pos in range(0, len(program), 32):
                values = struct.iter_unpack("<I", program[pos:pos + 32])
                print("    " + " ".join(f"0x{value:08x}," for value, in values), file=output)
            print("};", file=output)

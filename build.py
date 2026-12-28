"""Build the game and Direct3D 8 renderer with the 32-bit Visual C++ 6.0 tools."""

import argparse
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time

from project import link, shaders


ROOT = Path(__file__).resolve().parent
PROJECT = ROOT / "project"
SRC = ROOT / "src"
BUILD = ROOT / "build"
SETTINGS = ROOT / "local.json"
TARGETS = {"hitman2": "hitman2.exe", "render-d3d": "RenderD3D.dll"}
PREFIX = {"hitman2": "engine/target.h", "render-d3d": "engine/drawing/_d3d/RenderD3DPch.h"}
DEFAULT_FLAGS = "/O2 /Ob1 /G6 /Gy /GX"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def locate(root, *choices):
    for part in choices:
        path = root / part
        if path.is_file():
            return path.resolve()
    raise ValueError(f"Missing {choices[0]} under {root}")


def backend(path):
    if path.is_file() and path.name.lower() == "c2.dll":
        return path.resolve()
    return locate(path, "bin/c2.dll", "vc98/bin/c2.dll", "c2.dll")


def configure(args):
    vc = args.vc6.resolve()
    if vc.name.lower() == "vc98":
        vc = vc.parent
    paths = dict(vc6=vc, dx8=args.dx8.resolve(),
                 sp5=backend(args.sp5 or vc / "VC98"), pack=backend(args.processor_pack))
    validate(paths)
    SETTINGS.write_text(json.dumps({k: str(v) for k, v in paths.items()}, indent=2) + "\n", encoding="utf-8")
    print(f"Saved {SETTINGS.name}. Run python build.py to build both targets.")


def validate(paths):
    vc = paths["vc6"] / "VC98"
    for tool in ("cl.exe", "link.exe", "lib.exe", "c1.dll", "c1xx.dll"):
        locate(vc / "Bin", tool)
    locate(paths["vc6"] / "Common/MSDev98/Bin", "rc.exe")
    for item in ("Include/windows.h", "Lib/libc.lib", "Lib/libcmt.lib", "Lib/oldnames.lib"):
        locate(vc, item)
    for item in ("include/d3d8.h", "include/d3dx8.h", "lib/d3d8.lib", "lib/d3dx8.lib",
                 "lib/dxerr8.lib", "lib/dsound.lib", "lib/dinput8.lib", "lib/dxguid.lib"):
        locate(paths["dx8"], item)
    for key, version, expected in (
        ("sp5", "SP5", "d50100ac2380d58f3f6f756961fb1319d35f5248e5fa6cafb866ca657e5dda4a"),
        ("pack", "Processor Pack 9044", "6c8e3988a5ccd69a9f9829b5c7512848d71c018b8d24be3928d7b00b5f79f231"),
    ):
        if digest(paths[key]) != expected:
            print(f"Warning: {paths[key]} differs from the tested {version} C2.DLL.", file=sys.stderr)


@dataclass(frozen=True)
class Unit:
    source: Path
    obj: Path
    group: str
    flags: tuple
    pch: str
    through: str
    preprocess: bool


def units(target, out, paths, full_nif=False):
    group = None
    for line in (PROJECT / (target + ".txt")).read_text(encoding="utf-8").splitlines():
        if not line or line.startswith("#"):
            continue
        if line.startswith("[") and line.endswith("]"):
            group = line[1:-1]
            continue
        spec, _, options = line.partition("|")
        name, *modes = spec.split()
        compiler = paths["pack"]
        pch = through = ""
        preprocess = False
        for mode in modes:
            if mode == "@sp5":
                compiler = paths["sp5"]
            elif mode == "@pch":
                pch = PREFIX[target]
            elif mode == "@preprocess":
                preprocess = True
            elif mode.startswith("@through="):
                through = mode.split("=", 1)[1]
            else:
                raise ValueError(f"Unknown build option in {line}")
        flags = ["/nologo", "/c", "/B2" + str(compiler)]
        if full_nif:
            flags.append("/DREH2_FULL_NIF")
        flags += [f.format(dx8=paths["dx8"], shaders=out / "shaders/include")
                  for f in (options or DEFAULT_FLAGS).split()]
        obj = (out / "obj" / name).with_suffix(".obj")
        yield Unit(SRC / name, obj, group, tuple(flags), pch, through, preprocess)


class Toolchain:
    def __init__(self, target, paths, full_nif=False):
        self.target = target
        self.full_nif = full_nif
        self.out = (BUILD / "full-nif" if full_nif else BUILD) / target
        self.out.mkdir(parents=True, exist_ok=True)
        vc = paths["vc6"] / "VC98"
        dx = paths["dx8"]
        self.bin = vc / "Bin"
        self.common = paths["vc6"] / "Common/MSDev98/Bin"
        self.includes = [SRC]
        if target == "hitman2":
            ogg = SRC / "third_party/ogg"
            self.includes += [ogg / "libogg-1.0/include", ogg / "libvorbis-1.0rc3/lib",
                              ogg / "libvorbis-1.0rc3/include"]
        self.includes += [vc / "ATL/Include", vc / "Include", vc / "MFC/Include"]
        libs = [vc / "Lib", vc / "MFC/Lib"]
        if target == "render-d3d":
            self.includes.append(dx / "include")
            libs.append(dx / "lib")
        self.env = os.environ.copy()
        for key in ("CL", "_CL_", "LINK", "_LINK_", "LIBPATH"):
            self.env.pop(key, None)
        self.env.update(PATH=os.pathsep.join([str(self.bin), str(self.common), self.env["PATH"]]),
                        INCLUDE=os.pathsep.join(self.input_path(p) for p in self.includes),
                        LIB=os.pathsep.join(map(str, libs)))

    def input_path(self, path):
        # Absolute source paths change the order of VC6 adjustor thunks.
        return os.path.relpath(path, self.out) if path.is_relative_to(ROOT) else str(path)

    def run(self, tool, args, *, log=None, output=None):
        directory = self.common if tool.lower() == "rc.exe" else self.bin
        cmd = [directory / tool, *args]
        stderr = subprocess.PIPE if output else subprocess.STDOUT
        for attempt in range(3):
            result = subprocess.run(cmd, env=self.env, cwd=self.out,
                                    stdout=subprocess.PIPE, stderr=stderr)
            messages = result.stderr if output else result.stdout
            if result.returncode == 0 or b"C1083" not in messages or b"Permission denied" not in messages:
                break
            time.sleep(0.15)
        if log:
            log.write_bytes(messages)
        if result.returncode:
            diagnostic = messages.decode("mbcs", "replace")
            if log and len(diagnostic) > 4000:
                diagnostic = "\n".join(line for line in diagnostic.splitlines() if "error" in line.lower()) or diagnostic[-2000:]
            details = f" (see {log})" if log else ""
            raise RuntimeError(f"{tool} exited with code {result.returncode}{details}\n{diagnostic}")
        if output:
            output.write_bytes(result.stdout)
        if not log and messages.strip():
            print(messages.decode("mbcs", "replace").rstrip())

    def shared_inputs(self, paths):
        # Account for macro includes and SDK changes without relying on a
        # modern compiler dependency scanner. Included .c files count too.
        files = {Path(__file__), PROJECT / "shaders.py", paths["sp5"], paths["pack"],
                 self.bin / "CL.EXE", self.bin / "C1.DLL", self.bin / "C1XX.DLL"}
        for root in {paths["dx8"] / "include", self.out / "shaders/include", *self.includes}:
            if root != SRC and root.is_relative_to(SRC):
                continue
            files.update(p for p in root.rglob("*") if p.is_file() and p.suffix.lower() != ".cpp")
        h = hashlib.sha256()
        for file in sorted(files):
            h.update(str(file).encode())
            h.update(digest(file).encode())
        return h.hexdigest()

    def compile(self, paths, jobs, rebuild):
        sources = list(units(self.target, self.out, paths, self.full_nif))
        if len({s.obj for s in sources}) != len(sources):
            raise ValueError("Duplicate object path")
        streams = [s.source.stem for s in sources if s.preprocess]
        if len(set(streams)) != len(streams):
            raise ValueError("Duplicate preprocessor output path")
        if self.target == "render-d3d":
            shaders.assemble(self.run, ROOT, self.out / "shaders")

        cache = self.out / "objects.json"
        previous = json.loads(cache.read_text()) if not rebuild and cache.exists() else {}
        shared = self.shared_inputs(paths)
        current, prefixes, tasks = {}, {}, []
        for unit in sources:
            name = unit.source.relative_to(SRC).as_posix()
            fingerprint = hashlib.sha256((shared + repr(unit) + digest(unit.source)).encode()).hexdigest()
            if unit.obj.is_file() and previous.get(name) == [fingerprint, digest(unit.obj)]:
                current[name] = previous[name]
                continue
            unit.obj.parent.mkdir(parents=True, exist_ok=True)
            flags = list(unit.flags)
            if unit.pch:
                key = unit.flags, unit.pch
                if key not in prefixes:
                    # VC6 may retain old file IDs when overwriting a prefix.
                    path = self.out / f"prefix{len(prefixes)}.pch"
                    path.unlink(missing_ok=True)
                    prefix = flags + ["/FI" + unit.pch, "/Fp" + str(path)]
                    self.run("cl.exe", [*prefix, "/TP", "/Yc" + unit.pch,
                                        "/Fo" + str(path.with_suffix(".obj")), self.input_path(SRC / unit.pch)],
                             log=path.with_suffix(".log"))
                    prefixes[key] = prefix
                flags = prefixes[key] + ["/Yu" + unit.pch]
            tasks.append((unit, name, fingerprint, flags))

        print(f"{self.target}: compiling {len(tasks)} of {len(sources)} sources", flush=True)
        with ThreadPoolExecutor(max_workers=jobs) as pool:
            for i, (name, entry) in enumerate(pool.map(self.compile_one, tasks), 1):
                current[name] = entry
                if i % 50 == 0:
                    print(f"  {i}/{len(tasks)}", flush=True)
        cache.write_text(json.dumps(current, indent=2) + "\n")
        return sources

    def compile_one(self, task):
        unit, name, fingerprint, flags = task
        obj = unit.obj
        log = obj.with_suffix(".log")
        prefix = obj.with_suffix(".pch")
        seed = obj.with_suffix(".seed.obj")
        # A private /Yc pass preserves macros and includes up to /Yu.
        # Automatic /YX prefixes must also start fresh on each compile.
        if unit.through or any(f.startswith("/YX") for f in flags):
            prefix.unlink(missing_ok=True)
            flags += ["/Fp" + str(prefix)]
        source = self.input_path(unit.source)
        try:
            if unit.preprocess:
                # The path strings in VC6's preprocessor output can reorder the
                # multiple-inheritance thunks in doors.cpp. /EP drops #line paths.
                stream = self.out / (unit.source.stem + ".i")
                prep = [*unit.flags, "/EP"]
                if unit.pch:
                    prep.append("/FI" + unit.pch)
                self.run("cl.exe", [*prep, source], log=stream.with_suffix(".prep.log"), output=stream)
                source = stream.name
                flags += ["/TP"]
            if unit.through:
                self.run("cl.exe", [*flags, "/Yc" + unit.through, "/Fo" + str(seed), source], log=log)
                flags += ["/Yu" + unit.through]
            self.run("cl.exe", [*flags, "/Fo" + str(obj), source], log=log)
        finally:
            prefix.unlink(missing_ok=True)
            seed.unlink(missing_ok=True)
        return name, [fingerprint, digest(obj)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", nargs="?", choices=["configure", "all", *TARGETS], default="all")
    parser.add_argument("--vc6", type=Path, help="VC6 installation containing VC98 and Common")
    parser.add_argument("--dx8", type=Path, help="DirectX 8 SDK root containing include and lib")
    parser.add_argument("--processor-pack", type=Path, help="Processor Pack 9044 C2.DLL or its directory")
    parser.add_argument("--sp5", type=Path, help="plain SP5 C2.DLL if VC98/Bin has already been updated")
    parser.add_argument("--jobs", "-j", type=int, default=min(8, os.cpu_count() or 1))
    parser.add_argument("--rebuild", action="store_true", help="ignore the object cache and compile all inputs")
    parser.add_argument("--icon", type=Path, help="optional .ico file to embed in the EXE")
    parser.add_argument("--full-nif", action="store_true",
                        help="build a separate game EXE with full DumpNifLib metadata")
    args = parser.parse_args()
    if args.full_nif:
        if args.target not in ("all", "hitman2"):
            parser.error("--full-nif is a game build option")
        args.target = "hitman2"
    if args.target == "configure":
        if not (args.vc6 and args.dx8 and args.processor_pack):
            parser.error("configure requires --vc6, --processor-pack and --dx8")
        return configure(args)
    if args.vc6 or args.dx8 or args.processor_pack or args.sp5:
        parser.error("use the configure command to change toolchain paths")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    if not SETTINGS.is_file():
        parser.error("run python build.py configure --vc6 ... --processor-pack ... --dx8 ... first")
    saved = json.loads(SETTINGS.read_text(encoding="utf-8"))
    keys = ("vc6", "dx8", "sp5", "pack")
    if not isinstance(saved, dict) or not all(isinstance(saved.get(k), str) for k in keys):
        parser.error("invalid local.json, run python build.py configure again")
    paths = {k: Path(saved[k]) for k in keys}
    validate(paths)
    for target in TARGETS if args.target == "all" else [args.target]:
        toolchain = Toolchain(target, paths, args.full_nif)
        inputs = toolchain.compile(paths, args.jobs, args.rebuild)
        link.build(toolchain, inputs, paths, args.icon)
        result = toolchain.out.parent / TARGETS[target]
        print(f"{result.relative_to(ROOT)}  SHA-256 {digest(result)}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError, RuntimeError, KeyError) as error:
        sys.exit(f"Build failed: {error}")

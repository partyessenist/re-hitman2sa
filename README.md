# Hitman 2: Silent Assassin v1.01 for PC

This is an educational AI-assisted source reconstruction of the Windows game executable (`hitman2.exe`) and its Direct3D 8 renderer (`RenderD3D.dll`). Both build from source without reading any game binaries.

The decompilation used the v1.01 PC executable and renderer, an earlier press copy (prototype) executable, and debug information from US PS2 v1.01 (`SLUS_203.74`). The PS2 information helped recover names, types and source organization. The Windows binaries determine PC behavior, structure layout and code generation. Some names and types remain provisional.

SDL scripts decompiled sources are also available (no compiler in this repo).

**No game assets are included.** You need a legitimate v1.01 PC copy to run the game. Supply your own compiler and SDK. The original game binaries and icon are excluded.

## Build on Windows

Use Python 3.10 or later and the following x86 tools. The scripts use the Python standard library and invoke the Microsoft tools directly.

| Requirement | Tested configuration |
| --- | --- |
| [Visual C++ 6.0 Professional](https://archive.org/details/X04-58170) with [Service Pack 5](https://archive.org/details/vs6sp5) (`vs6sp5.exe`) | `CL.EXE` 12.00.8804, `C2.DLL` 12.00.8966 and `LINK.EXE` 6.00.8447 |
| [Visual C++ Processor Pack for SP5](https://archive.org/details/vcpp5) (`vcpp5.exe`) | `C2.DLL` 13.00.9044 |
| [DirectX 8 SDK](https://archive.org/details/dx8sdk) (`dx8sdk.exe`) | Headers and x86 libraries including `D3D8.LIB`, `D3DX8.LIB` and `DXERR8.LIB` |

Keep both versions of `C2.DLL` available. Most files need the Processor Pack backend. Two game files use the stock SP5 backend. The driver selects the appropriate version per source file without changing your installation.

Run the following from the source directory, replacing the example paths with your own.

```powershell
python build.py configure --vc6 "..\VC6" --processor-pack "..\ProcessorPack\Bin\C2.dll" --dx8 "..\DirectX8"
python build.py
```

- `--vc6` points to the directory containing `VC98` and `Common`. The `VC98` directory itself also works.
- `--processor-pack` accepts the 9044 DLL, its directory or a directory containing `Bin\C2.dll`.
- `--dx8` points to the SDK directory containing `Include` and `Lib`.
- If the Processor Pack already replaced `VC98\Bin\C2.dll`, add `--sp5 "..\SP5\Bin\C2.dll"` to the configure command to select your saved copy of the stock backend.

Configuration saves machine-specific paths in `local.json`, which Git ignores. The build writes `build\hitman2.exe` and `build\RenderD3D.dll`. Compiler logs, link maps and cached objects stay under `build`. Subsequent builds reuse unchanged objects. You can also build one target, set the number of parallel compiler jobs, force a rebuild, or embed an icon you supply.

```powershell
python build.py hitman2
python build.py render-d3d -j 4
python build.py --rebuild
python build.py hitman2 --icon ".\my-icon.ico"
```

To run the result, make a working copy of your v1.01 installation. Keep its assets and runtime DLLs in place, replace the two corresponding files with the build outputs, and launch `hitman2.exe` from that directory. Keep the original files for verification.

## Verify the mapped functions

With the tested toolchain, **100% of the mapped functions match** after accounting for link-time address changes.

| Target | Matching functions | Compared code bytes |
| --- | ---: | ---: |
| `hitman2.exe` | 17,146 / 17,146 | 2,205,558 |
| `RenderD3D.dll` | 1,307 / 1,307 | 254,503 |

The original v1.01 PC executable is UPX-packed. Put copies of the original EXE and DLL in a separate `reference` directory. Use UPX to write an unpacked copy of the EXE, leaving the packed file intact. If you already have the unpacked EXE, skip the first command.

```powershell
upx -d -o reference\hitman2.unpacked.exe reference\hitman2.exe
python verify.py --exe reference\hitman2.unpacked.exe --dll reference\RenderD3D.dll
```

Pass just `--exe` or `--dll` to check one target. Use `--build-dir` to check outputs stored elsewhere. Verification returns a nonzero exit code for a mismatch, a missing input or an unsupported reference version.

The verifier checks the SHA-256 of each original `.text` section. It compares all mapped byte ranges with the linked build, including separate ranges belonging to the same function. The compressed tables under `verification` store addresses, lengths, names and expected relocation targets. For every recorded absolute or relative operand, the verifier calculates the expected four bytes at the rebuilt address and checks them too. It reports the first differing byte for up to ten functions.

If a clean rebuild fails verification, check both compiler backends and the SDK libraries. The tested `D3DX8.LIB` has SHA-256 `32148094cebbbe9b55f7769787cdde5926ca01014e072844f5152d25072e1f44`.

The totals include mapped compiler and library routines as well as reconstructed C, C++ and assembly. They describe the mapped function bodies only. The linker can place code and data differently, and the check does not cover every byte of the image, resources or gameplay behavior. Whole-file hashes of the rebuilt and retail binaries will differ.

<details>
<summary>Reference file SHA-256 digests</summary>

| Original PC v1.01 file | SHA-256 |
| --- | --- |
| Packed `hitman2.exe` | `d885070dca88972a31e0c3eea298ae5c51a6e597350832a7dca2d1b2bbd1a621` |
| Unpacked `hitman2.exe` | `db9360a8d820765d22acfbd1e0adaae91ddfe4013343e6e75dea543ab3d86460` |
| `RenderD3D.dll` | `94e9cb9ec5b61852848e383155e2c78cbf73a8965e0bbcbbdf90c4962d0b72b8` |

The verifier accepts differences such as a different PE timestamp. The original code section must match exactly.

</details>

## Source layout

- `src/engine` contains the shared engine and renderer. `src/hitman2` contains the game.
- `src/third_party` contains library sources and their notices. Retain the applicable notices when using these files.
- `project/hitman2.txt` and `project/render-d3d.txt` specify source order, static library membership, compiler flags and precompiled headers. `project/link.py` sets library search order. `project/shaders.py` assembles the shader sources with DirectX 8.
- `verification/*.tsv.gz` contains the comparison metadata. Each tab-separated row gives the original entry address, original span address, rebuilt span address, decimal byte count, name and a space-separated list of operands. Addresses and operand offsets are hexadecimal. For each operand, `A` separates its offset from an absolute target and `R` marks a PC-relative target. For example, `cR401040` means a four-byte displacement at offset `0xc` pointing to `0x401040`.
- `game_scripts_src` contains decompiled SDL scripts

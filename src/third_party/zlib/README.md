# zlib 1.1.3 for Glacier

These are adapted sources from [Jean-loup Gailly and Mark Adler's zlib 1.1.3](https://github.com/madler/zlib/tree/v1.1.3). The original license is in [zlib.h](zlib.h). The [upstream archive](https://codeload.github.com/madler/zlib/tar.gz/refs/tags/v1.1.3) used for comparison has SHA-256 `990eee5a6870d452c63ad8286abc524ef125ba9c31ea1336f910de0e790e16df`.

This subset retains the eleven C units named under `Z:/code/libraries/zlib/` by the PS2 executable and their headers. Line endings, trailing whitespace and one mixed indentation are normalized. The allocator in zutil.c is the Glacier adaptation. It uses GlacierMalloc and GlacierFree and clears only the first element. The two targets independently confirm this behavior. The compiler-generated trees and fixed Huffman tables come from the upstream headers.

The Windows comparison uses VC6 Processor Pack 9044 with /O2 /G6 /Gy /Gr /Zp1 /MD and ZEXPORT defined as __stdcall. The ABI is shared with [iozip.cpp](../../engine/zstdlib/iozip.cpp).

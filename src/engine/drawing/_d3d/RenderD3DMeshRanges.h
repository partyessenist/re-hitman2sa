#ifndef RENDER_D3D_MESH_RANGES_H
#define RENDER_D3D_MESH_RANGES_H

struct ZRenderD3DIndexRange
{
    enum { NeedsUpload = 0x80000000 };

    unsigned int count;
    unsigned int start;
};

struct ZRenderD3DMeshRanges
{
    unsigned int vertexCount;
    unsigned int vertexStart;
    unsigned int stripCount;
    unsigned int indexCount;
    ZRenderD3DIndexRange* indices;
};

void __fastcall DrawIndexedStrips(ZRenderD3DMeshRanges* mesh, unsigned int vertexCount,
    unsigned int triangleAdjustment, unsigned int* triangles, unsigned int* calls, unsigned int* adjustmentTotal);

#endif

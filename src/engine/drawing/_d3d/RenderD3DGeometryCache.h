#ifndef RENDER_D3D_GEOMETRY_CACHE_H
#define RENDER_D3D_GEOMETRY_CACHE_H

#include "engine/drawing/renderbase.h"

class ZOffsetAlloc;
struct ZRenderD3DMeshRecord;

// Windows-only storage. Field names remain provisional.
struct ZRenderD3DSharedRanges
{
    unsigned int prim;
    unsigned int references;
    unsigned int vertexCount;
    unsigned int vertexStart;
    unsigned int byteCount;
    unsigned int* starts;
    unsigned int needsUpload;
};

struct ZRenderD3DCacheQueue
{
    struct Entry
    {
        unsigned int frame;
        unsigned int start;
        unsigned int size;
    };
    // Keep an extra slot so a wrapped full queue cannot look empty.
    enum { Capacity = 2048 + 1, ReleaseDelay = 5 };
    ZRenderD3DCacheQueue() : writeIndex(0), readIndex(0), capacity(Capacity)
    {
        entries = new Entry[Capacity];
    }
    ~ZRenderD3DCacheQueue();

    bool Empty() const { return readIndex == writeIndex; }
    bool Full() const { return NextWrite() == readIndex; }
    Entry& Front() { return entries[readIndex]; }
    void Pop()
    {
        readIndex = readIndex + 1 == capacity ? 0 : readIndex + 1;
    }

    unsigned int NextWrite() const
    {
        return writeIndex + 1 == capacity ? 0 : writeIndex + 1;
    }
    Entry& Push()
    {
        Entry& entry = entries[writeIndex];
        writeIndex = NextWrite();
        return entry;
    }

    Entry* entries;
    unsigned int writeIndex;
    unsigned int readIndex;
    unsigned int capacity;
};

// The earlier D3D Enter diagnostics name this specialization.
class ZDrawBaseGeomsD3D : public ZDrawBaseGeoms
{
public:
    // A one-page device uses the full starting offset. With two pages
    // the upper word selects the page and the lower word indexes it.
    static unsigned int DecodePage(unsigned int& start, unsigned int pageSize)
    {
        unsigned int page = 0;
        if (start > pageSize)
        {
            page = start >> 16;
            start &= 0xffff;
        }
        return page;
    }

    ZDrawBaseGeomsD3D(unsigned int pages, unsigned int pageVertices,
        unsigned int skinnedVertices, unsigned int indices);
    virtual ~ZDrawBaseGeomsD3D();
    virtual void Enter(ZBaseGeom*);
    virtual void EnterRetry(ZBaseGeom*);
    virtual void EnterLOD(ZBaseGeom*);
    virtual void Leave(ZDrawEntry*);
    virtual void ChangePrim(ZBaseGeom*, unsigned int);
    virtual void Reset();
    virtual bool Update();
    virtual void ReleaseRecordRanges(ZDrawEntry*, unsigned int prim);
    void AllocateLinkedRanges(ZBaseGeom* geom);
    bool AllocateMeshRanges(ZRenderD3DMeshRecord*, ZRenderD3DMeshRanges*);
    void ReleaseMeshRanges(ZRenderD3DMeshRanges*, bool defer);

private:
    enum { RangeBytes = 0x2000, MaxSharedRanges = 128 };
    void FreePageVertices(unsigned int start, unsigned int size);

    ZOffsetAlloc* m_ranges;
    unsigned char* m_rangeData;
    ZOffsetAlloc** m_pages;
    unsigned int m_pageVertices;
    unsigned int m_pageCount;
    ZOffsetAlloc* m_indices;
    unsigned int m_indexCount;
    // The earlier D3D BnsBuf graph tracks this separate pool for shared skinned meshes.
    ZOffsetAlloc* m_skinnedVertices;
    unsigned int m_skinnedVertexCount;
    ZRenderD3DCacheQueue m_deferredVertices;
    ZRenderD3DCacheQueue m_deferredIndices;
    ZRenderD3DSharedRanges m_shared[MaxSharedRanges];
};

#endif

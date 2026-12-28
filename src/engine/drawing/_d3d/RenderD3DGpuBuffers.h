#ifndef RENDER_D3D_GPU_BUFFERS_H
#define RENDER_D3D_GPU_BUFFERS_H
#include <d3d8.h>
#include <string.h>
#include "RenderD3DTextureObject.h"

template<class Buffer>
static __forceinline typename Buffer::LockResult LockDynamicBuffer(Buffer* buffer, unsigned int count,
    unsigned int& start, unsigned int stride)
{
    start = 0;
    BYTE* data = 0;
    if (count > buffer->m_capacity)
        return 0;
    if (buffer->m_buffer)
    {
        DWORD flags = D3DLOCK_NOSYSLOCK | D3DLOCK_NOOVERWRITE;
        if (buffer->m_dirty || buffer->m_position + count >= buffer->m_capacity)
        {
            buffer->m_dirty = false;
            buffer->Discard();
            flags = D3DLOCK_NOSYSLOCK | D3DLOCK_DISCARD;
        }
        if (buffer->m_buffer->Lock(buffer->m_position * stride, count * stride, &data, flags) == D3D_OK)
        {
            buffer->m_locked = true;
            start = buffer->m_position;
            buffer->m_position += count;
        }
    }
    return reinterpret_cast<typename Buffer::LockResult>(data);
}

#pragma pack(push, 1)
class ZRenderD3DLegacyVertexBuffer
{
public:
    typedef void* LockResult;
    enum { Capacity = 8192, Usage = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC };

    ZRenderD3DLegacyVertexBuffer(IDirect3DDevice8* device, unsigned int stride, DWORD fvf)
    {
        m_buffer = 0;
        m_position = 0;
        m_discardCount = 0;
        m_capacity = Capacity;
        m_dirty = true;
        m_locked = false;
        memset(&m_desc, 0, sizeof(m_desc));
        m_desc.Format = D3DFMT_VERTEXDATA;
        m_desc.Size = Capacity * stride;
        m_desc.Type = D3DRTYPE_VERTEXBUFFER;
        m_desc.Pool = D3DPOOL_DEFAULT;
        m_desc.FVF = fvf;
        m_desc.Usage = Usage;
        device->CreateVertexBuffer(m_capacity * stride, Usage, fvf, D3DPOOL_DEFAULT, &m_buffer);
    }
    ~ZRenderD3DLegacyVertexBuffer()
    {
        Unlock();
        if (m_buffer)
            m_buffer->Release();
    }
    inline void Discard()
    {
        ++m_discardCount;
        m_position = 0;
    }
    __forceinline void Unlock()
    {
        if (m_locked && m_buffer)
        {
            m_buffer->Unlock();
            m_locked = false;
        }
    }
    IDirect3DVertexBuffer8* m_buffer;
    unsigned int m_capacity;
    unsigned int m_position;
    unsigned int m_discardCount;
    bool m_locked;
    bool m_dirty;
    D3DVERTEXBUFFER_DESC m_desc;
};

class ZRenderD3DLegacyIndexBuffer
{
public:
    typedef unsigned short* LockResult;
    enum { Capacity = 16384, Usage = D3DUSAGE_WRITEONLY | D3DUSAGE_DYNAMIC | D3DUSAGE_DONOTCLIP };

    ZRenderD3DLegacyIndexBuffer(IDirect3DDevice8* device)
    {
        m_capacity = Capacity;
        m_buffer = 0;
        m_position = 0;
        m_dirty = true;
        m_locked = false;
        memset(&m_desc, 0, sizeof(m_desc));
        m_desc.Format = D3DFMT_INDEX16;
        m_desc.Size = Capacity * sizeof(unsigned short);
        m_desc.Type = D3DRTYPE_INDEXBUFFER;
        m_desc.Pool = D3DPOOL_DEFAULT;
        m_desc.Usage = Usage;
        device->CreateIndexBuffer(m_capacity * sizeof(unsigned short), Usage, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &m_buffer);
        if (m_buffer) { D3DINDEXBUFFER_DESC actual; m_buffer->GetDesc(&actual); }
    }
    ~ZRenderD3DLegacyIndexBuffer()
    {
        Unlock();
        if (m_buffer)
            m_buffer->Release();
    }
    inline void Discard()
    {
        m_position = 0;
    }
    __forceinline void Unlock()
    {
        if (m_locked && m_buffer)
        {
            m_buffer->Unlock();
            m_locked = false;
        }
    }
    IDirect3DIndexBuffer8* m_buffer;
    unsigned int m_capacity;
    unsigned int m_position;
    bool m_locked;
    bool m_dirty;
    D3DINDEXBUFFER_DESC m_desc;
};
#pragma pack(pop)

#pragma pack(push, 1)
class ZRenderD3DVertexBufferBase
{
public:
    ZRenderD3DVertexBufferBase(unsigned int count, unsigned int stride, unsigned int format)
        : m_count(count), m_stride(stride), m_format(format), m_data(0) {}
    virtual ~ZRenderD3DVertexBufferBase() {}
protected:
    unsigned int m_count;
    unsigned int m_stride;
    unsigned int m_format;
    // Both OpenGL versions use +0x10 for the active page or static data.
    // The corresponding Direct3D word is only cleared.
    BYTE* m_data;
};

class ZRenderD3DVertexBufferObject : public ZRenderD3DVertexBufferBase
{
public:
    ZRenderD3DVertexBufferObject(unsigned int count, unsigned int stride, unsigned int format, IDirect3DDevice8* device);
    virtual ~ZRenderD3DVertexBufferObject();
    virtual void* Lock(unsigned int offset, unsigned int size);
    virtual void Unlock();
private:
    friend class ZRenderD3DResource;
    // Provisional extension. The NV OpenGL buffer uses this span
    // for the position, page index, two page pointers and two fences.
    unsigned char m_unknown_0014[0x18];
    IDirect3DVertexBuffer8* m_buffer;
};

class ZRenderD3DIndexBufferBase
{
public:
    ZRenderD3DIndexBufferBase(unsigned int count, unsigned int stride, unsigned int format)
        : m_count(count), m_stride(stride), m_format(format), m_position(0) {}
    virtual ~ZRenderD3DIndexBufferBase() {}
protected:
    unsigned int m_count;
    unsigned int m_stride;
    unsigned int m_format;
    unsigned int m_position;
};

class ZRenderD3DIndexBufferObject : public ZRenderD3DIndexBufferBase
{
public:
    ZRenderD3DIndexBufferObject(unsigned int count, unsigned int stride, unsigned int format, IDirect3DDevice8* device);
    virtual ~ZRenderD3DIndexBufferObject();
    virtual void* Lock(unsigned int offset, unsigned int size);
    virtual void Unlock();
private:
    friend class ZRenderD3DResource;
    IDirect3DIndexBuffer8* m_buffer;
};
#pragma pack(pop)

static inline void StreamStripIndices(ZRenderD3DLegacyIndexBuffer*& buffer, const unsigned short*& strips,
    unsigned int count, unsigned int base, unsigned int& start)
{
    unsigned short* indices = LockDynamicBuffer(buffer, count, start, sizeof(unsigned short));
    for (unsigned int i = 0; i < count; ++i)
        indices[i] = static_cast<unsigned short>(*strips++ + base);
    buffer->Unlock();
}

#endif

#ifndef REH2_LISTUSER_H
#define REH2_LISTUSER_H

#include "engine/zstdlib/mempool.h"

class ZBaseGeom;

// The Windows destructor unwind adjusts a nullable pointer to the pool at
// +4. The base relationship is inferred and its access remains provisional.
// Buffer sizes and list indices count 32-bit words.
#pragma pack(push, 1)
class CListUser : private CMemPool
{
public:
    explicit CListUser(void* buffer);
    ~CListUser();

    virtual void AnalyzeCatch(unsigned int count, void* node);
    virtual bool IsNodeInList(unsigned int id, void* node);
    virtual unsigned int* UnfoldList(unsigned int* count, unsigned int id);
    virtual unsigned int* GetCatchBuffer(unsigned int* capacity);
    virtual void DisconnectFromAllMembers(void* node);
    virtual void NotifyAllMembers(void* node);
    virtual void ConvertOffsetsToRefs(const unsigned int* context);
    virtual unsigned int GetTotalBufferSize();
    virtual unsigned int* GetFullBuffer();
    virtual unsigned int AddRuntimeMember(void* node);
    virtual void RemoveRuntimeMember(void* node);

    // UnfoldList and the catch buffer store member pointers as words.
    static ZBaseGeom* Member(unsigned int value)
    {
        return reinterpret_cast<ZBaseGeom*>(value);
    }

    static unsigned int MemberWord(const void* node)
    {
        return reinterpret_cast<unsigned int>(node);
    }

private:
    unsigned int PriUnfoldList(unsigned int* out, unsigned int id);
    bool DisconnectFromList(unsigned int id, void* node);
    bool ConnectToList(unsigned int id, void* node);
    unsigned int ConnectBatchToList(unsigned int id, unsigned int* nodes, int count);
    unsigned int DisconnectFromDynamicList(unsigned int id, void* node);
    bool IsNodeInDynamicList(unsigned int id, void* node);
    unsigned int TrackDownInDynamicList(unsigned int id, void* node, bool remove);
    unsigned int QuickStaticDelete(unsigned int id, unsigned int* entry, void* node, bool range);
    unsigned int DisconnectFromStaticList(unsigned int id, void* node);
    bool IsNodeInStaticList(unsigned int id, void* node);
    unsigned int TrackDownInStaticList(unsigned int id, void* node, bool remove);
    void ClearHoleInStaticList(unsigned int* hole);
    void ConvertInDynamicBuf(unsigned int first, const unsigned int* context);
    void FixMember(unsigned int* target, unsigned int value, const unsigned int* context);

    unsigned int m_staticSize;
    unsigned int* m_buffer;
    unsigned int m_dynamicSize;
    unsigned int* m_dynamicBuffer;
    unsigned int m_runtimeSize;
    CMemPool* m_runtimePool;
    unsigned int m_capacity;
    unsigned int* m_catch;
    unsigned int* m_unfold;
    unsigned int* m_merged;
};

class REFTAB;

// Provisional Windows editor implementation. Eight overlapping lights
// follow the 0x41-byte base in the allocation in UpdateListUserInfoEditor.
class CListUserEditor : public CListUser
{
public:
    explicit CListUserEditor(REFTAB* refs);
    virtual void AnalyzeCatch(unsigned int count, void* node) {}
    virtual unsigned int* UnfoldList(unsigned int* count, unsigned int id);
    virtual unsigned int* GetCatchBuffer(unsigned int* capacity);
    virtual void DisconnectFromAllMembers(void* node);
    virtual void NotifyAllMembers(void* node);
    virtual unsigned int AddRuntimeMember(void* node);
    virtual void RemoveRuntimeMember(void* node) {}

private:
    enum { MaxLights = 8 };
    unsigned int m_lights[MaxLights];
};
#pragma pack(pop)

#endif

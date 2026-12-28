#ifndef REH2_ALLOCMANY_H
#define REH2_ALLOCMANY_H

#include "engine/ref.h"
#include "engine/geomsbase/zgroup.h"

#pragma pack(push, 1)
class ZAllocMany : public ZGROUP
{
public:
    enum { TypeID = 0x1000ca };

    ZAllocMany(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    virtual ~ZAllocMany();
    virtual void Activate(bool active);
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual bool Save(ZSaveGame* game);
    virtual bool Load(ZLoadGame* game);
    ZAllocMany* AllocOne(ZGROUP* parent, float* matrix, float* position);
    void FreeOne(ZAllocMany* clone);
    void VerifyClonesChildren(ZGROUP* root, ZGROUP* source);
    void VerifyClones();
    virtual ZGEOM* Duplicate(ZGROUP* parent, DBLK*, char*, char*, bool);
    virtual ZGEOM* DuplicateInit(ZGROUP* parent, const float* matrix, const float* position,
        DBLK*, char*, char*, bool);
    void Free();
    void CheckDelete();
    static void operator delete(void* data);
    static void operator delete[](void* data);
    static void operator delete(void* data, void* extra);

private:
    int m_count;
    int m_available;
    ZAllocMany** m_clones;
    unsigned int* m_free;
    ZAllocMany* m_owner;
    unsigned short m_command;
    bool m_clone;
    REF m_group;
};
#pragma pack(pop)

#endif

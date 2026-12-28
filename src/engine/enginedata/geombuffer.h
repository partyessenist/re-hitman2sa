#ifndef REH2_Z_GEOM_BUFFER_H
#define REH2_Z_GEOM_BUFFER_H

#include "engine/ref.h"

class ZOffsetAlloc;
class REFTAB;

class ZQStaticMemBlock
{
public:
    ZQStaticMemBlock(unsigned int size, unsigned int* offsets);
    ~ZQStaticMemBlock();
    unsigned int GetBufferSize();
    unsigned int GetBufferFreeSize();
    char* GetBufferPtr();
    char* GetPtr(unsigned int offset);
    unsigned int GetOffset(void* address);
    char* GetDynamicStart();
    void GetFreeList(REFTAB* output);

protected:
    ZOffsetAlloc* m_pOffsetAlloc;
    char* m_pStart;
    unsigned int m_lDynamicStart;
    unsigned int m_lBufferSize;
    REFTAB* m_pStack;
};

class ZGEOM;
class ZBaseGeom;
class ALLOCREF;
class ZEventBase;
struct SBaseGeomExtraData;
struct SBaseGeomRoomList;

class ZQElemsBuffer : public ZQStaticMemBlock
{
public:
    ZQElemsBuffer(unsigned int size, unsigned int* offsets);
    unsigned int Add(unsigned int size, bool high);
    void AddAbsolute(unsigned int offset, unsigned int size);
    void Remove(unsigned int offset, unsigned int size);
    void Remove(void* address, unsigned int size);
};

class ZBaseGeomLists : public ZQStaticMemBlock
{
public:
    ZBaseGeomLists(unsigned int size, unsigned int* offsets);
    unsigned int AddBaseGeoms(unsigned int head, ZBaseGeom* first, ZBaseGeom* last,
                              unsigned int type, unsigned int capacity);
    unsigned int RemoveBaseGeoms(unsigned int head, ZBaseGeom* first, ZBaseGeom* last, unsigned int type);
    bool Exists(unsigned int head, ZBaseGeom* node, unsigned int type);
};

class ZGEOMCLASSINFO;
class ZSaveGame;
class ZLoadGame;

struct SPackedGeomsHeader;
struct SWorkSaveVars;

// Windows resource records indexed by the geometry resource byte.
struct SGeomResourcesHeader
{
    unsigned int m_lId;
    unsigned int m_lGeomResourcesStart;
    unsigned int m_lNrGeomResources;
};

struct SGeomResources
{
    unsigned int m_lGeomType;
    unsigned int m_lNrUnusedGeoms;
};

#pragma pack(push, 1)
class ZGeomBuffer
{
public:
    ZGeomBuffer(unsigned int baseSize, unsigned int extraSize, unsigned int listSize, unsigned int eventSize);
    ~ZGeomBuffer();
    void FreeAll();
    void CheckAndInitRefs();
    void CheckAndRemoveRefs();
    void InitRoomListBuffer();
    void InitResourceGeoms(SPackedGeomsHeader* header);

    void Save(ZSaveGame* save);
    void Load(ZLoadGame* load);
    void SaveDeletedEvents(ZSaveGame* save);
    void SaveGeomRefs(ZSaveGame* save);
    void ClearFreeBaseGeoms(unsigned char* bits);
    void SaveAllGeoms(SWorkSaveVars* work);
    void SaveAllEvents(SWorkSaveVars* work);
    void SaveGeoms(SWorkSaveVars* work, ZBaseGeom* geom);
    void SaveEvents(SWorkSaveVars* work, ZBaseGeom* geom);
    void SaveRelativeGeomList(SWorkSaveVars* work, class ZGROUP* group);

    void LoadGeoms(ZLoadGame* load);
    void AttachGeoms(ZLoadGame* load);
    void LoadEvents(ZLoadGame* load);
    void LoadGeomRefs(ZLoadGame* load);
    void DeleteEvents(ZLoadGame* load);
    void DetachAllGeoms(class ZGROUP* group);
    void DeleteStaticGeoms(ZLoadGame* load);
    void LoadGeomsData(ZLoadGame* load);
    void MarkNonRunTime();
    void MarkRunTime();

    void GetAllTopGeoms(REFTAB* output);
    void DeleteDynamicGeoms();

    void SaveResourceUsage(ZSaveGame* save);
    void LoadResourceUsage(ZLoadGame* load);
    void InitEventBuffer(unsigned int size);
    void FreeEventBuffer();
    void DumpGeomMem();
    void DumpEventMem();
    ZBaseGeom* AllocBaseGeomsSpace(unsigned int count);
    ZGEOM* AllocExtraGeomsSpace(unsigned int size);

    virtual ZBaseGeom* AllocGeom(const char* name, const char* type, ZBaseGeom* base, ZGEOM* extra);
    virtual ZBaseGeom* AllocGeom(const char* name, ZGEOMCLASSINFO* info, ZBaseGeom* base, ZGEOM* extra);
    virtual ZBaseGeom* AllocGeom(const char* name, int type, ZBaseGeom* base);
    virtual ZBaseGeom* AllocBaseGeom();
    virtual ZGEOM* AllocExtraGeom(unsigned int size, ZGEOM* extra);
    virtual void FreeGeom(ZBaseGeom* base);
    virtual void FreeGeom(ZGEOM* extra);
    virtual ZBaseGeom* AllocResourceGeom(const char* name, unsigned int id, unsigned int type);
    virtual void FreeResourceGeom(ZBaseGeom* base);
    virtual void SetDeleteGeomType(unsigned int type);
    virtual void LockGeomCreation();
    virtual void UnlockGeomCreation();
    virtual bool GeomCreationLocked();
    virtual SBaseGeomExtraData* InitBaseGeomExtraData(ZBaseGeom* address);
    virtual unsigned int AddGeoms(unsigned int head, ZBaseGeom* key, ZBaseGeom* value);
    virtual unsigned int RemoveGeoms(unsigned int head, ZBaseGeom* key, ZBaseGeom* value);
    virtual bool Exists(unsigned int head, ZBaseGeom* key);
    virtual void* AllocEventRam(unsigned int size);
    virtual void FreeEventRam(ZEventBase* event);
    virtual ZBaseGeom* BaseGeomBufferPtr();
    virtual SBaseGeomRoomList* AllocRoomList();
    virtual void FreeRoomList(SBaseGeomRoomList* pRoomList);
    virtual unsigned short GetRoomListNr(SBaseGeomRoomList* pRoomList);
    virtual SBaseGeomRoomList* GetRoomList(unsigned short index);

    SBaseGeomExtraData* GetBaseGeomExtraData(ZBaseGeom* address);
    REF GetGeomRef(ZBaseGeom* address);
    void SetGeomRef(ZBaseGeom* address, REF reference);
    REF CreateGeomRef(ZBaseGeom* address);
    bool FreeGeomRef(ZBaseGeom* address);
    ZBaseGeom* GeomRefToBasePtr(REF id);
    ZGEOM* GeomRefToPtr(REF id);
    bool CheckBaseGeomPtr(void* address);
    bool CheckGRefActive(unsigned int id);
    unsigned int GeomPtrToRef(ZBaseGeom* address);
    unsigned int GeomPtrToRef(ZGEOM* geometry);

    // AllocSequence lends its local REFTAB32 through CreateGeoms.
    // LoadBase reads it with GetRefNr before AllocSequence clears it.
    REFTAB* m_eventData;

private:
    void RestoreGeomRefs(ZBaseGeom* base);
    void SaveRemaining(SWorkSaveVars* work, ZBaseGeom* base, bool events);
    unsigned char* BaseGeomBits(unsigned int& size);

    ALLOCREF* m_refs;
    ZBaseGeom** m_entries;
    unsigned int m_unknown_0010;
    ZQElemsBuffer* m_packed;
    ZQElemsBuffer* m_extra;
    ZBaseGeomLists* m_lists;
    unsigned int m_baseUsed;
    unsigned int m_dynamic;
    unsigned int m_limit;
    ZOffsetAlloc* m_eventAlloc;
    char* m_eventBuffer;
    unsigned int m_eventSize;
    unsigned int m_eventBytes;
    unsigned int m_eventCount;
    SGeomResourcesHeader* m_resources;
    SGeomResources* m_usage;
    unsigned int m_resourceCount;
    unsigned int m_usageCount;
    bool m_creationLocked;
    SBaseGeomRoomList* m_rooms;
    unsigned short* m_roomIndices;
    unsigned int m_roomCount;
    SBaseGeomExtraData* m_referenceTable;
    unsigned int m_baseCapacity;
};
#pragma pack(pop)

#endif

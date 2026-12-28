#ifndef REH2_ZCOLLISIONBASE_H
#define REH2_ZCOLLISIONBASE_H

#include "zcollisionbox.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/tempstripsuniqueid.h"

class CHUNK;
class ZOctreeCompiled;
struct SExtendedImpactInfo;

// Serialized sub-strip records retain the layout of an individual hit ID.
struct SUniqueSubStripInfo : STempStripsUniqueId {};

// Vertex triples follow the packed Windows header. PS2 pads it to 24.
class ZRawStrip
{
public:
    unsigned int m_lLength, m_lTriangleStartNr;
    STempStripsUniqueId m_HitCache;
    ZBaseGeom* m_pBaseGeom;

    enum { MaxVertices = 17 };
};

// Windows stores triples of floats immediately after each strip header.
static inline float* RawStripVertices(ZRawStrip* strip, unsigned int first = 0)
{
    return reinterpret_cast<float*>(strip + 1) + 3 * first;
}

// A triangle cursor advances once per triangle, leaving two vertices.
// Keep this separate from skipping a whole strip by its recorded length.
static inline ZRawStrip* NextRawStrip(float* point, unsigned int vertices)
{
    return reinterpret_cast<ZRawStrip*>(point + 3 * vertices);
}

static inline ZRawStrip* NextRawStrip(ZRawStrip* strip)
{
    return NextRawStrip(RawStripVertices(strip), strip->m_lLength);
}

struct SRoomTreeBox
{
    unsigned int m_lMatIsAxisAligned;
    M33 m_mMat;
    V3 m_vCen, m_vPos, m_vSize;
    REF m_rRoom, m_rZBound;

    void SetBox(ZBaseGeom* room, ZBaseGeom* bound, const float* matrix,
        const float* position, const float* center, const float* size);
};

// STempStrips in nine SLUS units. GetStripsFromPrim initializes only the
// links, counts, vertices, lengths and IDs on Windows.
struct STempStrips
{
    STempStrips* pNext;
    unsigned int lNrEntries;
    unsigned int lNrStrips;
    unsigned int* pRawEntryIndices;
    float* pVertices;
    float* pNormals;
    float* pUVCds;
    unsigned int* pColors;
    unsigned int* pLengths;
    unsigned int lTextureId;
    unsigned int lDrawMode;
    STempStripsUniqueId* pUniqueId;
};

// Windows tables at 0x10043668 and 0x100435b8. PS2 has an extra
// destructor slot. VC6 orders the slots of each overload set in reverse.
// The return types of unresolved slots and the pack type remain provisional.
#pragma pack(push, 1)
class ZCollisionBase
{
public:
    ZCollisionBase(bool);
    virtual ~ZCollisionBase();
    virtual void* GetCollisionPack();
    virtual void InstallCollisionBuffer(char* buffer, int size);
    virtual void InstallInsideBuffer(char* buffer, int size);
    virtual void FreeSceneMemory();

    virtual int GetRoomsLst(ZROOM**, ZROOM**, ZOctreeCompiled*, const float*) const;
    virtual int GetRoomsLst(ZROOM**, ZROOM**, ZOctreeCompiled*, const float*, const float*, const float*) const;
    virtual int GetInsideRoomsLst(ZROOM**, ZROOM**, const float*, const float*, const float*) const;
    virtual int GetColiRoomsLst(ZROOM**, ZROOM**, const float*, const float*, const float*) const;
    virtual unsigned int GetInnerRoomsLst(ZROOM**, ZROOM**, const float*, const float*, const float*) const;
    virtual unsigned int ExpandThroughGates(bool&, ZROOM**, ZROOM**, unsigned int, ZBaseGeom**, ZBaseGeom**,
        unsigned int*, const float*, const float*, const float*) const;
    virtual void CalcRoomPcts(float*, ZROOM**, ZROOM**, unsigned int, ZBaseGeom**, ZBaseGeom**,
        unsigned int*, const float*) const;
    virtual bool CalcLineColi(SExtendedImpactInfo*, eGlobalTreeType, float*, float*, bool, unsigned int, bool, bool) const;
    virtual bool CheckLineColi(SExtendedImpactInfo*, eGlobalTreeType, float*, float*, bool, unsigned int, bool, bool) const;
    virtual unsigned int GetGeomsInBox(ZBaseGeom**, ZBaseGeom**, eGlobalTreeType,
        const float*, const float*, const float*, int, bool, bool, bool) const;
    virtual unsigned int GetGeomsInBoxLocal(ZBaseGeom**, ZBaseGeom**, ZTreeGroup*, eGlobalTreeType,
        const float*, const float*, const float*, int, bool, bool, bool) const;

    virtual void SaveUniqueSubStripInfo(CHUNK* chunk);
    virtual void LoadUniqueSubStripInfo(char* data, unsigned int size);
    virtual ZCollisionBox* LockCollisionBox(char* buffer, unsigned int size);
    virtual void UnlockCollisionBox(ZCollisionBox*);
    virtual char* LoadInternColiTree(char* data);
    virtual bool CalcColiLort(SExtendedImpactInfo*, ZBaseGeom*, eGlobalTreeType,
        const float*, const float*, unsigned int, bool) const;
    virtual bool CalcDynamicLineCollision(SExtendedImpactInfo*, const ZTreeGroup*, eGlobalTreeType,
        float*, float*, bool, int) const;
    virtual bool CalcLineCollision(SExtendedImpactInfo* impact, ZBaseGeom* geom,
        float* position, float* direction, bool bothSides, unsigned int mask) const;
    virtual bool CalcLineCollision(SExtendedImpactInfo*, const STempStripsUniqueId*,
        const float*, const float*, bool, unsigned int) const = 0;
    virtual bool CalcLineCollision(SExtendedImpactInfo*, unsigned int,
        const float*, const float*, bool, unsigned int) const = 0;
    virtual bool CheckSphereCollision(unsigned int, unsigned char, const float*, const float*, const float*) const = 0;
    virtual void CreateSubStripId(STempStripsUniqueId*, const STempStripsUniqueId*, unsigned int) const = 0;
    virtual STempStrips* GetStripsFromPrim(unsigned int) = 0;
    virtual unsigned int GetPrimFromStripUniqueId(const STempStripsUniqueId*) const = 0;
    virtual unsigned int GetColiBits(const STempStripsUniqueId*) const = 0;
    virtual unsigned int GetDynamicGeomsInBox(ZBaseGeom**, ZBaseGeom**, eGlobalTreeType,
        const float*, const float*, const float*, unsigned int, bool) const;
    virtual unsigned int GetDynamicGeomsInBoxInRooms(ZBaseGeom**, ZBaseGeom**, eGlobalTreeType, ZROOM**,
        unsigned int, const float*, const float*, const float*, unsigned int, bool) const;
    virtual bool GetStripsInsideBox(unsigned int*, char*, unsigned int,
        const float*, const float*, const float*, unsigned int, eGlobalTreeType) const;
    virtual ZRawStrip* GetStripVerticesFromId(ZRawStrip*, const STempStripsUniqueId*, unsigned int,
        const float*, const float*, const float*) const = 0;

private:
    bool CalcLineColi_(SExtendedImpactInfo*, eGlobalTreeType, float*, float*, bool, unsigned int, bool, bool) const;

    ZCollisionBox m_box;
    SUniqueSubStripInfo* m_subStrips;
    unsigned int m_subStripCount;
    unsigned int m_unknown_00a6;
    bool m_loaded;
    ZOctreeCompiled* m_collision;
    ZOctreeCompiled* m_inside;
    void* m_pack;
    mutable ZBaseGeom* m_dynamicGeoms[2048];
};
#pragma pack(pop)

#endif

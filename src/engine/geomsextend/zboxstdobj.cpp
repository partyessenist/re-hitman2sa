#include "engine/geomsbase/zstdobj.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/geombuffer.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/zbasegeom_copy.h"
#include "engine/zstdlib/dblk.h"

class ZBOXSTDOBJ : public ZSTDOBJ
{
public:
    ZBOXSTDOBJ(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZBOXSTDOBJ();
    virtual void SetMat(const float* matrix);
    virtual void SetPos(const float* position);
    virtual void SetMatPos(const float* matrix, const float* position);
    virtual void CopyDataBlock(DBLK* block);

    unsigned int m_companion;
};

__declspec(dllexport) ZGEOMCLASSINFO ZBOXSTDOBJ_ClassInfo("ZBOXSTDOBJ", sizeof(ZBOXSTDOBJ), "ZSTDOBJ", 0x200070, 0, 0,
    ZGEOMAllocator<ZBOXSTDOBJ>::AllocOne);

ZBOXSTDOBJ::ZBOXSTDOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_companion = 0;
}

ZBOXSTDOBJ::~ZBOXSTDOBJ()
{
    if (m_companion)
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_companion);
        if (geom)
            delete geom;
    }
}

void ZBOXSTDOBJ::SetMat(const float* matrix)
{
    ZSTDOBJ::SetMat(matrix);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_companion);
    if (geom)
        geom->SetMat(matrix);
}

void ZBOXSTDOBJ::SetPos(const float* position)
{
    ZSTDOBJ::SetPos(position);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_companion);
    if (geom)
        geom->SetPos(position);
}

void ZBOXSTDOBJ::SetMatPos(const float* matrix, const float* position)
{
    ZSTDOBJ::SetMatPos(matrix, position);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(m_companion);
    if (geom)
        geom->SetMatPos(matrix, position);
}

// Both Windows builds request "ZSTDOBJ" then call past its table.
// The earlier image has a separate subclass with an owner reference
// setter at the corresponding slot. Its name and use here are inferred.
// The concrete receiver returned by AllocGeom remains unresolved.
class BoxCompanion : public ZSTDOBJ
{
public:
    virtual void SetOwner(unsigned int ref) = 0;
};

void ZBOXSTDOBJ::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    block->NextBlock();
    unsigned int control = m_pBaseGeom->Control();
    float matrix[9], position[3];
    m_pBaseGeom->GetMatPos(matrix, position);
    ZBaseGeom* base = g_pSysInterface->m_engine->m_pGeomBuffer->AllocGeom(objectName(this), "ZSTDOBJ", 0, 0);
    BoxCompanion* geom = static_cast<BoxCompanion*>(base->m_pExtraGeom);
    geom->SetOwner(ConvPtr(this));
    static_cast<ZGROUP*>(Parent())->AttachGeom(geom, false, true);
    geom->m_pBaseGeom->CopyGeometry(m_pBaseGeom);
    geom->m_pBaseGeom->SetControl((m_pBaseGeom->Control() & BaseGeomControl::CollisionMask) |
                                 BaseGeomControl::EventsInitialized, 1);
    geom->SetMatPos(matrix, position);
    m_companion = ConvPtr(geom);
    CalcCenSize();
    control = (control & ~0xfe) | 0x2001;
    m_pBaseGeom->SetControl(control, ~control);
}

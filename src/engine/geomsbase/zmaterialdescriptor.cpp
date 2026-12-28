#include "engine/classinfo.h"
#include "engine/geomsbase/zmaterialdescriptor.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"

__declspec(dllexport) ZGEOMCLASSINFO ZMaterialDesc_ClassInfo("ZMaterialDesc", sizeof(ZMaterialDesc),
    "ZSTDOBJ", ZMaterialDesc::TypeID, 0, 0, ZGEOMAllocator<ZMaterialDesc>::AllocOne);

ZMaterialDesc::ZMaterialDesc(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_debrisEnter = 0;
    m_debrisExit = 0;
    m_bulletHole = 0;
    m_groundMaterial = 0;
    m_textureTypeId = 0;
    m_solidType = 0;
    m_holeSize = 0;
    m_footPrint = 0;
    m_bulletMark = 0;
    RegisterDescriptor();
    m_footDust = 0;
    m_dustRate = 10;
}

ZMaterialDesc::~ZMaterialDesc()
{
}

void ZMaterialDesc::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    block->Get(&m_debrisEnter, 1);
    block->Get(&m_debrisExit, 1);
    block->Get(&m_bulletHole, 1);
    block->Get(&m_textureTypeId, 1);
    block->Get(&m_groundMaterial, 1);
    block->Get(&m_holeSize, 1);
    block->Get(&m_solidType, 1);
    block->Get(&m_footPrint, 1);
    if (block->GetType() == DataTag::GeomRef)
    {
        block->Get(&m_footDust, 1);
        block->Get(&m_dustRate, 1);
    }
    block->NextBlock();
    m_pBaseGeom->SetControl(BaseGeomControl::Inactive,
        BaseGeomControl::ReceiveShadows | BaseGeomControl::CollisionMask);
}

void ZMaterialDesc::CopyData(const ZGEOM* source)
{
    if (source->m_classInfo->Type() == ZMaterialDesc::TypeID)
    {
        const ZMaterialDesc* material = static_cast<const ZMaterialDesc*>(source);
        m_debrisEnter = material->m_debrisEnter;
        m_debrisExit = material->m_debrisExit;
        m_bulletHole = material->m_bulletHole;
        m_textureTypeId = material->m_textureTypeId;
        m_groundMaterial = material->m_groundMaterial;
        m_holeSize = material->m_holeSize;
        m_solidType = material->m_solidType;
        m_footPrint = material->m_footPrint;
        m_footDust = material->m_footDust;
        m_dustRate = material->m_dustRate;
    }
    ZGEOM::CopyData(source);
}

void ZMaterialDesc::RegisterDescriptor()
{
    g_pSysInterface->m_engine->m_rtMaterialDescs.Add(reinterpret_cast<unsigned int>(this));
}

bool ZMaterialDesc::Load(ZLoadGame* load)
{
    ZGEOM::Load(load);
    *load >> m_debrisEnter;
    *load >> m_debrisExit;
    *load >> m_bulletHole;
    *load >> m_textureTypeId;
    *load >> m_groundMaterial;
    *load >> m_holeSize;
    *load >> m_solidType;
    *load >> m_footPrint;
    *load >> m_footDust;
    *load >> m_dustRate;
    return true;
}

bool ZMaterialDesc::Save(ZSaveGame* save)
{
    ZGEOM::Save(save);
    *save << m_debrisEnter;
    *save << m_debrisExit;
    *save << m_bulletHole;
    *save << m_textureTypeId;
    *save << m_groundMaterial;
    *save << m_holeSize;
    *save << m_solidType;
    *save << m_footPrint;
    *save << m_footDust;
    *save << m_dustRate;
    return true;
}

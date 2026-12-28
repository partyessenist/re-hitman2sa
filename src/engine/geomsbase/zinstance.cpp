#include "engine/classinfo.h"
#include "engine/geomsbase/zinstance.h"
#include "engine/system/module_debug.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/dblk.h"

__declspec(dllexport) ZGEOMCLASSINFO ZTemplate_ClassInfo("ZTemplate", sizeof(ZTemplate), "ZGROUP", ZTemplate::TypeID, 0, 0,
    ZGEOMAllocator<ZTemplate>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZInstance_ClassInfo("ZInstance", sizeof(ZInstance), "ZGROUP", ZInstance::TypeID, 0, 0,
    ZGEOMAllocator<ZInstance>::AllocOne);

ZTemplate::ZTemplate(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base)
{
}

ZTemplate::~ZTemplate()
{
}

void ZTemplate::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
}

void ZTemplate::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    source->IsDerivedFrom(ZTemplate::TypeID);
}

void ZTemplate::ClassInit()
{
    ZGROUP::ClassInit();
    ModuleDebugBreak();
}

void ZTemplate::ClassInit2()
{
    ZGROUP::ClassInit();
    ModuleDebugBreak();
    MakeInactive();
}

ZInstance::ZInstance(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGROUP(info, name, base), m_group(0)
{
}

ZInstance::~ZInstance()
{
}

void ZInstance::CopyDataBlock(DBLK* block)
{
    ZGROUP::CopyDataBlock(block);
    block->Get(&m_group, 1);
    block->NextBlock();
}

void ZInstance::CopyData(const ZGEOM* source)
{
    ZGROUP::CopyData(source);
    if (source->IsDerivedFrom(ZInstance::TypeID))
        m_group = static_cast<const ZInstance*>(source)->m_group;
}

bool ZInstance::Save(ZSaveGame* save)
{
    ZGROUP::Save(save);
    *save << m_group;
    return true;
}

bool ZInstance::Load(ZLoadGame* load)
{
    ZGROUP::Load(load);
    *load >> m_group;
    return true;
}

void ZInstance::ClassInit()
{
    ZGROUP::ClassInit();
}

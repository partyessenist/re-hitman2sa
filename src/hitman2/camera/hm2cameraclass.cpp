#include "hm2cameraclass.h"
#include "hitman2/characters/zhitman2.h"
#include "hitman2/characters/hitmanground.h"
#include "engine/classinfo.h"
#include "engine/drawing/renderbase.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/zmath_types.h"

__declspec(dllexport) ZGEOMCLASSINFO ZHM2CameraClass_ClassInfo("ZHM2CameraClass", sizeof(ZHM2CameraClass), "ZCAMERA", ZHM2CameraClass::TypeID, 0, 0,
    ZGEOMAllocator<ZHM2CameraClass>::AllocOne);

ZHM2CameraClass::ZHM2CameraClass(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCAMERA(info, name, base)
{
    m_controller = 0;
    m_hitman = 0;
    m_contact = 0;
}

ZHM2CameraClass::~ZHM2CameraClass()
{
}

void ZHM2CameraClass::CopyData(const ZGEOM* source)
{
    if (source->IsDerivedFrom(ZHM2CameraClass::TypeID))
        m_hitman = static_cast<const ZHM2CameraClass*>(source)->m_hitman;
}

void ZHM2CameraClass::CopyDataBlock(DBLK* block)
{
    ZCAMERA::CopyDataBlock(block);
    block->NextBlock();
}

void ZHM2CameraClass::ClassInit2()
{
    ZCAMERA::ClassInit2();
    m_hitman = GetHitmanGround();
}

void ZHM2CameraClass::Update(ZRender* render, BlkMem* memory)
{
    if (m_hitman->m_drawInScene)
    {
        ZCAMERA::Update(render, memory);
        m_contact = 0;
        return;
    }
    m_hitman->m_skipPlayerDraw = true;
    unsigned int count = m_alwaysDrawCount;
    m_alwaysDrawCount = 0;
    ZCAMERA::Update(render, memory);
    m_alwaysDrawCount = count;
    m_hitman->m_skipPlayerDraw = false;
    if (m_hitman->m_drawFirstPerson)
    {
        bool saved = m_shadowsEnabled;
        m_shadowsEnabled = false;
        M33 matrix;
        V3 position;
        m_hitman->GetRootTM(matrix, position);
        GetLocalMatPos(matrix, position);
        int flags = m_flags;
        int mode = m_clearMode;
        m_clearMode = ZCAMERA::PreserveColor;
        m_flags &= ~0x408000;
        render->BeginCamera(this, 0);
        m_hitman->Draw(render, this, matrix, position);
        UpdateAlwaysDrawGeoms(render);
        render->EndCamera();
        m_flags = flags;
        m_clearMode = mode;
        m_shadowsEnabled = saved;
    }
    m_contact = 0;
}

bool ZHM2CameraClass::Save(ZSaveGame* game)
{
    if (!ZCAMERA::Save(game))
        return false;
    *game << g_pSysInterface->m_engine->GeomPtrToRef(m_hitman);
    *game << m_contact;
    return true;
}

bool ZHM2CameraClass::Load(ZLoadGame* game)
{
    if (!ZCAMERA::Load(game))
        return false;
    unsigned int ref;
    *game >> ref;
    *game >> m_contact;
    m_hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    return true;
}

#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\characters\\C5_2JeepEngine.cpp"

#include "missionscript.h"
#include "engine/geomsextend/hitinfo.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath_inline.h"

#pragma pack(push, 1)
class CJeepEngine : public CBaseEvent<ZGEOM>
{
public:
    CJeepEngine();
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void Init2();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual int Command(unsigned short, void*);

    REF m_script;
    REF m_engine;
    unsigned short m_projectileHit;
    unsigned short m_scriptProjectileHit;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_JeepEngine_ClassInfo(
    "ZGEOM_JeepEngine", sizeof(CJeepEngine), 0, "JeepEngine", "ZGEOM",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CJeepEngine>::AllocOne);

CJeepEngine::CJeepEngine()
{
    m_projectileHit = REH2_REGISTER_MESSAGE("ProjectileHit", 35);
    m_scriptProjectileHit = REH2_REGISTER_MESSAGE("ScriptProjectileHit", 36);
}

void CJeepEngine::Init(ZGEOM* geom, DBREAD& input)
{
    m_script = static_cast<REF>(input);
    m_engine = static_cast<REF>(input);
}

bool CJeepEngine::Save(ZSaveGame* save)
{
    if (!SaveScriptTarget(this, save, m_script))
        return false;
    *save << m_engine;
    return true;
}

bool CJeepEngine::Load(ZLoadGame* load)
{
    if (!LoadScriptTarget(this, load, m_script))
        return false;
    *load >> m_engine;
    return true;
}

void CJeepEngine::Init2()
{
}

int CJeepEngine::Command(unsigned short command, void* data)
{
    if (command == m_projectileHit)
    {
        ZGEOM* script = ResolveScriptTarget(m_script);
        if (script)
        {
            V3 point;
            vcpy(point, static_cast<SHitInfo*>(data)->collision->cp);
            ZGEOM* engine = g_pSysInterface->m_engine->GeomRefToPtr(m_engine);
            engine->GetLocalPoint(point);
            int inside = engine->CheckPointInside(point, 0.0f);
            m_geom->SendCommand(script, m_scriptProjectileHit, &inside);
        }
    }
    return 0;
}

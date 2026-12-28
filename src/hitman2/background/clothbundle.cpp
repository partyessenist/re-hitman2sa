#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\background\\clothbundle.cpp"

#include "hitman2/background/clothbundle.h"
#include "hitman2/background/changeclothesrequest.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/eventsbase/cuiaction.h"
#include "engine/geomsbase/zroom.h"
#include "engine/enginedata/sceneobject_inline.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/zgroup.h"

void __fastcall RemoveCUIAction(ZGEOM* geom, const char* name)
{
    RemoveNamedCUIAction(geom, name, REH2_SOURCE_FILE, 53);
}

__declspec(dllexport) ZROUTCLASSINFO ZGEOM_ClothBundle_ClassInfo(
    "ZGEOM_ClothBundle", sizeof(CClothBundle), 0, "ClothBundle", "ZGEOM",
    1000, EventType::Init | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CClothBundle>::AllocOne);

void CClothBundle::Init(ZGEOM*, DBREAD& input)
{
    LoadInit(input);
    m_action = const_cast<char*>(g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
        "AllLevels/Actions", "ChangeClothes"));
    if (m_geom->Parent() != g_pSysInterface->m_engine->m_pRoot)
    {
        if (m_managed)
        {
            CClothBundleControl* control = CClothBundleControl::Current();
            if (!control)
                return;
            control->AddClothBundleToList(g_pSysInterface->m_engine->GeomPtrToRef(m_geom), m_hitmanAs);
            m_geom->Hide(true);
            m_geom->m_pBaseGeom->MakeDynamic(false);
            m_geom->MakeInactive();
        }
        else
            MakeVisible();
    }
    ZGEOM* hitmanAs = g_pSysInterface->m_engine->GeomRefToPtr(m_hitmanAs);
    if (hitmanAs)
        hitmanAs->IsDerivedFrom(ZGROUP::TypeID);
}

void CClothBundle::LoadInit(DBREAD& input)
{
    m_hitmanAs = input;
    m_managed = static_cast<unsigned int>(input) != 0;
    m_changeClothes = REH2_REGISTER_MESSAGE("MSG_CHANGECLOTHES", 133);
}

int CClothBundle::Command(unsigned short message, void*)
{
    if (message == m_changeClothes)
    {
        BundleClothesRequest request;
        request.source = m_geom;
        request.outfit = g_pSysInterface->m_engine->GeomRefToPtr(m_hitmanAs);
        g_pSysInterface->m_engine->GeomRefToPtr(m_hitmanAs);
        REF ref = ReadSceneCom("HitmanGround");
        ZGEOM* ground = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        m_geom->SendCommand(ground, m_changeClothes, &request);
        RemoveCUIAction(m_geom, m_action);
    }
    return 0;
}

inline void CClothBundle::AddAction()
{
    AddCUIAction(m_geom, m_action, m_action, ACTION_TYPE_CHANGE_CLOTHES, m_changeClothes,
        g_pSysInterface->m_engine->GeomPtrToRef(m_geom), 100, 200);
}

void CClothBundle::MakeVisible()
{
    ActivateBundle(m_geom);
    AddAction();
}

bool CClothBundle::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_hitmanAs;
    *save << m_action;
    return true;
}

bool CClothBundle::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    LoadInit(*GetInput());
    *load >> m_hitmanAs;
    *load >> &m_action;
    return true;
}

void CClothBundle::InitData(REF hitmanAs)
{
    m_hitmanAs = hitmanAs;
    AddAction();
}

__declspec(dllexport) ZROUTCLASSINFO ZGROUP_ClothBundleControl_ClassInfo(
    "ZGROUP_ClothBundleControl", sizeof(CClothBundleControl), 0, "ClothBundleControl", "ZGROUP",
    1000, EventType::Init,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CClothBundleControl>::AllocOne);

CClothBundleControl::CClothBundleControl()
{
    m_list = new REFTAB(4, 7);
    SetSceneObjectRef("ClothBundleControl", this);
}

CClothBundleControl::~CClothBundleControl()
{
    if (m_list)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_list, it, entry)
            delete reinterpret_cast<SClothBundleInfo*>(entry)->bundles;
        delete m_list;
    }
}

void CClothBundleControl::Init(ZGROUP*, DBREAD&)
{
    if (m_list)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_list, it, entry)
        {
            SClothBundleInfo* info = reinterpret_cast<SClothBundleInfo*>(entry);
            const unsigned long& hitmanAs = info->hitmanAs;
            g_pSysInterface->m_engine->GeomRefToPtr(hitmanAs);
            info->bundles->Count();
        }
    }
}

inline CClothBundleControl::SClothBundleInfo* CClothBundleControl::AddInfo()
{
    // REFTAB::Add returns the word after the stored reference.
    return reinterpret_cast<SClothBundleInfo*>(m_list->Add(0) - 1);
}

void CClothBundleControl::AddClothBundleToList(REF bundle, REF hitmanAs)
{
    SClothBundleInfo* info = GetClothBundleInfo(hitmanAs);
    if (!info)
    {
        info = AddInfo();
        info->hitmanAs = hitmanAs;
        info->bundles = new REFTAB(2, 0);
    }
    info->bundles->Add(bundle);
}

// SLUS also retains a bulk loader. Its per-entry insertion is
// the same lookup, creation and append as AddClothBundleToList.
inline void CClothBundleControl::InitClothBundles(REFTAB* bundles)
{
    if (bundles)
    {
        RefRun it;
        REH2_FOR_EACH_REF(bundles, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            CClothBundle* bundle = static_cast<CClothBundle*>(geom->FindEvent("ClothBundle"));
            AddClothBundleToList(ref, bundle->GetHitmanAs());
        }
    }
}

CClothBundleControl::SClothBundleInfo* CClothBundleControl::GetClothBundleInfo(REF hitmanAs)
{
    if (m_list)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_list, it, entry)
        {
            SClothBundleInfo* info = reinterpret_cast<SClothBundleInfo*>(entry);
            if (info->hitmanAs == hitmanAs)
                return info;
        }
    }
    return 0;
}

ZGEOM* CClothBundleControl::CreateBundle(float* matrix, float* position, REF hitmanAs)
{
    g_pSysInterface->m_engine->GeomRefToPtr(hitmanAs);
    SClothBundleInfo* info = GetClothBundleInfo(hitmanAs);
    if (!info)
        return 0;
    ZGEOM* bundle = FindBestClothBundle(position, info);
    bundle->SetRootTM(matrix, position);
    return bundle;
}

ZGEOM* CClothBundleControl::FindBestClothBundle(float* position, SClothBundleInfo* info)
{
    RefRun it;
    if (info->bundles)
    {
        REH2_FOR_EACH_REF(info->bundles, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (!geom->m_pBaseGeom->Active())
                return geom;
        }
    }
    ZGEOM* best = 0;
    float distance = -1.0f;
    if (info->bundles)
    {
        REH2_FOR_EACH_REF(info->bundles, it, ref)
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            float point[3];
            point[0] = point[1] = point[2] = 0.0f;
            geom->GetRootPoint(point);
            vsub(point, position);
            // EE calls vlen here. Windows adds the Y and Z squares first.
            float length = sqrt(point[0] * point[0] + (point[1] * point[1] + point[2] * point[2]));
            if (length >= distance)
            {
                distance = length;
                best = geom;
            }
        }
    }
    return best;
}

bool CClothBundleControl::Save(ZSaveGame* save)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    *save << m_list->Count();
    if (m_list)
    {
        RefRun it;
        REH2_FOR_EACH_REF_PTR(m_list, it, entry)
        {
            SClothBundleInfo* info = reinterpret_cast<SClothBundleInfo*>(entry);
            *save << info->hitmanAs;
            *save << info->bundles->Count();
            if (info->bundles)
            {
                RefRun inner;
                REH2_FOR_EACH_REF(info->bundles, inner, ref)
                    *save << ref;
            }
        }
    }
    return true;
}

bool CClothBundleControl::Load(ZLoadGame* load)
{
    m_flags &= ~EventFlag::SaveLoadPending;
    int count;
    *load >> count;
    while (count > 0)
    {
        SClothBundleInfo* info = AddInfo();
        info->bundles = new REFTAB(2, 0);
        *load >> info->hitmanAs;
        int n;
        *load >> n;
        while (n > 0)
        {
            REF ref;
            *load >> ref;
            info->bundles->Add(ref);
            --n;
        }
        --count;
    }
    return true;
}

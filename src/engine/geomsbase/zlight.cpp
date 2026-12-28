#include "engine/geomsbase/zlight.h"
#include "engine/geomsbase/geomrefs.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/system/module_debug.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/drawing/prims.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/bounds_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/ListUser.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"

__declspec(dllexport) ZGEOMCLASSINFO ZLIGHT_ClassInfo("ZLIGHT", sizeof(ZLIGHT), "ZGEOM", ZLIGHT::TypeID, 0, 0, 0);
__declspec(dllexport) ZGEOMCLASSINFO ZSPOTLIGHT_ClassInfo("ZSPOTLIGHT", sizeof(ZSPOTLIGHT),
    "ZLIGHT", ZSPOTLIGHT::TypeID, 0, 0, ZGEOMAllocator<ZSPOTLIGHT>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZSPOTLIGHTSQUARE_ClassInfo("ZSPOTLIGHTSQUARE", sizeof(ZSPOTLIGHTSQUARE),
    "ZLIGHT", ZSPOTLIGHTSQUARE::TypeID, 0, 0, ZGEOMAllocator<ZSPOTLIGHTSQUARE>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZOMNILIGHT_ClassInfo("ZOMNILIGHT", sizeof(ZOMNILIGHT),
    "ZLIGHT", ZOMNILIGHT::TypeID, 0, 0, ZGEOMAllocator<ZOMNILIGHT>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZUSERLIGHT_ClassInfo("ZUSERLIGHT", sizeof(ZUSERLIGHT),
    "ZLIGHT", ZUSERLIGHT::TypeID, 0, 0, ZGEOMAllocator<ZUSERLIGHT>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZGateLightMaster_ClassInfo("ZGateLightMaster", sizeof(ZGateLightMaster),
    "ZOMNILIGHT", ZGateLightMaster::TypeID, 0, 0, ZGEOMAllocator<ZGateLightMaster>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZGateLightSpotMaster_ClassInfo("ZGateLightSpotMaster", sizeof(ZGateLightSpotMaster),
    "ZSPOTLIGHT", ZGateLightSpotMaster::TypeID, 0, 0, ZGEOMAllocator<ZGateLightSpotMaster>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZGateLightSquareSpotMaster_ClassInfo("ZGateLightSquareSpotMaster", sizeof(ZGateLightSquareSpotMaster),
    "ZSPOTLIGHTSQUARE", ZGateLightSquareSpotMaster::TypeID, 0, 0, ZGEOMAllocator<ZGateLightSquareSpotMaster>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZGateLightOmni_ClassInfo("ZGateLightOmni", sizeof(ZGateLightOmni),
    "ZOMNILIGHT", ZGateLightOmni::TypeID, 0, 0, ZGEOMAllocator<ZGateLightOmni>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZGateLightSpot_ClassInfo("ZGateLightSpot", sizeof(ZGateLightSpot),
    "ZSPOTLIGHT", ZGateLightSpot::TypeID, 0, 0, ZGEOMAllocator<ZGateLightSpot>::AllocOne);
__declspec(dllexport) ZGEOMCLASSINFO ZGateLightSquareSpot_ClassInfo("ZGateLightSquareSpot", sizeof(ZGateLightSquareSpot),
    "ZSPOTLIGHTSQUARE", ZGateLightSquareSpot::TypeID, 0, 0, ZGEOMAllocator<ZGateLightSquareSpot>::AllocOne);

ZLIGHT::ZLIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZGEOM(info, name, base), m_lightCon(0)
{
    if (g_pSysInterface->m_engine->m_bLightDisplay)
        m_control |= Displayed;
}

ZLIGHT::~ZLIGHT()
{
    m_pBaseGeom->LightNotifyPotentialDetachment(false);
}

void ZLIGHT::Activate(bool active)
{
    ZGEOM::Activate(active);
    m_lightCon |= AttributeChanged;
    if (m_pBaseGeom->ListId())
    {
        if (active)
        {
            m_pBaseGeom->SetControl(BaseGeomControl::LightChanges, BaseGeomControl::Inactive);
            CListUser* lists = g_pSysInterface->m_engine->GetListUser();
            if (lists)
                lists->NotifyAllMembers(m_pBaseGeom);
        }
        else
        {
            m_pBaseGeom->SetControl(BaseGeomControl::LightingDirty | BaseGeomControl::Inactive, 0);
            CListUser* lists = g_pSysInterface->m_engine->GetListUser();
            if (lists)
            {
                m_pBaseGeom->LightNotifyPotentialDetachment(false);
                lists->NotifyAllMembers(m_pBaseGeom);
            }
        }
    }
}

bool ZLIGHT::Save(ZSaveGame* save)
{
    if (!ZGEOM::Save(save))
        return false;
    *save << m_lightCon;
    return true;
}

bool ZLIGHT::Load(ZLoadGame* load)
{
    if (!ZGEOM::Load(load))
        return false;
    *load >> m_lightCon;
    return true;
}

void ZLIGHT::Enable()
{
    m_pBaseGeom->SetControl(0, BaseGeomControl::Invisible);
    m_lightCon &= ~Disabled;
    m_lightCon |= AttributeChanged;
}

void ZLIGHT::Disable()
{
    m_pBaseGeom->SetControl(BaseGeomControl::Invisible, 0);
    m_lightCon |= Disabled | AttributeChanged;
}

void ZLIGHT::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    if (block->GetType() == DataTag::Double)
    {
        // Earlier Windows passes the parent name to a UPrintFOnce warning (line 113).
        (char*)Parent()->CalcTotalName(true);
        // Consume the older payload. Only the final adjustment flag survives.
        float first, second, third;
        block->Get(&first, 1);
        block->Get(&second, 1);
        if (block->GetType() == DataTag::Long)
        {
            int option;
            block->Get(&option, 1);
            block->Get(&third, 1);
        }
        else
        {
            int value1, value2, value3;
            block->Get(&third, 1);
            block->Get(&value1, 1);
            block->Get(&value2, 1);
            block->Get(&value3, 1);
        }
    }

    int castShadows, local, parentBound;
    block->Get(&castShadows, 1);
    block->Get(&local, 1);
    block->Get(&parentBound, 1);
    block->NextBlock();
    m_lightCon &= ~ParentBound;
    if (parentBound)
        m_lightCon |= ParentBound;
    m_pBaseGeom->CalcMaxMin();
}

void ZLIGHT::CopyData(const ZGEOM* source)
{
    m_lightCon = static_cast<const ZLIGHT*>(source)->m_lightCon;
    ZGEOM::CopyData(source);
    if (g_pSysInterface->m_engine->m_bLightDisplay)
        m_control |= Displayed;
}

bool ZLIGHT::DisableParentBoundAdjust()
{
    if (m_control & Displayed)
        return false;
    if (m_lightCon & ParentBound)
        return false;
    return true;
}

void ZLIGHT::CalcCenSize()
{
    if (m_pBaseGeom->Prim())
    {
        g_pSysInterface->m_renderer->m_frame->CalcPrimCenSize(
            m_pBaseGeom->Prim(), m_pBaseGeom->Cen(), m_pBaseGeom->Size());
        m_pBaseGeom->SetRadius(BoundsRadius(m_pBaseGeom->Size()));
    }
}

eGlobalTreeType ZLIGHT::GetBoundTreeType()
{
    return GT_Lights;
}

void ZLIGHT::MakeLightUnique()
{
    unsigned int handle = m_pBaseGeom->Prim();
    if (!g_pSysInterface->m_renderer->m_frame->IsPrimUnique(handle))
    {
        ZBaseGeom* node = m_pBaseGeom;
        unsigned int prim = node->Prim();
        node->SetPrim(g_pSysInterface->m_renderer->m_frame->CopyPrim(prim, 0));
    }
}

ZSPOTLIGHT::ZSPOTLIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIGHT(info, name, base)
{
}

ZSPOTLIGHT::~ZSPOTLIGHT()
{
}

#include "engine/geomsbase/zlight_inline.h"

static inline void SetLightBounds(ZLIGHT* light, const float* upper, const float* lower)
{
    float extent[3];
    BoundsMidpoint(extent, upper, lower);
    light->m_pBaseGeom->SetCen(extent);
    vsub(extent, upper, extent);
    light->m_pBaseGeom->SetRadius(BoundsRadius(extent));
    light->m_pBaseGeom->SetSize(extent);
}

template<class T>
static inline void CalcSpotBounds(ZLIGHT* light, const T& data)
{
    float distance = data.fFarRange * fast_cos(data.fFallOff);
    float radius = distance * RenderTan(data.fFallOff);
    float upper[3], lower[3];
    vset(upper, radius, radius, data.fFarRange);
    vset(lower, -radius, -radius, 0.0f);
    SetLightBounds(light, upper, lower);
}

bool ZSPOTLIGHT::Save(ZSaveGame* save)
{
    if (!ZLIGHT::Save(save))
        return false;
    return true;
}

bool ZSPOTLIGHT::Load(ZLoadGame* load)
{
    if (!ZLIGHT::Load(load))
        return false;
    return true;
}

void ZSPOTLIGHT::CopyDataBlock(DBLK* block)
{
    ZLIGHT::CopyDataBlock(block);
    if (block->GetType() == DataTag::Double)
    {
        float first, second, third;
        block->Get(&first, 1);
        block->Get(&second, 1);
        block->Get(&third, 1);
    }
    block->NextBlock();
}

void ZSPOTLIGHT::CopyData(const ZGEOM* source)
{
    ZLIGHT::CopyData(source);
    IsDerivedFrom(ZSPOTLIGHT::TypeID);
}

void ZSPOTLIGHT::CalcCenSize()
{
    unsigned int handle = m_pBaseGeom->Prim();
    if (handle)
    {
        SPrimLightSpot data;
        g_pSysInterface->m_renderer->m_frame->GetSpotLightData(handle, &data);
        CalcSpotBounds(this, data);
    }
}

void ZSPOTLIGHT::Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position)
{
    if (!(m_control & Displayed))
        return;
    SPrimLightSpot data;
    ReadLight(this, data);
    render->DrawSpotPrim(matrix, position, view, (m_control & Selected) != 0);
    render->DrawSpotFallOffPrim(matrix, position, data.fFallOff, data.fFarRange);
    render->DrawSpotHotSpotPrim(matrix, position, data.fHotSpot, data.fNearRange);
}

void ZSPOTLIGHT::SetMultiplier(float value)
{
    SPrimLightSpot data;
    SetLightMultiplier(this, data, value);
}

void ZSPOTLIGHT::SetDiffuseColor(unsigned int color)
{
    SPrimLightSpot data;
    SetLightDiffuseColor(this, data, color);
}

float ZSPOTLIGHT::GetHotSpotAngle() const
{
    SPrimLightSpot data;
    ReadLight(this, data);
    return data.fHotSpot;
}

float ZSPOTLIGHT::GetFallOffAngle() const
{
    SPrimLightSpot data;
    ReadLight(this, data);
    return data.fFallOff;
}

float ZSPOTLIGHT::GetNearRange() const
{
    SPrimLightSpot data;
    ReadLight(this, data);
    return data.fNearRange;
}

float ZSPOTLIGHT::GetFarRange() const
{
    SPrimLightSpot data;
    ReadLight(this, data);
    return data.fFarRange;
}

ZSPOTLIGHTSQUARE::ZSPOTLIGHTSQUARE(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIGHT(info, name, base)
{
}

ZSPOTLIGHTSQUARE::~ZSPOTLIGHTSQUARE()
{
}

bool ZSPOTLIGHTSQUARE::Save(ZSaveGame* save)
{
    if (!ZLIGHT::Save(save))
        return false;
    return true;
}

bool ZSPOTLIGHTSQUARE::Load(ZLoadGame* load)
{
    if (!ZLIGHT::Load(load))
        return false;
    return true;
}

void ZSPOTLIGHTSQUARE::CopyDataBlock(DBLK* block)
{
    ZLIGHT::CopyDataBlock(block);
    block->NextBlock();
}

void ZSPOTLIGHTSQUARE::CopyData(const ZGEOM* source)
{
    ZLIGHT::CopyData(source);
    IsDerivedFrom(ZSPOTLIGHTSQUARE::TypeID);
}

void ZSPOTLIGHTSQUARE::CalcCenSize()
{
    unsigned int handle = m_pBaseGeom->Prim();
    if (handle)
    {
        SPrimLightSpotSquare data;
        g_pSysInterface->m_renderer->m_frame->GetSpotLightSquareData(handle, &data);
        CalcSpotBounds(this, data);
    }
}

void ZSPOTLIGHTSQUARE::Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position)
{
    if (!(m_control & Displayed))
        return;
    SPrimLightSpotSquare data;
    ReadLight(this, data);
    float nearRange = data.fNearRange;
    float fallOff = data.fFallOff;
    float farRange = data.fFarRange;
    float hotSpot = data.fHotSpot;
    float aspect = data.fAspect;
    render->DrawSquareSpotHotSpotPrim(matrix, position, hotSpot, nearRange, aspect);
    render->DrawSquareSpotFallOffPrim(matrix, position, fallOff, farRange, aspect);
}

void ZSPOTLIGHTSQUARE::SetMultiplier(float value)
{
    SPrimLightSpotSquare data;
    SetLightMultiplier(this, data, value);
}

void ZSPOTLIGHTSQUARE::SetDiffuseColor(unsigned int color)
{
    SPrimLightSpotSquare data;
    SetLightDiffuseColor(this, data, color);
}

ZOMNILIGHT::ZOMNILIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIGHT(info, name, base)
{
}

ZOMNILIGHT::~ZOMNILIGHT()
{
}

void ZOMNILIGHT::CopyDataBlock(DBLK* block)
{
    ZLIGHT::CopyDataBlock(block);
    block->NextBlock();
}

void ZOMNILIGHT::Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position)
{
    if (!(m_control & Displayed))
        return;
    render->DrawOmniPrim(matrix, position, view, (m_control & Selected) != 0);
    SPrimLightOmni data;
    ReadLight(this, data);
    float scale[3];
    scale[2] = scale[1] = scale[0] = data.fFarRange;
    render->DrawOmniFallOffPrim(matrix, position, scale);
    vset(scale, data.fNearRange, data.fNearRange, data.fNearRange);
    render->DrawOmniHotSpotPrim(matrix, position, scale);
}

void ZOMNILIGHT::SetMultiplier(float value)
{
    SPrimLightOmni data;
    SetLightMultiplier(this, data, value);
}

void ZOMNILIGHT::SetDiffuseColor(unsigned int color)
{
    SPrimLightOmni data;
    SetLightDiffuseColor(this, data, color);
}

void ZOMNILIGHT::SetNearRange(float value)
{
    MakeLightUnique();
    SPrimLightOmni data;
    ReadLight(this, data);
    data.fNearRange = value;
    WriteLight(this, data);
}

void ZOMNILIGHT::SetFarRange(float value)
{
    MakeLightUnique();
    SPrimLightOmni data;
    ReadLight(this, data);
    data.fFarRange = value;
    WriteLight(this, data);
}

float ZOMNILIGHT::GetNearRange() const
{
    SPrimLightOmni data;
    ReadLight(this, data);
    return data.fNearRange;
}

float ZOMNILIGHT::GetFarRange() const
{
    SPrimLightOmni data;
    ReadLight(this, data);
    return data.fFarRange;
}

ZUSERLIGHT::ZUSERLIGHT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIGHT(info, name, base)
{
}

ZUSERLIGHT::~ZUSERLIGHT()
{
}

inline void ZUSERLIGHT::SetLightData(SPrimLightOmni& data) const
{
    data.lDiffuseColor = m_diffuseColor;
    data.fMultiplier = m_multiplier;
    data.fNearRange = m_nearRange;
    data.fFarRange = m_farRange;
}

inline void ZUSERLIGHT::SetSpotAngles(SPrimLightSpot& data) const
{
    data.fHotSpot = m_hotSpot * (3.14159265f / 180.0f);
    data.fFallOff = m_fallOff * (3.14159265f / 180.0f);
}

void ZUSERLIGHT::CopyDataBlock(DBLK* block)
{
    ZLIGHT::CopyDataBlock(block);
    block->Get(&m_type, 1);
    block->Get(&m_diffuseColor, 1);
    block->Get(&m_colorEnvBack, 1);
    block->Get(&m_multiplier, 1);
    block->Get(&m_nearRange, 1);
    block->Get(&m_farRange, 1);
    block->Get(&m_hotSpot, 1);
    block->Get(&m_fallOff, 1);
    block->Get(&m_aspect, 1);
    block->NextBlock();

    // Windows and SLUS request the omni allocation in all three cases.
    switch (m_type)
    {
    case Omni:
        {
            m_pBaseGeom->SetPrim(Prims()->CreateUserLight(SPrimLight::Omni));
            SPrimLightOmni data;
            SetLightData(data);
            WriteLight(this, data);
        }
        break;
    case Spot:
        {
            m_pBaseGeom->SetPrim(Prims()->CreateUserLight(SPrimLight::Omni));
            SPrimLightSpot data;
            SetLightData(data);
            SetSpotAngles(data);
            WriteLight(this, data);
        }
        break;
    case SpotSquare:
        {
            m_pBaseGeom->SetPrim(Prims()->CreateUserLight(SPrimLight::Omni));
            SPrimLightSpotSquare data;
            SetLightData(data);
            SetSpotAngles(data);
            data.fAspect = m_aspect;
            WriteLight(this, data);
        }
        break;
    case Environment:
        ModuleDebugBreak();
        break;
    }
    if (g_pSysInterface->m_engine->GetListUser())
    {
        CalcCenSize();
        m_lightCon |= AttributeChanged;
    }
}

void ZUSERLIGHT::CalcCenSize()
{
    if (m_pBaseGeom->Prim())
    {
        float upper[3], lower[3];
        vset(upper, m_farRange, m_farRange, m_farRange);
        vset(lower, -m_farRange, -m_farRange, -m_farRange);
        SetLightBounds(this, upper, lower);
    }
}

void ZUSERLIGHT::Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position)
{
    if (!(m_control & Displayed))
        return;
    switch (m_type)
    {
    case Omni:
        {
            render->DrawOmniPrim(matrix, position, view, (m_control & Selected) != 0);
            float scale[3];
            vset(scale, m_farRange, m_farRange, m_farRange);
            render->DrawOmniFallOffPrim(matrix, position, scale);
            vset(scale, m_nearRange, m_nearRange, m_nearRange);
            render->DrawOmniHotSpotPrim(matrix, position, scale);
        }
        break;
    case Spot:
    case SpotSquare:
        render->DrawSpotPrim(matrix, position, view, (m_control & Selected) != 0);
        render->DrawSpotFallOffPrim(matrix, position, m_fallOff, m_farRange);
        render->DrawSpotHotSpotPrim(matrix, position, m_hotSpot, m_nearRange);
        break;
    }
}

enum GateLightOperation
{
    GateLightEnable,
    GateLightDisable,
    GateLightMultiply
};

static inline void UpdateGateLights(REFTAB*& lights, GateLightOperation operation, float value = 0.0f)
{
    if (!lights)
        return;
    RefRun run;
    REH2_FOR_EACH_REF(lights, run, ref)
    {
        ZLIGHT* light = static_cast<ZLIGHT*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        if (light)
        {
            if (operation == GateLightMultiply)
                light->SetMultiplier(value);
            else if (operation == GateLightEnable)
                light->Enable();
            else
                light->Disable();
        }
    }
}

// The three gate lights read the same two ZGEOMREF inputs.
// The helper boundary and C++ names are inferred.
static inline void ReadGateLightRefs(DBLK* block, REF& masterLight, REF& gate)
{
    block->Get(&masterLight, 1);
    block->Get(&gate, 1);
    block->NextBlock();
}

ZGateLightOmni::ZGateLightOmni(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZOMNILIGHT(info, name, base)
{
}

ZGateLightOmni::~ZGateLightOmni()
{
}

void ZGateLightOmni::CopyDataBlock(DBLK* block)
{
    ZOMNILIGHT::CopyDataBlock(block);
    ReadGateLightRefs(block, m_masterLight, m_gate);
}

void ZGateLightOmni::MakeLightUnique()
{
}

ZGateLightSpot::ZGateLightSpot(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSPOTLIGHT(info, name, base)
{
}

ZGateLightSpot::~ZGateLightSpot()
{
}

void ZGateLightSpot::CopyDataBlock(DBLK* block)
{
    ZSPOTLIGHT::CopyDataBlock(block);
    ReadGateLightRefs(block, m_masterLight, m_gate);
}

void ZGateLightSpot::MakeLightUnique()
{
}

ZGateLightSquareSpot::ZGateLightSquareSpot(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSPOTLIGHTSQUARE(info, name, base)
{
}

ZGateLightSquareSpot::~ZGateLightSquareSpot()
{
}

void ZGateLightSquareSpot::CopyDataBlock(DBLK* block)
{
    ZSPOTLIGHTSQUARE::CopyDataBlock(block);
    ReadGateLightRefs(block, m_masterLight, m_gate);
}

void ZGateLightSquareSpot::MakeLightUnique()
{
}

// A master stores a GateLights table. Its entries may have a
// different light type from the master.
static inline void ReadGateLightRefs(DBLK* block, REFTAB* lights)
{
    block->Get(lights);
    block->NextBlock();
}

ZGateLightMaster::ZGateLightMaster(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZOMNILIGHT(info, name, base)
{
    m_gateLights = new REFTAB(4);
}

ZGateLightMaster::~ZGateLightMaster()
{
    DeleteGeomRefTable(m_gateLights);
}

void ZGateLightMaster::CopyDataBlock(DBLK* block)
{
    ZOMNILIGHT::CopyDataBlock(block);
    ReadGateLightRefs(block, m_gateLights);
}

void ZGateLightMaster::SetMultiplier(float value)
{
    UpdateGateLights(m_gateLights, GateLightMultiply, value);
    ZOMNILIGHT::SetMultiplier(value);
}

void ZGateLightMaster::Enable()
{
    UpdateGateLights(m_gateLights, GateLightEnable);
    ZLIGHT::Enable();
}

void ZGateLightMaster::Disable()
{
    UpdateGateLights(m_gateLights, GateLightDisable);
    ZLIGHT::Disable();
}

ZGateLightSpotMaster::ZGateLightSpotMaster(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSPOTLIGHT(info, name, base)
{
    m_gateLights = new REFTAB(4);
}

ZGateLightSpotMaster::~ZGateLightSpotMaster()
{
    DeleteGeomRefTable(m_gateLights);
}

void ZGateLightSpotMaster::CopyDataBlock(DBLK* block)
{
    ZSPOTLIGHT::CopyDataBlock(block);
    ReadGateLightRefs(block, m_gateLights);
}

void ZGateLightSpotMaster::SetMultiplier(float value)
{
    UpdateGateLights(m_gateLights, GateLightMultiply, value);
    ZSPOTLIGHT::SetMultiplier(value);
}

void ZGateLightSpotMaster::Enable()
{
    UpdateGateLights(m_gateLights, GateLightEnable);
    ZLIGHT::Enable();
}

void ZGateLightSpotMaster::Disable()
{
    UpdateGateLights(m_gateLights, GateLightDisable);
    ZLIGHT::Disable();
}

ZGateLightSquareSpotMaster::ZGateLightSquareSpotMaster(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSPOTLIGHTSQUARE(info, name, base)
{
    m_gateLights = new REFTAB(4);
}

ZGateLightSquareSpotMaster::~ZGateLightSquareSpotMaster()
{
    DeleteGeomRefTable(m_gateLights);
}

void ZGateLightSquareSpotMaster::CopyDataBlock(DBLK* block)
{
    ZSPOTLIGHTSQUARE::CopyDataBlock(block);
    ReadGateLightRefs(block, m_gateLights);
}

void ZGateLightSquareSpotMaster::SetMultiplier(float value)
{
    UpdateGateLights(m_gateLights, GateLightMultiply, value);
    ZSPOTLIGHTSQUARE::SetMultiplier(value);
}

void ZGateLightSquareSpotMaster::Enable()
{
    UpdateGateLights(m_gateLights, GateLightEnable);
    ZLIGHT::Enable();
}

void ZGateLightSquareSpotMaster::Disable()
{
    UpdateGateLights(m_gateLights, GateLightDisable);
    ZLIGHT::Disable();
}

char* ZLightParameters =
    "bool CastShadows=0;"
    "bool Local=0;"
    "bool ParentBound=FALSE;";

char* ZSpotLightParameters = "";

char* ZSpotLightSquareParameters = "";

char* ZUserLightParameters =
    "enum Type={Omni,Spot,SpotSquare,Environment};"
    "color Color;"
    "color ColorEnvBack;"
    "float Multiplier;"
    "float NearRange;"
    "float FarRange;"
    "float HotSpotAngle;"
    "float FallOffAngle;"
    "float fAspectSquare;";

char* ZGateLightParameters =
    "ZGEOMREF MasterLight;"
    "ZGEOMREF Gate;";

char* ZGateLightMasterParameters =
    "ZGEOMREFTAB GateLights;";

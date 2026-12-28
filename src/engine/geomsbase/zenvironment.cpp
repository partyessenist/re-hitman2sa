#include "engine/geomsbase/zenvironment.h"
#include "zgroup.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zlight_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZENVIRONMENT_ClassInfo("ZENVIRONMENT", sizeof(ZENVIRONMENT), "ZLIGHT",
    ZENVIRONMENT::TypeID, 0, 0, ZGEOMAllocator<ZENVIRONMENT>::AllocOne);

ZENVIRONMENT::ZENVIRONMENT(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZLIGHT(info, name, base)
{
    m_lightCon = AmbientEnable | FogEnable;
    m_characterLight = this;
    m_characterShadow = this;
}

ZENVIRONMENT::~ZENVIRONMENT()
{
}

bool ZENVIRONMENT::Save(ZSaveGame* save)
{
    if (!ZLIGHT::Save(save))
        return false;
    return true;
}

bool ZENVIRONMENT::Load(ZLoadGame* load)
{
    if (!ZLIGHT::Load(load))
        return false;
    return true;
}

void ZENVIRONMENT::CopyDataBlock(DBLK* block)
{
    ZLIGHT::CopyDataBlock(block);
    int ambientEnable = 1, fogEnable = 1, characterLight = 0, characterShadow = 0;
    if (block->GetType() == DataTag::Float)
    {
        // Earlier Windows passes the parent name to UPrintFOnce and UPrintF warnings (lines 59 and 64).
        (char*)Parent()->CalcTotalName(true);
        if (block->GetType() == DataTag::Long)
        {
            int value;
            block->Get(&value, 1);
        }
        else
        {
            (char*)Parent()->CalcTotalName(true);
            float value[3];
            block->Get(value, 1);
            block->Get(value + 1, 1);
            block->Get(value + 2, 1);
        }
    }
    block->Get(&ambientEnable, 1);
    block->Get(&fogEnable, 1);
    if (block->GetType() == DataTag::Long)
        block->Get(&characterLight, 1);
    if (block->GetType() == DataTag::Long)
        block->Get(&characterShadow, 1);

    m_lightCon &= ~(AmbientEnable | FogEnable);
    if (ambientEnable)
        m_lightCon |= AmbientEnable;
    if (fogEnable)
        m_lightCon |= FogEnable;
    if (characterLight)
        m_lightCon |= CharacterLight;
    if (characterShadow)
        m_lightCon |= CharacterShadow;
    block->NextBlock();
}

void ZENVIRONMENT::CopyData(const ZGEOM* source)
{
    ZLIGHT::CopyData(source);
}

void ZENVIRONMENT::ClassInit()
{
    if (m_lightCon & (CharacterLight | CharacterShadow))
        return;

    ZENVIRONMENT* light = static_cast<ZENVIRONMENT*>(
        static_cast<ZGROUP*>(Parent())->FindGeom("*_env_character*", 0));
    while (light)
    {
        if (light->Parent() == Parent())
        {
            if (light->m_lightCon & CharacterLight)
                m_characterLight = light;
            if (light->m_lightCon & CharacterShadow)
                m_characterShadow = light;
        }
        ZBaseGeom* start = light->m_pBaseGeom;
        light = static_cast<ZENVIRONMENT*>(
            static_cast<ZGROUP*>(Parent())->FindGeom("*_env_character*", start));
    }
}

bool ZENVIRONMENT::DisableParentBoundAdjust()
{
    return false;
}

void ZENVIRONMENT::CalcCenSize()
{
    float zero[3] = { 0.0f, 0.0f, 0.0f };
    m_pBaseGeom->SetCen(zero);
    m_pBaseGeom->SetSize(zero);
    m_pBaseGeom->SetRadius(0.0f);
}

void ZENVIRONMENT::Draw(ZRender*, ZCAMERA*, const float*, const float*)
{
}

void ZENVIRONMENT::SetMultiplier(float value)
{
    SPrimLightDirectional data;
    SetLightMultiplier(this, data, value);
}

char* ZEnvironmentParameters =
    "bool AmbientEnable=1;"
    "bool FogEnable=1;"
    "bool CharacterLight=false;"
    "bool CharacterShadow=false;";

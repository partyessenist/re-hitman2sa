#define REH2_INLINE_TIME_CONVERSION
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/drawing/renderbase.h"
#include "engine/zwindows/wingfx.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "hitman2/characters/hitmanground.h"
#include "hitman2/gui/ZOnScreenDisplay.h"
#include "hitman2/gui/weaponammo.h"
#include "hitman2/gui/display_inline.h"
#include <string.h>
#include "engine/geomsextend/zitem.h"

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_WeaponAmmo_ClassInfo(
    "ZWINGROUP_WeaponAmmo", sizeof(CWeaponAmmo), 0, "WeaponAmmo", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CWeaponAmmo>::AllocOne);

CWeaponAmmo::CWeaponAmmo()
    : m_item(0), m_count(0), m_hideName(false), m_updated(false), m_active(false)
{
}

void CWeaponAmmo::Init(ZWINGROUP*, DBREAD& input)
{
    ReadInput(input);
}

static inline void ReadWeaponFrame(DisplayFrame& frame, DBREAD& input)
{
    frame.border = static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)input));
    frame.backlight = static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr((unsigned int)input));
}

void CWeaponAmmo::ReadInput(DBREAD& input)
{
    ReadWeaponFrame(m_weaponFrame, input);
    ReadWeaponFrame(m_spareAmmoFrame, input);
    ReadWeaponFrame(m_largeClipsFrame, input);
    m_fontRef = input;
    m_namePos[0] = m_namePos[1] = m_namePos[2] = 0.0f;
    m_weaponFramePos[0] = m_weaponFramePos[1] = m_weaponFramePos[2] = 0.0f;
    m_sparePos[0] = m_sparePos[1] = m_sparePos[2] = 0.0f;
    m_spareAmmoFramePos[0] = m_spareAmmoFramePos[1] = m_spareAmmoFramePos[2] = 0.0f;
    m_countPos[0] = m_countPos[1] = m_countPos[2] = 0.0f;
    m_largeClipsFramePos[0] = m_largeClipsFramePos[1] = m_largeClipsFramePos[2] = 0.0f;
    SetSceneGeomRef("WeaponDisplay", m_geom);
}

static inline ZOnScreenDisplay* WeaponDisplayOwner()
{
    return static_cast<ZOnScreenDisplay*>(g_pSysInterface->m_engine->GeomRefToPtr(
        ReadSceneCom("ObjectDrawOSD")));
}

void CWeaponAmmo::Init2()
{
    ZWinGfxHandler* gfx = GetSystem()->GetGfxHandler();
    m_nameLabel = gfx->CreateText(m_geom, "");
    m_spareLabel = gfx->CreateText(m_geom, "");
    m_countLabel = gfx->CreateText(m_geom, "");
    ZFONT* font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(m_fontRef));
    if (font)
    {
        m_nameLabel->SetFont(font);
        m_spareLabel->SetFont(font);
        m_countLabel->SetFont(font);
    }
    InitLocations();
    m_display = WeaponDisplayOwner();
}

void CWeaponAmmo::End()
{
}

void CWeaponAmmo::FrameUpdate()
{
    UpdateDisplay();
}

// The virtual setters reload the label from the owning window.
static inline void SetAmmoLabel(ZCHAROBJ*& label, char* text)
{
    label->SetText(text);
    label->SetColor(0u);
    label->SetAlignment(WindowAlign::Right);
}

inline void CWeaponAmmo::DisplaySpare(int spare)
{
    g_pSysInterface->BeforeFormat()->SPrintF(m_buffer, "%d", spare);
    SetAmmoLabel(m_spareLabel, m_buffer);
}

void CWeaponAmmo::UpdateDisplay()
{
    if (!m_noAmmo)
    {
        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(m_item);
        if (weapon)
        {
            int count = weapon->GetProjectilesInMagazine();
            if (count != m_count)
            {
                if (count > m_count)
                {
                    DisplaySpare(GetInventoryAmmoFor(weapon));
                    m_updated = true;
                }
                m_count = count;
                UpdateBullets();
            }
        }
    }
}

void CWeaponAmmo::SetupBulletDisplay()
{
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(m_item);
    int kind = weapon->GetWeaponTemplate()->GetWeaponType();
    if (kind == ZItemTemplateWeapon::Piano || kind == ZItemTemplateWeapon::Knife)
        m_noAmmo = true;
    else
        m_noAmmo = false;
    m_display->SetAmmoNum(0);
    if (!m_noAmmo)
    {
        ZItemTemplateAmmo::AMMOTYPE type = (ZItemTemplateAmmo::AMMOTYPE)weapon->GetAmmoTemplate()->GetAmmoType();
        if (!stricmp(objectName(weapon), "RifleM60"))
            type = ZItemTemplateAmmo::Ammo762;
        m_capacity = weapon->GetProjectilesPerMagazine();
        m_largeClip = m_capacity > OSDDisplaySlot::AmmoCapacity;
        // Both platforms make this query even though only the later result is displayed.
        GetInventoryAmmoFor(weapon);
        m_count = weapon->GetProjectilesInMagazine();
        if (m_count > m_capacity || m_count < 0)
        {
            static_cast<ZItemWeapon*>(m_item)->SetProjectilesInMagazine(m_capacity);
            m_count = m_capacity;
        }
        m_display->SetAmmoType(type, m_largeClip, m_count);
        // Setup obtains the formatter before making the second reserve query.
        g_pSysInterface->BeforeFormat()->SPrintF(m_buffer, "%d", GetInventoryAmmoFor(weapon));
        SetAmmoLabel(m_spareLabel, m_buffer);
    }
}

void CWeaponAmmo::UpdateBullets()
{
    if (m_noAmmo)
        return;
    if (m_largeClip)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(m_buffer, "%d", m_count);
        SetAmmoLabel(m_countLabel, m_buffer);
    }
    else
        m_display->SetAmmoNum(m_count);
}

int CWeaponAmmo::GetInventoryAmmoFor(ZItemWeapon*)
{
    if (g_pSysInterface->m_engine->m_bInfAmmo)
        return 999;
    ZHITMAN2* player = GetHitmanGround();
    return player->GetNumberOfAmmoInWeapon(false, true);
}

void CWeaponAmmo::InitLocations()
{
    float position[3];
    m_weaponFrame.border->m_pBaseGeom->GetPos(position);
    float* size = m_weaponFrame.border->m_pBaseGeom->Size();
    float width = size[0] * 2;
    float height = size[1] * 2;
    float* countSize = m_largeClipsFrame.border->m_pBaseGeom->Size();
    float x = g_pSysInterface->m_currentRender->GetSizeX() - float_floor(DisplayWidthScale(GetSystem()) * 23.0f)
        - width - countSize[0] * 2
        - float_floor(DisplayWidthScale(GetSystem()) * DisplayWidthScale(GetSystem()) * 12.0f);
    m_namePos[0] = x + width - 6.0f;
    m_namePos[1] = position[1] + 20.0f;
    m_weaponFramePos[0] = x;
    m_weaponFramePos[1] = m_namePos[1];

    m_largeClipsFrame.border->m_pBaseGeom->GetPos(position);
    countSize = m_largeClipsFrame.border->m_pBaseGeom->Size();
    m_countPos[0] = x + countSize[0] * 2
        + float_floor(DisplayWidthScale(GetSystem()) * DisplayWidthScale(GetSystem()) * 12.0f) + width - 6.0f;
    m_countPos[1] = height + 23.0f;
    m_largeClipsFramePos[0] = x
        + float_floor(DisplayWidthScale(GetSystem()) * DisplayWidthScale(GetSystem()) * 12.0f) + width;
    m_largeClipsFramePos[1] = m_countPos[1];
    m_sparePos[0] = m_countPos[0];
    m_sparePos[1] = 20.0f;
    m_spareAmmoFramePos[0] = m_largeClipsFramePos[0];
    m_spareAmmoFramePos[1] = 20.0f;
}

bool CWeaponAmmo::Active()
{
    return m_active ? true : false;
}

void CWeaponAmmo::Show(bool show)
{
    if (show)
    {
        if (m_item)
        {
            m_display->SetAmmoNum(m_count);
            Activate(EventType::FrameUpdate);
        }
    }
    else
    {
        m_display->SetAmmoNum(0);
        Deactivate(EventType::FrameUpdate, false);
    }
    m_active = show;
}

void CWeaponAmmo::SetItem(ZItem* item)
{
    m_item = item;
    if (item)
    {
        m_active = true;
        if (!item->IsDerivedFrom(ZItemWeapon::TypeID))
            m_noAmmo = true;
        else
            m_noAmmo = false;
        const char* name = objectName(m_item->GetItemTemplate());
        if (strlen(name))
        {
            m_name = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
                "AllLevels/Items/ShortNames", name);
            m_nameLabel->SetText(m_name);
            m_nameLabel->SetAlignment(WindowAlign::Right);
            m_nameLabel->SetColor(0u);
            Activate(EventType::FrameUpdate);
            if (!m_noAmmo)
            {
                SetupBulletDisplay();
                UpdateBullets();
            }
        }
    }
}

void CWeaponAmmo::UpdateSpare()
{
    if (m_item && m_item->IsDerivedFrom(ZItemWeapon::TypeID))
    {
        ZItemWeapon* weapon = static_cast<ZItemWeapon*>(m_item);
        if (weapon)
        {
            DisplaySpare(GetInventoryAmmoFor(weapon));
        }
    }
}

void CWeaponAmmo::Clear()
{
    m_name = "";
    m_nameLabel->SetText(m_name);
    m_active = false;
    m_item = 0;
    m_display->SetAmmoNum(0);
}

void CWeaponAmmo::HideName(bool hide)
{
    m_hideName = hide;
}

void CWeaponAmmo::SetModified(bool modified)
{
    m_weaponFrame.SetModified(modified);
    m_nameLabel->m_positionChanged = modified;
    m_largeClipsFrame.SetModified(modified);
    m_countLabel->m_positionChanged = modified;
    m_spareAmmoFrame.SetModified(modified);
    m_spareLabel->m_positionChanged = modified;
}

void CWeaponAmmo::Draw(ZRender* render, ZCAMERA* camera, const float*, const float*)
{
    if (!m_active || !m_item)
        return;
    float matrix[9];
    mreset(matrix);
    if (!m_hideName)
    {
        m_weaponFrame.Draw(render, camera, matrix, m_weaponFramePos);
        m_nameLabel->Draw(render, camera, matrix, m_namePos);
    }
    if (m_noAmmo)
        return;
    if (m_largeClip)
    {
        m_largeClipsFrame.Draw(render, camera, matrix, m_largeClipsFramePos);
        m_countLabel->Draw(render, camera, matrix, m_countPos);
    }
    m_spareAmmoFrame.Draw(render, camera, matrix, m_spareAmmoFramePos);
    m_spareLabel->Draw(render, camera, matrix, m_sparePos);
}

bool CWeaponAmmo::Save(ZSaveGame* save)
{
    CWinEvent<ZWINGROUP>::Save(save);
    *save << m_fontRef;
    *save << m_largeClip;
    *save << m_noAmmo;
    *save << m_hideName;
    *save << m_active;
    *save << m_updated;
    *save << m_capacity;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_item);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_nameLabel);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_spareLabel);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_countLabel);
    *save << m_namePos;
    *save << m_weaponFramePos;
    *save << m_sparePos;
    *save << m_spareAmmoFramePos;
    *save << m_countPos;
    *save << m_largeClipsFramePos;
    return true;
}

bool CWeaponAmmo::Load(ZLoadGame* load)
{
    CWinEvent<ZWINGROUP>::Load(load);
    ReadInput(*GetInput());
    *load >> m_fontRef;
    *load >> m_largeClip;
    *load >> m_noAmmo;
    *load >> m_hideName;
    *load >> m_active;
    *load >> m_updated;
    *load >> m_capacity;
    unsigned int ref;
    *load >> ref;
    m_item = static_cast<ZItem*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_nameLabel = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_spareLabel = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_countLabel = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_namePos;
    *load >> m_weaponFramePos;
    *load >> m_sparePos;
    *load >> m_spareAmmoFramePos;
    *load >> m_countPos;
    *load >> m_largeClipsFramePos;
    return true;
}

void CWeaponAmmo::Load2()
{
    m_display = WeaponDisplayOwner();
}

static inline void RestoreWeaponLabel(ZCHAROBJ*& label, char* text)
{
    if (label->m_text)
    {
        strcpy(text, label->m_text);
        label->Clear();
        label->SetText(text);
    }
}

void CWeaponAmmo::Load3()
{
    InitLocations();
    // The original uses a fixed buffer for all three saved labels.
    char text[64];
    RestoreWeaponLabel(m_nameLabel, text);
    RestoreWeaponLabel(m_spareLabel, text);
    RestoreWeaponLabel(m_countLabel, text);
}

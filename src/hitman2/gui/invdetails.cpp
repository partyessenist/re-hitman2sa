#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\invdetails.cpp"

#include <string.h>
#include "engine/zwindows/windowalignment.h"
#include "hitman2/gui/invdetails.h"
#include "engine/zwindows/wingfx.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/system/cconfiguration.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#define REH2_OUT_OF_LINE_TIME_SUBTRACTION
#include "engine/timetype_math.inl"
#include "hitman2/gui/invdetails_inline.h"

// Provisional row names from the six SetWeaponLine localization keys.
enum DetailRow
{
    ItemName, ItemType, Caliber, ClipCapacity, Length, Weight, ShotsLeft, ClipsLeft
};

CInvDetails::CInvDetails()
    : m_equipment(false), m_showEquipped(false), m_mouseEnabled(false),
      m_viewer(0), m_camera(0), m_item(0)
{
    mreset(m_rotation);
}

CInvDetails::~CInvDetails()
{
}

inline void CInvDetails::CreateLabel(ZCHAROBJ*& label, ZWinGfxHandler* handler, ZFONT* font, int color)
{
    label = handler->CreateText(m_group, "");
    label->SetAlignment(WindowAlign::Left);
    label->SetFont(font);
    label->SetColor(color);
}

void CInvDetails::InitTexts(ZFONT* title, ZFONT* text, ZWINGROUP* group, ZWinGfxHandler* handler, bool equipment)
{
    m_group = group;
    m_equipment = equipment;
    CreateLabel(PreText(0), handler, text, 0xa3b1cc);
    PreText(0)->SetDrawMode(1, -1);
    CreateLabel(Text(ItemName), handler, title, 0x707a8c);
    Text(ItemName)->SetDrawMode(1, -1);
    for (int i = 1; i < RowCount; ++i)
    {
        CreateLabel(Text(i), handler, text, 0x707a8c);
        Text(i)->SetDrawMode(1, -1);
        if (i < PrefixCount)
        {
            CreateLabel(PreText(i), handler, text, 0xa3b1cc);
            // Both executables set the draw mode on the normal label again.
            Text(i)->SetDrawMode(1, -1);
        }
    }
    m_viewer = FindItemViewer(m_group);
    if (m_viewer)
    {
        m_camera = FindItemCamera(m_viewer);
        if (m_camera)
        {
            vcpy(m_axis, m_camera->m_pBaseGeom->Mat());
            m_axis[1] = 0;
            vnorm(m_axis);
        }
    }
}

inline void CInvDetails::DeletePreview()
{
    if (m_item)
    {
        delete m_item;
        m_item = 0;
    }
}

void CInvDetails::RefreshItemView(ZItem* item)
{
    DeletePreview();
    if (m_viewer && m_camera && item && item->IsDerivedFrom(ZItem::TypeID))
    {
        ClearTexts();
        FillItemDetails(item);
        ZItemTemplate* type = item->GetItemTemplate();
        M33 matrix;
        vset(matrix, 0, 0, 1);
        vset(matrix + 3, 0, 1, 0);
        vset(matrix + 6, 1, 0, 0);
        V3 position;
        vset(position, 0, 0, 0);
        g_pSysInterface->m_engine->DisableResources();
        m_item = type->CreateItem(m_viewer);
        g_pSysInterface->m_engine->EnableResources();
        g_pSysInterface->m_engine->UnlockMinMax();
        m_item->m_pBaseGeom->CalcMaxMin();
        g_pSysInterface->m_engine->LockMinMax();
        ZGEOM* camera = type->GetCameraPos();
        if (camera)
            camera->m_pBaseGeom->GetPos(position);
        else
        {
            ZItemTemplate* itemTemplate = m_item->GetItemTemplate();
            float radius = itemTemplate->m_pBaseGeom->GetRadius();
            position[0] = -0.3 * radius;
            position[1] = 0.25 * radius;
            position[2] = -2.0f * radius;
        }
        float length = vlen(position) * 1.25f;
        V3 angles = { GetAngle(fast_fabs(position[2]) + fast_fabs(position[0]), fast_fabs(position[1])),
            -0.031415928f, 0 };
        vset(position, 0, 0, -1);
        vrot(position, angles);
        vsetlen(position, length);
        V3 direction;
        vneg(direction, position);
        direction[0] -= length * 0.2;
        direction[1] += length * 0.15;
        V3 up;
        vset(up, 0, 1, 0);
        createmat(matrix, direction, up);
        m_camera->SetMatPos(matrix, position);
        direction[1] = 0;
        createmat(matrix, direction, up);
        m_item->GetItemTemplate()->GetMainPos();
    }
}

inline void CInvDetails::ReadViewerMouse()
{
    m_mouse[0] = g_pSysInterface->m_mousePosition[0];
    m_mouse[1] = g_pSysInterface->m_mousePosition[1];
}

void CInvDetails::UpdateItemView()
{
    if (!m_item)
        return;

    if (!m_lastUpdate.secs)
    {
        TIMETYPE start = g_pSysInterface->m_actTime - TIMETYPE::FromSeconds(0.02f);
        m_lastUpdate = start;
    }
    float elapsed = FrameDifference(g_pSysInterface->m_actTime, m_lastUpdate);
    m_lastUpdate = g_pSysInterface->m_actTime;
    V3 first;
    V3 second;
    first[0] = first[1] = first[2] = 0;
    second[0] = second[1] = second[2] = 0;
    V2 delta;
    v2sub(delta, m_mouse, g_pSysInterface->m_mousePosition);
    if (v2len(delta) != 0 && m_mouseEnabled)
    {
        m_lastMove = g_pSysInterface->m_actTime;
        float speed = g_pSysInterface->GetConfiguration()->GetMouseSpeed() * 0.005f;
        vset(first, 0, delta[0] * speed, 0);
        vset(second, delta[1] * speed, 0, 0);
        M33 matrix;
        m_camera->m_pBaseGeom->GetMat(matrix);
        vmmul(first, matrix);
        vmmul(second, matrix);
        ReadViewerMouse();
    }
    else if (g_pSysInterface->m_actTime.secs - m_lastMove.secs > 2048)
    {
        vset(first, 0, elapsed, 0);
        second[0] = second[1] = second[2] = 0;
    }
    mrot(m_rotation, first);
    mrot(m_rotation, second);
    V3 position;
    ZGEOM* center = m_item->GetItemTemplate()->GetCenterPos();
    center->m_pBaseGeom->GetPos(position);
    vmmul(position, m_rotation);
    vneg(position);
    m_item->SetMatPos(m_rotation, position);
}

void CInvDetails::OpenItemView()
{
    m_lastUpdate = TIMETYPE();
    vset(m_rotation, 1, 0, 0);
    vset(m_rotation + 3, 0, 1, 0);
    vset(m_rotation + 6, 0, 0, -1);
    float viewport[4] = { 0, 0, 1, 1 };
    m_camera->SetViewport(viewport);
    m_camera->SetCameraRoot(g_pSysInterface->m_engine->GeomPtrToRef(m_viewer));
    m_viewer->m_groupControl |= ZGROUP::SkipParentTraversal;
    m_camera->m_flags &= ~ZCAMERA::SkipClear;
    m_camera->m_clearMode = ZCAMERA::PreserveColor;
    g_pSysInterface->m_currentRender->AddCamera(m_camera, m_camera->m_priority);
    m_lastMove = g_pSysInterface->m_actTime;
    m_camera->ActivateCam();
    ReadViewerMouse();
}

void CInvDetails::CloseItemView()
{
    if (m_viewer && m_camera)
    {
        m_camera->DeactivateCam();
        DeletePreview();
        ClearTexts();
        HideTexts(true);
    }
}

static inline void SetDetailPrefix(ZCHAROBJ*& prefix, MYSTR& text, int offset)
{
    prefix->SetText(text);
    prefix->SetPos(25, g_pSysInterface->m_displayHeight - offset, 0);
    prefix->Hide(false);
}

static inline void SetDetailValue(ZCHAROBJ*& field, ZCHAROBJ*& prefix, MYSTR& value, int offset)
{
    field->SetText(value);
    float* size = prefix->m_pBaseGeom->Size();
    int width = (int)(size[0] * 2);
    field->SetPos(35 + width, g_pSysInterface->m_displayHeight - offset, 0);
}

void CInvDetails::FillItemDetails(ZItem* item)
{
    MYSTR value;
    MYSTR freeText;
    MYSTR details;
    ZItemTemplate* type = item->GetItemTemplate();
    if (type)
    {
        MYSTR path;
        g_pSysInterface->BeforeFormat()->SPrintF(path, "AllLevels/Items/LongNames/%s",
            objectName(type));
        if (g_pSysInterface->m_engine->m_pLocaleResources->HasResource(path))
            value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/LongNames",
                objectName(type));
        else
            value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Items/ShortNames",
                objectName(type));
        g_pSysInterface->BeforeFormat()->SPrintF(details, "AllLevels/Items/Details/%s",
            objectName(type));
        m_texts[ItemName]->SetText(value);
        m_texts[ItemName]->SetPos(25, g_pSysInterface->m_displayHeight - 310, 0);
        m_texts[ItemName]->SetColor(0xa3b1cc);
        value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(details, "Type");
        if (strcmp(value, "Type"))
        {
            m_texts[ItemType]->SetText(value);
            m_texts[ItemType]->SetPos(25, g_pSysInterface->m_displayHeight - 280, 0);
        }
        freeText = details + "/FreeText/";
        HideTexts(false);
        if (item->IsDerivedFrom(ZItemWeapon::TypeID))
        {
            MYSTR first = freeText + "1";
            if (g_pSysInterface->m_engine->m_pLocaleResources->HasResource(first))
            {
                SetFreeTexts(freeText);
                HidePreTexts(true);
            }
            else
            {
                for (int i = Caliber; i < RowCount; ++i)
                    SetWeaponLine(item, i, details);
            }
            if (m_equipment)
            {
                first = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Equip/", "Equipped");
                first += ": ";
                SetDetailPrefix(PreText(ClipsLeft - Caliber), first, 140);
                Text(ClipsLeft)->Hide(false);
                if (m_showEquipped)
                    first = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface/", "Yes");
                else
                    first = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface/", "No");
                SetDetailValue(Text(ClipsLeft), PreText(ClipsLeft - Caliber), first, 140);
            }
        }
        else
        {
            SetFreeTexts(freeText);
            HidePreTexts(true);
        }
    }
}

void CInvDetails::SetWeaponLine(ZItem* item, int line, char* text)
{
    MYSTR value;
    MYSTR key;
    int offset;
    switch (line)
    {
    case Caliber: key = "Caliber"; offset = 250; break;
    case ClipCapacity: key = "ClipCapacity"; offset = 230; break;
    case Length: key = "Length"; offset = 210; break;
    case Weight: key = "Weight"; offset = 190; break;
    case ShotsLeft: key = "ShotsLeft"; offset = 160; break;
    case ClipsLeft: key = "ClipsLeft"; offset = 140; break;
    }
    if (m_equipment && line > Weight)
    {
        if (line == ShotsLeft)
            value = "";
        else if (line == ClipsLeft)
        {
            value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Equip/", "Equipped");
            value += ": ";
        }
    }
    else
    {
        value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface/", key);
        value += ": ";
    }
    SetDetailPrefix(PreText(line - Caliber), value, offset);
    ZItemWeapon* weapon = static_cast<ZItemWeapon*>(item);
    if (line == ClipCapacity)
    {
        ZItemTemplateAmmo* ammo = weapon->GetAmmoTemplate();
        if (ammo)
            g_pSysInterface->BeforeFormat()->SPrintF(value, "%d", weapon->GetProjectilesPerMagazine());
    }
    else if (line == ShotsLeft && !m_equipment)
        g_pSysInterface->BeforeFormat()->SPrintF(value, "%d", weapon->GetProjectilesInMagazine());
    else if (line == ClipsLeft)
    {
        if (!m_equipment)
        {
            int clips = GetNumberOfAmmoClips(weapon);
            g_pSysInterface->BeforeFormat()->SPrintF(value, "%d", clips);
        }
        else if (m_showEquipped)
            value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface/", "Yes");
        else
            value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface/", "No");
    }
    else if (line == ShotsLeft && m_equipment)
        value = "";
    else
        value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(text, key);
    SetDetailValue(Text(line), PreText(line - Caliber), value, offset);
}

void CInvDetails::ClearTexts()
{
    for (int i = 0; i < RowCount; ++i)
    {
        Text(i)->SetText("");
        if (i < PrefixCount)
            PreText(i)->SetText("");
    }
}

void CInvDetails::ClearPreTexts()
{
    for (int i = 0; i < PrefixCount; ++i)
        PreText(i)->SetText("");
}

void CInvDetails::SetFreeTexts(char* text)
{
    MYSTR value;
    MYSTR key;
    ClearPreTexts();
    for (int i = 0; i < RowCount; ++i)
    {
        g_pSysInterface->BeforeFormat()->SPrintF(key, "%d", i + 1);
        value = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(text, key);
        if (!(value == key))
            m_texts[i + Caliber]->SetText(value);
        else
            m_texts[i + Caliber]->SetText("");
        m_texts[i + Caliber]->SetPos(25, g_pSysInterface->m_displayHeight + i * 20 - 250, 0);
    }
}

void CInvDetails::HidePreTexts(bool hide)
{
    for (int i = 0; i < PrefixCount; ++i)
        PreText(i)->Hide(hide);
}

void CInvDetails::HideTexts(bool hide)
{
    for (int i = 0; i < RowCount; ++i)
    {
        Text(i)->Hide(hide);
        if (i < PrefixCount)
            PreText(i)->Hide(hide);
    }
}

void CInvDetails::ShowEquipped(bool show)
{
    m_showEquipped = show;
}

void CInvDetails::EnableMouse(bool enable)
{
    if (!m_mouseEnabled)
    {
        ReadViewerMouse();
    }
    m_mouseEnabled = enable;
}

int CInvDetails::GetNumberOfAmmoClips(ZItemWeapon* weapon)
{
    int hitman = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "HitmanGround");
    if (hitman)
    {
        REFTAB32 items;
        m_group->SendCommand((unsigned int)hitman, REH2_REGISTER_MESSAGE("MSG_GETINVENTORYLIST", 450), &items);
        if (!items.Count())
            return 0;
        ZItemTemplateWeapon* type = weapon->GetWeaponTemplate();
        if (!type)
            return 0;
        if (!type->CanHaveMagazines())
            return 0;
        ZItemTemplateAmmo* ammo = type->GetAmmoTemplate(0);
        int clips = 0;
        RefRun run;
        REH2_FOR_EACH_REF(&items, run, ref)
        {
            ZItem* item = REH2_RESOLVE_ITEM(ref);
            if (item->IsDerivedFrom(ZItemAmmo::TypeID) && item->GetItemTemplate() == ammo)
            {
                clips = static_cast<ZItemAmmo*>(item)->GetNrProjectiles() / weapon->GetProjectilesPerMagazine();
                break;
            }
        }
        return clips;
    }
    return 0;
}

bool CInvDetails::Save(ZSaveGame* save)
{
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_viewer);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_camera);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_item);
    *save << m_rotation;
    *save << m_equipment;
    *save << m_showEquipped;
    *save << m_mouseEnabled;
    for (int i = 0; i < RowCount; ++i)
    {
        *save << g_pSysInterface->m_engine->GeomPtrToRef(Text(i));
        if (i < PrefixCount)
            *save << g_pSysInterface->m_engine->GeomPtrToRef(PreText(i));
    }
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_group);
    return true;
}

bool CInvDetails::Load(ZLoadGame* load)
{
    unsigned int ref;
    *load >> ref;
    m_viewer = static_cast<ZROOM*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_item = static_cast<ZItem*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_rotation;
    *load >> m_equipment;
    *load >> m_showEquipped;
    *load >> m_mouseEnabled;
    for (int i = 0; i < RowCount; ++i)
    {
        *load >> ref;
        Text(i) = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        if (i < PrefixCount)
        {
            *load >> ref;
            PreText(i) = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        }
    }
    *load >> ref;
    m_group = static_cast<ZWINGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    return true;
}

void CInvDetails::Load2()
{
    m_lastUpdate = TIMETYPE();
    m_lastMove = g_pSysInterface->m_actTime;
    ReadViewerMouse();
    vcpy(m_axis, m_camera->m_pBaseGeom->Mat());
}

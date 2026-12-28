#include "hitman2/gui/ZOnScreenDisplay.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/drawing/drawmode.h"
#include "engine/geomsextend/ziklnkobj.h"

#include "engine/zwindows/winevents.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/drawing/renderbase.h"
#include "hitman2/gui/selectlistdraw.h"
#include "engine/zwindows/zlineobj.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/system/cconfiguration.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zwindows/winsys_inline.h"
#include "hitman2/gui/weaponammo.h"
#include "engine/classinfo.h"
#include "engine/zstdlib/dblk.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "hitman2/characters/hitmanground.h"
#include "engine/zstdlib/trigonometry.h"
#include <string.h>

#include "hitman2/gui/stressmeter.h"
#include "hitman2/gui/infodisplay.h"

#include "hitman2/gui/display_inline.h"

// SLUS groups this parameter description with zgroup.h in the display unit.
#define AMMO_TEXTURES(type) "GEOMTEX Ammo" #type ";GEOMTEX Ammo" #type "_BL;"
static const char* pszOnScreenDisplayParameters =
    AMMO_TEXTURES(22)
    AMMO_TEXTURES(Pistol)
    AMMO_TEXTURES(Magnum)
    AMMO_TEXTURES(Smg)
    AMMO_TEXTURES(556)
    AMMO_TEXTURES(762)
    AMMO_TEXTURES(Sniper)
    AMMO_TEXTURES(50)
    AMMO_TEXTURES(Shotgun)
    AMMO_TEXTURES(Dart)
    AMMO_TEXTURES(Dosage)
    "GEOMTEX CrossHairs;"
    "ZGEOMREF refWeaponDisplay;"
    "ZGEOMREF refActionList;"
    "ZGEOMREF refHealthBrd;"
    "ZGEOMREF refHealth_BL;"
    "ZGEOMREF refHealthBar;"
    "ZGEOMREF refHealthIcon;"
    "ZGEOMREF refQuickInvList;"
    "ZGEOMREF refStressMeter;"
    "ZGEOMREF refCompassFront;"
    "ZGEOMREF refCompassBack;"
    "ZGEOMREF refSubtitles;"
    "ZGEOMREF refInfoDisplay;"
    "@int lObjs[69];";
#undef AMMO_TEXTURES

// The texture list pairs each ammo image with its _BL image. Its
// order differs from ZItemTemplateAmmo::AMMOTYPE.
enum DisplaySlot
{
    Ammo22Slot = 0, AmmoPistolSlot = 2, AmmoMagnumSlot = 4, AmmoSmgSlot = 6,
    Ammo556Slot = 8, Ammo762Slot = 10, AmmoSniperSlot = 12, Ammo50Slot = 14,
    AmmoShotgunSlot = 16, AmmoDartSlot = 18, AmmoDosageSlot = 20,
    LastAmmoSlot = AmmoDosageSlot + 1,
    CrossHairSlot = OSDDisplaySlot::Count - 1
};

__declspec(dllexport) ZGEOMCLASSINFO ZOnScreenDisplay_ClassInfo("ZOnScreenDisplay", sizeof(ZOnScreenDisplay), "ZSTDOBJ", 0x200427,
    0, 0, ZGEOMAllocator<ZOnScreenDisplay>::AllocOne);

ZOnScreenDisplay::ZOnScreenDisplay(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* geom)
    : ZSTDOBJ(info, name, geom)
{
    m_ammoIndex = -1;
    m_health = 100;
    m_visible = true;
    m_showHealth = true;
    m_showStress = true;
    m_showAmmo = true;
    m_sniper = false;
    m_unknown_060c = false;
    m_modified = false;
    m_large = false;
    m_failed = false;
    m_ammoCount = 0;
    m_previousAmmoCount = 0;
    vzero(m_healthBrdPos);
    vzero(m_healthBarPos);
    vzero(m_healthIconPos);
    vzero(m_pos);
    vzero(m_compassScreenPos);
    vzero(m_infoPos);
}

ZOnScreenDisplay::~ZOnScreenDisplay()
{
    for (unsigned int i = 0; i < OSDDisplaySlot::Count; ++i)
    {
        if (m_slots[i].display)
        {
            delete[] m_slots[i].display->pSpritesUV;
            delete m_slots[i].display;
        }
    }
}

void ZOnScreenDisplay::CopyDataBlock(DBLK* block)
{
    ZSTDOBJ::CopyDataBlock(block);
    // The packed handles already select the textures named by GEOMTEX.
    char* name;
    for (int i = 0; i < OSDDisplaySlot::Count; ++i)
        block->Get(&name);
    block->Get(&m_weaponAmmoRef, 1);
    block->Get(&m_actionListRef, 1);
    block->Get(&m_healthBrdRef, 1);
    block->Get(&m_healthBLRef, 1);
    block->Get(&m_healthBarRef, 1);
    block->Get(&m_healthIconRef, 1);
    block->Get(&m_quickInvListRef, 1);
    block->Get(&m_stressRef, 1);
    block->Get(&m_compassFrontRef, 1);
    block->Get(&m_compassBackRef, 1);
    block->Get(&m_subtitleRef, 1);
    block->Get(&m_infoRef, 1);
    block->Get(m_lObjs, OSDDisplaySlot::Count * 3);
    block->NextBlock();
}

void ZOnScreenDisplay::ClassInit()
{
    LoadInit();
}

void ZOnScreenDisplay::ClassInit2()
{
    InitLocations();
    LoadInit3();
    m_camera->AddAlwaysDrawGeom(m_pBaseGeom);
    float matrix[9], position[3];
    mreset(matrix);
    vzero(position);
    SetRootTM(matrix, position);
}

bool ZOnScreenDisplay::Load(ZLoadGame* game)
{
    if (!ZSTDOBJ::Load(game))
        return false;
    LoadInit();
    *game >> m_disableInfos;
    *game >> m_visible;
    *game >> m_showAmmo;
    *game >> m_unknown_0606;
    *game >> m_showHealth;
    *game >> m_showInfos;
    *game >> m_showStress;
    *game >> m_showSubtitle;
    *game >> m_sniper;
    *game >> m_modified;
    *game >> m_large;
    *game >> m_health;
    *game >> m_ammoCount;
    *game >> m_ammoIndex;
    *game >> m_failed;
    *game >> m_previousAmmoCount;
    *game >> reinterpret_cast<ZGEOM*&>(m_outline);
    return true;
}

bool ZOnScreenDisplay::Save(ZSaveGame* game)
{
    if (!ZSTDOBJ::Save(game))
        return false;
    *game << m_disableInfos;
    *game << m_visible;
    *game << m_showAmmo;
    *game << m_unknown_0606;
    *game << m_showHealth;
    *game << m_showInfos;
    *game << m_showStress;
    *game << m_showSubtitle;
    *game << m_sniper;
    *game << m_modified;
    *game << m_large;
    *game << m_health;
    *game << m_ammoCount;
    *game << m_ammoIndex;
    *game << m_failed;
    *game << m_previousAmmoCount;
    *game << m_outline;
    return true;
}

void ZOnScreenDisplay::Load2()
{
    ZSTDOBJ::Load2();
}

void ZOnScreenDisplay::Load3()
{
    InitLocations();
    LoadInit3();
    m_modified = true;
    SetAmmoNum(m_ammoCount);
}

void ZOnScreenDisplay::LoadInit()
{
    SetSceneGeomRef("ObjectDrawOSD", this);
    m_healthFrame.border = static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr(m_healthBrdRef));
    m_healthFrame.backlight = static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr(m_healthBLRef));
    m_healthBar = static_cast<ZWINPIC*>(g_pSysInterface->m_engine->GeomRefToPtr(m_healthBarRef));
    m_healthIcon = static_cast<ZWINPIC*>(g_pSysInterface->m_engine->GeomRefToPtr(m_healthIconRef));
    m_subtitle = static_cast<ZLINEOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_subtitleRef));
    if (m_subtitle->Parent())
        m_outline = FindSubtitleOutline(m_subtitle);
    m_showInfos = true;
    m_subtitles = g_pSysInterface->GetConfiguration()->GetGenericInt("Subtitles", 1) != 0;
}

static inline void SetDisplayUV(OSDDisplaySlot& slot, unsigned int index, float u0, float u1, float v0, float v1)
{
    slot.display->pSpritesUV[index].u[0] = u0;
    slot.display->pSpritesUV[index].u[1] = u1;
    slot.display->pSpritesUV[index].v[0] = v0;
    slot.display->pSpritesUV[index].v[1] = v1;
}

static inline void InitDisplaySprite(OSDDisplaySlot& slot, unsigned int index, float u0, float u1, float v1)
{
    vset(slot.display->pSpritesUV[index].p, 0, 0, 0);
    SetDisplayUV(slot, index, u0, u1, 0, v1);
    slot.display->pSpritesUV[index].lColor = 0xffffffff;
}

void ZOnScreenDisplay::LoadInit3()
{
    m_screenWidth = (float)g_pSysInterface->m_currentRender->GetSizeX();
    m_screenHeight = (float)g_pSysInterface->m_currentRender->GetSizeY();
    m_healthBar->SetColor(0u);
    const float* size = m_healthFrame.border->m_pBaseGeom->Size();
    float width = DisplayWidthScale(GetSystem()) * 38.0f;
    width *= 0.25f;
    m_healthHeight = DisplayBarHeight(size[1]);
    float scale[2] = { width, m_healthHeight };
    m_healthBar->SetScale(scale, false);
    m_healthScale = width * DisplayWidthScale(GetSystem()) * 0.01f;
    InitCompass();
    SetHealth(m_health);

    BindDisplayEvent(m_weaponAmmo, m_weaponAmmoRef, "WeaponAmmo");
    BindDisplayEvent(m_actionList, m_actionListRef, "SelectListDraw");
    BindDisplayEvent(m_quickInvList, m_quickInvListRef, "SelectListDraw");
    BindDisplayEvent(m_stress, m_stressRef, "Stressmeter");
    BindDisplayEvent(m_info, m_infoRef, "InfoDisplay");

    mreset(m_matrix);
    m_depth = 10.0f;
    for (unsigned int i = 0; i < OSDDisplaySlot::Count; ++i)
    {
        unsigned int count = 0;
        if (i > LastAmmoSlot)
        {
            if (i == CrossHairSlot)
            {
                count = 1;
                m_width[CrossHairSlot] = (int)(m_width[CrossHairSlot] * 0.25f);
                m_height[CrossHairSlot] = (int)(m_height[CrossHairSlot] * 0.5f);
            }
        }
        else
        {
            count = OSDDisplaySlot::AmmoCapacity;
            m_width[i] *= DisplayWidthScale(GetSystem());
        }
        m_slots[i].display = new SSpriteArray;
        m_slots[i].display->pSpritesUV = new SSpriteArrayElementUV[count];
        m_slots[i].display->lNumSprites = 0;
        m_slots[i].depth = 0;
        for (unsigned int j = 0; j < count; ++j)
        {
            if (i == CrossHairSlot)
                InitDisplaySprite(m_slots[CrossHairSlot], j, 0.25f, 0.5f, 0.5f);
            else if (i <= LastAmmoSlot)
                InitDisplaySprite(m_slots[i], j, 0, 1, 1);
        }
        m_slots[i].capacity = count;
    }
    m_initialized = true;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
        g_pSysInterface->m_currentRender->GetCamera(0)));
}

void ZOnScreenDisplay::ClassFrameUpdate()
{
}

static inline void ProjectDisplayPoint(ZCAMERA* camera, float* pos, const float* point, float depth)
{
    float result[3];
    vset(result, 0, 0, depth);
    camera->Proj3D(result, point);
    vcpy(pos, result);
}

void ZOnScreenDisplay::CalcScreenPosition(ZCAMERA* camera, float x, float y, float* pos, float z)
{
    float width = m_screenWidth;
    float height = m_screenHeight;
    float point[2] = { x / width - 0.5f, y / height - 0.5f };
    ProjectDisplayPoint(camera, pos, point, z + m_depth);
}

void ZOnScreenDisplay::CalcScreenDistance(ZCAMERA* camera, float x, float y, float* pos, float z)
{
    float width = x > 320.0f ? 640.0f : m_screenWidth;
    float height = y > 240.0f ? 480.0f : m_screenHeight;
    float point[2] = { x / width, y / height };
    ProjectDisplayPoint(camera, pos, point, z + m_depth);
}

void ZOnScreenDisplay::CalcAll(ZCAMERA* camera)
{
    for (unsigned int i = 0; i < OSDDisplaySlot::Count; ++i)
    {
        float* pos = m_slots[i].pos;
        OSDDisplaySlot& slot = m_slots[i];
        vset(pos, 0, 0, 0);
        if (i > LastAmmoSlot)
        {
            if (i == CrossHairSlot)
            {
                if (!m_modified)
                {
                    m_width[CrossHairSlot] *= g_pSysInterface->m_displayWidth * (1.0f / 640.0f);
                    m_height[CrossHairSlot] *= g_pSysInterface->m_currentRender->PixelAspectXY() *
                        g_pSysInterface->m_displayHeight * (1.0f / 480.0f);
                }
                CalcScreenPosition(camera, m_screenWidth * 0.5f, m_screenHeight * 0.5f, pos, 0);
                slot.display->lNumSprites = 0;
            }
        }
        else
        {
            float widthScale = DisplayWidthScale(GetSystem());
            float width = m_screenWidth;
            CalcScreenPosition(camera,
                width - float_floor(widthScale * 90.0f) + m_width[i] * 0.5f,
                m_height[i] * 0.5f + 42.0f, pos, 0);
            CalcScreenDistance(camera, 1.0f, 1.0f, slot.distance, 0);
        }
        float point[3];
        float result[3] = { 0, 0, slot.depth + m_depth };
        point[0] = m_width[i] / m_screenWidth;
        point[1] = m_height[i] / m_screenHeight;
        camera->Proj3D(result, point);
        float scaleX = result[0];
        float scaleY = result[1];
        slot.scale[0] = scaleX;
        slot.scale[1] = -scaleY;
        for (unsigned int j = 0; j < slot.capacity; ++j)
        {
            slot.display->pSpritesUV[j].fScale[0] = scaleX;
            slot.display->pSpritesUV[j].fScale[1] = -scaleY;
            if (i <= LastAmmoSlot)
            {
                float x = slot.distance[0];
                float y = slot.distance[1];
                vset(slot.display->pSpritesUV[j].p, x, y * (j ? j * 15.0f : 1.0f), 0);
            }
        }
    }
}

bool ZOnScreenDisplay::IsVisible()
{
    return m_visible;
}

void ZOnScreenDisplay::Show(bool show)
{
    m_visible = show;
}

void ZOnScreenDisplay::InitCompass()
{
    ZWINOBJ* compass = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_compassFrontRef));
    m_compassHandle = g_pSysInterface->m_renderer->m_frame->AllocPrimList(1);
    m_compass = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrays(1);
    const unsigned int mode = DrawMode::Window | DrawMode::ClampU | DrawMode::ClampV | DrawMode::Opacity;
    m_compassHandle[0] = g_pSysInterface->m_renderer->m_frame->CreateSpriteArray(
        compass->GetTexture(0), mode, SPRITETYPE_ARRAY_RAW);
    m_compass->lNumSprites = 1;
    m_compass->pSpritesRaw = &m_sprite;
    vset(m_sprite.p, 0, 1, 0);
    m_sprite.lColor[3] = m_sprite.lColor[2] = m_sprite.lColor[1] = m_sprite.lColor[0] = 0xffffffff;
    float scale = 512.0f / g_pSysInterface->m_displayWidth;
    m_sprite.fScale[0] = DisplayWidthScale(GetSystem()) * scale;
    m_sprite.fScale[1] = DisplayWidthScale(GetSystem()) * scale;
    m_compassUV[6] = -0.4921875f;
    m_compassUV[4] = 0.5078125f;
    m_compassUV[1] = 0.5078125f;
    m_compassUV[7] = -0.4921875f;
    m_compassUV[5] = -0.4921875f;
    m_compassUV[2] = 0.5078125f;
    m_compassUV[3] = 0.5078125f;
    m_compassUV[0] = -0.4921875f;
    m_compassModified = true;
    ZWINOBJ* base = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_compassBackRef));
    float size[2];
    size[0] = DisplayWidthScale(GetSystem());
    size[1] = 1.0f;
    base->SetScale(size, false);
}

ZWINDOWS* ZOnScreenDisplay::GetSystem() const
{
    return SceneWindowSystem();
}

void ZOnScreenDisplay::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    if (m_skipDraw)
    {
        m_skipDraw = false;
        return;
    }
    float viewport[4];
    float identity[9];
    mreset(identity);
    if (m_failed && !m_disableInfos && m_showInfos)
        m_info->Draw(render, camera, identity, m_infoPos);
    if (!m_visible || g_pSysInterface->m_engine->SceneChangeUpdate() ||
        g_pSysInterface->m_currentRender->m_cutSequenceCount)
        return;

    if (m_initialized)
    {
        ZHITMAN2* hitman = GetHitmanGround();
        if (hitman && hitman->IsInCutsequence())
            return;
        CalcAll(camera);
        m_initialized = false;
    }
    if (m_modified)
    {
        CalcAll(camera);
        if (m_large)
            AmmoTypeLarge(m_large);
        SetAllModified();
        m_modified = false;
    }
    float center[3];
    vset(center, 0, 0, 0);
    for (unsigned int i = 0; i < OSDDisplaySlot::Count; ++i)
    {
        if (m_slots[i].display->lNumSprites)
            render->DrawSpriteArrayUV(m_spriteHandles[i], m_matrix,
                m_slots[i].pos, center, 1.0e10f, m_slots[i].display);
    }
    if (m_showHealth)
    {
        m_healthFrame.Draw(render, camera, identity, m_healthBrdPos);
        m_healthBar->Draw(render, camera, identity, m_healthBarPos);
        m_healthIcon->Draw(render, camera, identity, m_healthIconPos);
    }
    if (m_showAmmo)
        m_weaponAmmo->Draw(render, camera, matrix, position);
    m_actionList->Draw(render, camera, matrix, position);
    m_quickInvList->Draw(render, camera, matrix, position);
    if (m_showStress)
        m_stress->Draw(render, camera, matrix, position);

    ZWINOBJ* compass = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_compassFrontRef));
    ZWINOBJ* base = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_compassBackRef));
    unsigned int ref = ReadSceneCom("HitmanGround");
    ZHITMAN2* hitman = static_cast<ZHITMAN2*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    if (compass && hitman && hitman->IsDerivedFrom(ZIKLNKOBJ::TypeID))
    {
        float root[9], pos[3], previous[9], target[9], axes[9];
        hitman->GetRootCenter(root, pos);
        compass->m_pBaseGeom->GetMat(previous);
        target[0] = 0;
        target[1] = 0;
        target[2] = 1;
        target[3] = -root[8];
        target[4] = -root[6];
        target[5] = 0;
        target[6] = -root[6];
        target[7] = root[8];
        target[8] = 0;
        mpul(axes, previous, target, g_pSysInterface->m_frameDelta * 4.0f);
        compass->SetMat(axes);
        float uv[4] = { axes[6], axes[7], axes[3], axes[4] };
        for (unsigned int j = 0; j < 4; ++j)
        {
            unsigned int k = j << 1;
            m_sprite.uv[k] = m_compassUV[k];
            m_sprite.uv[k + 1] = m_compassUV[k + 1];
            v2mmul(m_sprite.uv + k, uv);
            m_sprite.uv[k] += 0.4921875f;
            m_sprite.uv[k + 1] += 0.4921875f;
        }
        camera->GetViewport(viewport);
        if (viewport[2] != m_viewWidth || viewport[3] != m_viewHeight || m_fov != camera->m_fieldOfView)
            m_compassModified = true;
        if (m_compassModified)
        {
            m_compassModified = false;
            mreset(axes);
            float scale[3], transform[9];
            compass->CalcPosScale(camera, axes, m_compassScreenPos, m_compassPos, scale, transform);
            vscalar(transform + 6, scale[0]);
            vscalar(transform + 3, -scale[1] * g_pSysInterface->m_currentRender->PixelAspectXY());
            vmmul(m_compassPos, transform);
            mcpy(m_compassMatrix, transform);
            vscalar(m_compassMatrix + 6, DisplayWidthScale(GetSystem()));
            float factor = (float)(RenderTan(camera->m_fieldOfView * 0.5f) / tan(33.7 * (3.14159265359f / 180.0)));
            m_compassPos[1] = -m_compassPos[1];
            factor *= 512.0 / g_pSysInterface->m_displayWidth;
            m_sprite.fScale[0] = factor * DisplayWidthScale(GetSystem());
            m_sprite.fScale[1] = factor * g_pSysInterface->m_currentRender->PixelAspectXY();
            vset(m_sprite.p, 0, 1, 0);
            vmmul(m_sprite.p, transform);
            vadd(m_compassPos, m_sprite.p);
            vzero(m_sprite.p);
            m_fov = camera->m_fieldOfView;
            m_viewWidth = viewport[2];
            m_viewHeight = viewport[3];
            float baseScale[2] = { DisplayWidthScale(GetSystem()), 1.0f };
            base->SetScale(baseScale, false);
        }
        float compassCenter[3], spriteMatrix[9], offset[3];
        vset(compassCenter, 0, 0, 0);
        mreset(spriteMatrix);
        vset(offset, 0.5f, 0.5f, 0);
        vmmul(offset, m_compassMatrix);
        vadd(offset, m_compassPos);
        render->DrawSpriteArrayRaw(*m_compassHandle, spriteMatrix,
            offset, compassCenter, 10000.0f, m_compass);
        base->DrawRaw(render, m_compassMatrix, m_compassPos, compassCenter, 10000.0f);
    }

    m_subtitles = g_pSysInterface && g_pSysInterface->GetConfiguration() &&
        g_pSysInterface->GetConfiguration()->GetGenericInt("Subtitles", 1);
    if (m_showSubtitle && m_subtitles)
    {
        m_subtitle->Draw(render, camera, identity, m_infoPos);
        float pos[3];
        vcpy(pos, m_infoPos);
        m_outline->SetAlignment(WindowAlign::None);
        v2add(pos, m_subtitle->m_offset);
        m_outline->Draw(render, camera, identity, pos);
    }
    if (!m_disableInfos && m_showInfos)
        m_info->Draw(render, camera, identity, m_infoPos);
}

void ZOnScreenDisplay::SetHealth(int health)
{
    if (health < 0)
        m_health = 0;
    else
        m_health = health;
    if (m_health <= 25)
        m_healthBar->SetColor(0x690000);
    float scale[2];
    scale[0] = float_floor(m_health * m_healthScale);
    scale[1] = m_healthHeight;
    m_healthBar->SetScale(scale, false);
}

void ZOnScreenDisplay::ShowHealth(bool show)
{
    m_showHealth = show;
}

void ZOnScreenDisplay::ShowStress(bool show)
{
    m_showStress = show;
}

bool ZOnScreenDisplay::AmmoActive()
{
    return m_weaponAmmo->Active();
}

void ZOnScreenDisplay::ShowAmmo(bool show)
{
    if (!show)
        SetAmmoNum(0);
    else
    {
        if (m_large && m_ammoIndex >= 0)
            SetAmmoNum(1);
        else
            SetAmmoNum(m_previousAmmoCount);
        if (m_ammoIndex >= 0)
        {
            AmmoTypeLarge(m_large);
            m_modified = true;
        }
    }
    m_showAmmo = show;
}

void ZOnScreenDisplay::AmmoSetItem(ZItem* item)
{
    m_weaponAmmo->SetItem(item);
}

void ZOnScreenDisplay::AmmoUpdateSpare()
{
    m_weaponAmmo->UpdateSpare();
}

void ZOnScreenDisplay::AmmoClear()
{
    m_weaponAmmo->Clear();
}

void ZOnScreenDisplay::AmmoHideName(bool hide)
{
    if (m_weaponAmmo)
        m_weaponAmmo->HideName(hide);
}

inline void ZOnScreenDisplay::SetAmmoSprites(int count)
{
    if (m_ammoIndex > -1)
    {
        m_slots[m_ammoIndex].display->lNumSprites = count;
        m_slots[m_ammoIndex + 1].display->lNumSprites = count;
    }
}

void ZOnScreenDisplay::SetAmmoType(ZItemTemplateAmmo::AMMOTYPE type, bool large, int count)
{
    SetAmmoSprites(0);
    switch (type)
    {
    case ZItemTemplateAmmo::AmmoDart: m_ammoIndex = AmmoDartSlot; break;
    case ZItemTemplateAmmo::AmmoPistol: m_ammoIndex = AmmoPistolSlot; break;
    case ZItemTemplateAmmo::AmmoSMG: m_ammoIndex = AmmoSmgSlot; break;
    case ZItemTemplateAmmo::Ammo556: m_ammoIndex = Ammo556Slot; break;
    case ZItemTemplateAmmo::Ammo762: m_ammoIndex = Ammo762Slot; break;
    case ZItemTemplateAmmo::AmmoMagnum: m_ammoIndex = AmmoMagnumSlot; break;
    case ZItemTemplateAmmo::AmmoSniper: m_ammoIndex = AmmoSniperSlot; break;
    case ZItemTemplateAmmo::AmmoShotgun: m_ammoIndex = AmmoShotgunSlot; break;
    case ZItemTemplateAmmo::Ammo22: m_ammoIndex = Ammo22Slot; break;
    case ZItemTemplateAmmo::AmmoDosage: m_ammoIndex = AmmoDosageSlot; break;
    case ZItemTemplateAmmo::AmmoMG:
    case ZItemTemplateAmmo::Ammo50: m_ammoIndex = Ammo50Slot; break;
    default: m_ammoIndex = -1; break;
    }
    m_large = large;
    if (large)
        SetAmmoNum(1);
    else
        SetAmmoNum(count);
    AmmoTypeLarge(large);
    m_modified = true;
}

void ZOnScreenDisplay::SetAmmoNum(int count)
{
    m_previousAmmoCount = m_ammoCount;
    m_ammoCount = count;
    SetAmmoSprites(count);
}

void ZOnScreenDisplay::WriteSubtitle(const char* text)
{
    if (m_subtitle && m_subtitles)
    {
        if (text)
        {
            m_outline->SetAlignment(WindowAlign::Bottom);
            if (*text)
            {
                WriteSubtitlePair(m_subtitle, m_outline, text);
            }
            else
            {
                ClearSubtitlePair(m_subtitle, m_outline);
                m_showInfos = true;
            }
            float pos[3];
            m_subtitle->m_pBaseGeom->GetPos(pos);
            v2add(pos, m_subtitle->m_offset);
            m_outline->SetPos(pos);
            if (strcmp(text, ""))
            {
                m_showInfos = false;
                m_showSubtitle = true;
            }
            else
            {
                m_showSubtitle = false;
                m_showInfos = true;
            }
        }
        else
        {
            ClearSubtitlePair(m_subtitle, m_outline);
            m_showSubtitle = false;
            m_showInfos = true;
        }
    }
    else
        m_showInfos = true;
}

void ZOnScreenDisplay::DisableInfos(bool disable)
{
    if (m_info && !m_failed)
    {
        m_disableInfos = disable;
        m_info->Disable(disable);
    }
}

void ZOnScreenDisplay::DisplayInfo(const char* text)
{
    m_info->AddInfo(text);
}

void ZOnScreenDisplay::DisplayWarning(const char* text)
{
    m_info->AddWarning(text);
}

void ZOnScreenDisplay::DisplayHint(const char* text)
{
    m_info->AddHint(text);
}

void ZOnScreenDisplay::MissionFailed()
{
    m_failed = true;
    m_info->MissionFailed();
}

inline void ZOnScreenDisplay::PositionAmmo(float x, float y, float scale)
{
    SSpriteArrayElementUV* first = m_slots[m_ammoIndex].display->pSpritesUV;
    first->p[0] = x;
    first->p[1] = y * scale;
    first->p[2] = 0;
    SSpriteArrayElementUV* second = m_slots[m_ammoIndex + 1].display->pSpritesUV;
    second->p[0] = x;
    second->p[1] = y * scale;
    second->p[2] = 0;
}

// The crosshair return types are provisional.
void ZOnScreenDisplay::ShowCrossHair(bool show)
{
    if (show)
        m_slots[CrossHairSlot].display->lNumSprites = 1;
    else
        m_slots[CrossHairSlot].display->lNumSprites = 0;
}

void ZOnScreenDisplay::SetCrossHair(CHTYPE type)
{
    if (!type || type > Active4)
    {
        m_slots[CrossHairSlot].display->lNumSprites = 0;
        return;
    }
    m_slots[CrossHairSlot].display->lNumSprites = 1;
    float u0, u1, v0, v1;
    if (type > Shape4)
    {
        u0 = ((float)(type - 4) - 1.0f) * 0.25f;
        u1 = u0 + 0.25f;
        v0 = 0.5f;
        v1 = 1.0f;
    }
    else
    {
        u0 = ((float)type - 1.0f) * 0.25f;
        u1 = u0 + 0.25f;
        v0 = 0.0f;
        v1 = 0.5f;
    }
    SetDisplayUV(m_slots[CrossHairSlot], 0, u0, u1, v0, v1);
}

void ZOnScreenDisplay::SniperScope(bool enabled, bool nightvision)
{
    if (enabled)
    {
        ZCAMERA* camera;
        REFTAB* cameras = g_pSysInterface->m_currentRender->GetCameraList();
        if (cameras)
        {
            RefRun run;
            REH2_FOR_EACH_REF(cameras, run, ref)
            {
                camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
                if (camera && (strstr(objectName(camera), "Overlay") || strstr(objectName(camera), "Polaroid")))
                {
                    m_sniper = true;
                    break;
                }
            }
        }
        if (m_sniper)
        {
            if (m_actionList && !nightvision)
                m_actionList->Hide(true, true);
            m_camera->RemoveAlwaysDrawGeom(m_pBaseGeom);
            m_camera = camera;
            m_camera->RemoveAlwaysDrawGeom(m_pBaseGeom);
            m_camera->AddAlwaysDrawGeom(m_pBaseGeom);
        }
    }
    else if (m_sniper)
    {
        m_sniper = false;
        if (m_actionList && !nightvision)
            m_actionList->Hide(false, false);
        m_camera->RemoveAlwaysDrawGeom(m_pBaseGeom);
        m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(
            g_pSysInterface->m_currentRender->GetCamera(0)));
        m_camera->RemoveAlwaysDrawGeom(m_pBaseGeom);
        m_camera->AddAlwaysDrawGeom(m_pBaseGeom);
    }
    m_modified = true;
}

void ZOnScreenDisplay::AmmoTypeLarge(bool large)
{
    float x = m_slots[m_ammoIndex].distance[0];
    float y = m_slots[m_ammoIndex].distance[1];
    if (large)
        PositionAmmo(x, y, 27.0f);
    else
        PositionAmmo(x, y, 1.0f);
}

void ZOnScreenDisplay::SetAllModified()
{
    m_healthFrame.SetModified(true);
    m_healthBar->m_positionChanged = true;
    m_healthIcon->m_positionChanged = true;
    m_weaponAmmo->SetModified(true);
    m_actionList->SetModified(true);
    m_quickInvList->SetModified(true);
    m_stress->SetModified(true);
    m_info->SetModified(true);
    m_subtitle->m_positionChanged = true;
    m_outline->m_positionChanged = true;
}

void ZOnScreenDisplay::InitLocations()
{
    m_skipDraw = true;
    vset(m_healthBrdPos, 23.0f, 20.0f, 0);
    vset(m_healthBarPos, 43.0f, 27.0f, 0);
    vset(m_healthIconPos, 28.0f, 25.0f, 0);
    vset(m_pos, 22.0f, 78.0f, 0);
    vset(m_compassScreenPos, DisplayWidthScale(GetSystem()) * 22.0f + 32.0f, 110.0f, 0);
    if (m_subtitle)
    {
        m_subtitle->SetAlignment(WindowAlign::Left | WindowAlign::Bottom);
        vset(m_infoPos, 10.0f, g_pSysInterface->m_displayHeight - 10.0f, 0);
        float width = (float)(g_pSysInterface->m_displayWidth - 20);
        SetSubtitleWidth(m_subtitle, m_outline, width);
        m_subtitle->m_lineSpacing = -6;
        m_outline->m_lineSpacing = -12;
    }
}

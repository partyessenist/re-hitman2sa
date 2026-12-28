#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\stressmeter.cpp"

#include "engine/zwindows/winsys.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/system/sysinput.h"
#include "engine/audio/soundset_inline.h"
#include "hitman2/gui/stressmeter.h"

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_Stressmeter_ClassInfo(
    "ZWINGROUP_Stressmeter", sizeof(CStressMeter), 0, "Stressmeter", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CStressMeter>::AllocOne);

CStressMeter::CStressMeter()
    : m_stress(0), m_progress(0), m_rate(0), m_target(0), m_rising(true),
      m_visible(true), m_showBar(true)
{
    m_setValue = REH2_REGISTER_MESSAGE("MSG_STRESSSETVAL", 25);
    m_hitmanDead = REH2_REGISTER_MESSAGE("HITMAN_DEAD", 26);
    m_short = 0;
    m_long = 0;
    m_phase = 0;
    m_last = TIMETYPE();
    m_interval = 0;
    m_dead = false;
    m_sound = true;
}

void CStressMeter::SetPtrs(REF border, REF backlight, REF icon, REF bar)
{
    m_frame.Resolve(border, backlight);
    m_icon = static_cast<ZWINPIC*>(g_pSysInterface->m_engine->GeomRefToPtr(icon));
    m_bar = static_cast<ZWINPIC*>(g_pSysInterface->m_engine->GeomRefToPtr(bar));
}

void CStressMeter::Init(ZWINGROUP* group, DBREAD& input)
{
    CWinEvent<ZWINGROUP>::Init(group, input);
    ReadInput(input);
}

void CStressMeter::ReadInput(DBREAD& input)
{
    SetSceneGeomRef("rStressMeter", m_geom);
    REF border = input;
    REF backlight = input;
    REF icon = input;
    REF bar = input;
    SetPtrs(border, backlight, icon, bar);
    unsigned int sound = 0;
    if (input.GetType() == DataTag::SndRef)
        sound = input;
    if (g_pSysInterface->m_sound)
    {
        if (sound)
        {
            m_short = FindSoundSetMember(sound, "*short*");
            m_long = FindSoundSetMember(sound, "*long*");
        }
        else
            m_sound = false;
    }
}

void CStressMeter::Init2()
{
    InitLocations();
    m_bar->SetColor(0u);
    float* size = m_frame.border->m_pBaseGeom->Size();
    float width = (size[0] * 2.0f - 25.0f) * 0.25f;
    m_height = DisplayBarHeight(size[1]);
    float scale[2] = {width, m_height};
    m_bar->SetScale(scale, false);
    m_barPos[0] += size[0] - 15.0f;
    m_right = m_barPos[0];
    m_width = width * 0.01f;
    m_progress = 0;
    UpdateBar();
}

void CStressMeter::Load2()
{
    Init2();
}

void CStressMeter::InitLocations()
{
    vset(m_framePos, 23.0f, 46.0f, 0);
    vset(m_barPos, 43.0f, 53.0f, 0);
    vset(m_iconPos, 28.0f, 51.0f, 0);
}

void CStressMeter::FrameUpdate()
{
    if (m_rate > 0.0f || m_target > 0.0f)
    {
        if (m_target + REH2_MATH_EPSILON > m_rate)
            m_rate += 0.1f;
        else if (m_target - REH2_MATH_EPSILON < m_rate)
            m_rate -= 0.01f;
        else
            m_rate = m_target;
        if (m_rising)
        {
            m_progress += g_pSysInterface->m_displayDelta * m_rate;
            if (m_progress >= 1.0f)
            {
                m_progress = 1.0f;
                m_rising = false;
            }
        }
        else
        {
            m_progress -= g_pSysInterface->m_displayDelta * m_rate;
            if (m_progress <= 0.0f)
            {
                m_progress = 0.0f;
                m_rising = true;
            }
        }
        UpdateBar();
        UpdateSound();
    }
}

void CStressMeter::End()
{
}

void CStressMeter::UpdateSound()
{
    if (g_pSysInterface->m_sound && m_sound &&
        g_pSysInterface->m_frameTime.secs - m_last.secs > TIMETYPE::FromSeconds(m_interval).secs)
    {
        m_last = g_pSysInterface->m_frameTime;
        if (m_stress < 1)
            return;
        int stress = m_stress;
        if (!m_dead)
        {
            // Both builds leave the reference unset in phases 0 and 1.
            // VC6 reuses the same stack slot for the converted stress value.
            unsigned int sound;
            switch (m_phase)
            {
            case 0:
                m_interval = 138.4f / (97.3f + 1.7f * stress);
                m_phase = 1;
                break;
            case 1:
                m_interval = 61.6f / (97.3f + 1.7f * stress);
                m_phase = 0;
                break;
            default:
                m_sound = false;
                sound = 0;
                break;
            }
            if (sound)
            {
                ZSoundObject* object = REH2_RESOLVE_SOUND(sound);
                if (object)
                {
                    float level = stress * (1.0f / 3000.0f);
                    object->m_level = level < 0.0f ? 0.0f : level;
                }
            }
            g_pSysInput->StartGCEffect(0, 1);
        }
    }
}

int CStressMeter::Command(unsigned short message, void* data)
{
    if (message == m_setValue)
    {
        if (data)
        {
            m_stress = *static_cast<int*>(data);
            m_target = m_stress * 0.05f;
        }
    }
    else if (message == m_hitmanDead)
        m_dead = true;
    else
        return CWinEvent<ZWINGROUP>::Command(message, data);
    return 0;
}

void CStressMeter::Draw(ZRender* render, ZCAMERA* camera, const float*, const float*)
{
    if (m_visible && !m_dead)
    {
        float matrix[9];
        mreset(matrix);
        m_frame.Draw(render, camera, matrix, m_framePos);
        if (m_showBar)
            m_bar->Draw(render, camera, matrix, m_barPos);
        m_icon->Draw(render, camera, matrix, m_iconPos);
    }
}

void CStressMeter::SetModified(bool modified)
{
    m_frame.SetModified(modified);
    m_icon->m_positionChanged = modified;
    m_bar->m_positionChanged = modified;
}

void CStressMeter::Show(bool show)
{
    m_visible = show;
}

void CStressMeter::UpdateBar()
{
    if (m_stress <= 0.1f)
        m_showBar = false;
    else
        m_showBar = true;
    if (m_stress > 100)
        m_stress = 100;
    if (m_stress >= 50)
        m_bar->SetColor(0x690000u);
    else if (m_stress <= 45)
        m_bar->SetColor(0u);
    float scale[2];
    float width = m_progress * m_width * m_stress;
    scale[0] = width;
    scale[1] = m_height;
    m_barPos[0] = m_right - width * 2;
    m_bar->SetScale(scale, false);
}

bool CStressMeter::Load(ZLoadGame* load)
{
    CWinEvent<ZWINGROUP>::Load(load);
    ReadInput(*GetInput());
    *load >> m_unknown_008e;
    *load >> m_stress;
    *load >> m_unknown_0096;
    *load >> m_unknown_009a;
    *load >> m_width;
    *load >> m_height;
    *load >> m_progress;
    *load >> m_rate;
    *load >> m_rising;
    *load >> m_dead;
    *load >> m_progress;
    *load >> m_rate;
    *load >> m_target;
    *load >> m_rising;
    *load >> m_stress;
    *load >> m_phase;
    *load >> m_sound;
    *load >> m_interval;
    *load >> m_last;
    return true;
}

bool CStressMeter::Save(ZSaveGame* save)
{
    CWinEvent<ZWINGROUP>::Save(save);
    *save << m_unknown_008e;
    *save << m_stress;
    *save << m_unknown_0096;
    *save << m_unknown_009a;
    *save << m_width;
    *save << m_height;
    *save << m_progress;
    *save << m_rate;
    *save << m_rising;
    *save << m_dead;
    // The stream repeats progress, rate, direction and stress.
    *save << m_progress;
    *save << m_rate;
    *save << m_target;
    *save << m_rising;
    *save << m_stress;
    *save << m_phase;
    *save << m_sound;
    *save << m_interval;
    *save << m_last;
    return true;
}

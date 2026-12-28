#include "engine/system/sysinputhaptics.h"
#include "engine/system/sysinput.h"
#include "engine/system/cconfiguration.h"
#include "engine/timetype_math.inl"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/trigonometry.h"
#include <string.h>

// SLUS 0x3A7750 and 0x3A7790 initialize only the vptr and the
// five TIMETYPE members. Device setup belongs to the overload.
inline ZHapticsBase::ZHapticsBase()
{
}

ZHapticsBase::ZHapticsBase(ZSysInputDeviceBase* device)
{
    m_device = device;
    m_count = 0;
    m_allowPause = false;
    memset(m_effects, 0, sizeof(m_effects));
    m_left = m_right = 0.0f;
}

void ZHapticsBase::Init(void*)
{
    m_end = 0.0f;
}

int ZHapticsBase::GetEffectID(const char* name)
{
    if (!striwcmp(name, "lowbump"))
        return LowBump;
    if (!striwcmp(name, "mediumbump"))
        return MediumBump;
    if (!striwcmp(name, "highbump"))
        return HighBump;
    if (!striwcmp(name, "lowrumble"))
        return LowRumble;
    if (!striwcmp(name, "highrumble"))
        return HighRumble;
    if (!striwcmp(name, "highlowbump"))
        return HighLowBump;
    return 0;
}

bool ZHapticsBase::HapticsEnabled()
{
    return g_pSysInterface->GetConfiguration()->GetGenericInt("VibrationMode", 0) ? true : false;
}

void ZHapticsBase::Update(void*)
{
    if (m_count && g_pSysInput->m_controlsEnabled &&
        (g_pSysInterface->m_frameDelta != 0.0f || m_allowPause))
    {
        EvaluateEffectInfo();
        CalcEffectResult();
        m_device->SetStatus(ZSysInputDeviceBase::RumbleLeft, &m_left);
        m_device->SetStatus(ZSysInputDeviceBase::RumbleRight, &m_right);
        Cleanup();
    }
    else
    {
        float zero = 0.0f;
        m_device->SetStatus(ZSysInputDeviceBase::RumbleLeft, &zero);
        m_device->SetStatus(ZSysInputDeviceBase::RumbleRight, &zero);
    }
}

bool ZHapticsBase::StartEffect(unsigned int effect, float delay, float scale)
{
    if (!HapticsEnabled())
        return false;
    if (m_count >= 5)
        return false;
    if (effect == 0)
    {
        m_count = 0;
        memset(m_effects, 0, sizeof(m_effects));
        return true;
    }

    m_effects[m_count].start = g_pSysInterface->m_time - TIMETYPE::FromSeconds(-delay);
    m_effects[m_count].id = effect;
    m_effects[m_count].scale = scale;
    switch (effect)
    {
    case LowBump:
    case MediumBump:
    case HighBump:
    case VeryLowBump:
        m_effects[m_count].duration = 0.2f;
        break;
    case LowRumble:
    case HighRumble:
        m_effects[m_count].duration = 3.0f;
        break;
    case HighLowBump:
    case LowLowRumble:
        m_effects[m_count].duration = 2.0f;
        break;
    case HighToLowRumble:
        m_effects[m_count].duration = 5.0f;
        break;
    }
    // VC6 keeps the computed time on the x87 stack for the comparison.
    double end = m_effects[m_count].start.secs / 1024.0f + m_effects[m_count].duration;
    m_end = m_end > end ? m_end : end;
    ++m_count;
    return true;
}

void ZHapticsBase::StopEffects()
{
    float zero = 0.0f;
    m_device->SetStatus(ZSysInputDeviceBase::RumbleLeft, &zero);
    m_device->SetStatus(ZSysInputDeviceBase::RumbleRight, &zero);
    m_count = 0;
}

void ZHapticsBase::EvaluateEffectInfo()
{
    for (int i = 0; i < m_count; ++i)
    {
        if (m_effects[i].start > g_pSysInterface->m_time)
            continue;
        switch (m_effects[i].id)
        {
        case LowBump:
            UpdateEffectLowBump(i);
            break;
        case MediumBump:
            UpdateEffectMediumBump(i);
            break;
        case HighBump:
            UpdateEffectHighBump(i);
            break;
        case LowRumble:
            UpdateEffectLowRumble(i);
            break;
        case HighRumble:
            UpdateEffectHighRumble(i);
            break;
        case HighLowBump:
            UpdateEffectHighLowBump(i);
            break;
        case LowLowRumble:
            UpdateEffectLowLowRumble(i);
            break;
        case VeryLowBump:
            UpdateEffectVeryLowBump(i);
            break;
        case HighToLowRumble:
            UpdateEffectHighToLowRumble(i);
            break;
        }
    }
}

void ZHapticsBase::CalcEffectResult()
{
    m_left = m_right = 0.0f;
    for (int i = 0; i < m_count; ++i)
    {
        if (m_effects[i].left > m_left)
            m_left = m_effects[i].left;
        if (m_effects[i].right > m_right)
            m_right = m_effects[i].right;
    }
}

void ZHapticsBase::Cleanup()
{
    // Even after removing a slot, the original loop advances to the next index.
    for (int i = 0; i < m_count; ++i)
    {
        float end = (m_effects[i].start + TIMETYPE::FromSeconds(m_effects[i].duration)).secs / 1024.0f;
        if (TIMETYPE::FromSeconds(end).secs < g_pSysInterface->m_time.secs)
        {
            for (int j = i; j < m_count - 1; ++j)
                memcpy(&m_effects[j], &m_effects[j + 1], sizeof(Effect));
            --m_count;
        }
    }
}

// Keep the conversion through floating-point seconds between tick operations.
static inline float EffectProgress(const TIMETYPE& start, const float& duration)
{
    float end = (start + TIMETYPE::FromSeconds(duration)).secs / 1024.0f;
    float remaining = FrameDifference(TIMETYPE::FromSeconds(end), g_pSysInterface->m_time);
    return (duration - remaining) / duration;
}

void ZHapticsBase::UpdateEffectLowBump(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 1.57079633f;
    m_effects[index].left = fast_cos(angle) * 0.5f;
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectMediumBump(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 1.57079633f;
    m_effects[index].left = fast_cos(angle) * 0.75f;
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectHighBump(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 1.57079633f;
    m_effects[index].left = fast_cos(angle);
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectLowRumble(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 3.14159265f;
    m_effects[index].left = fast_sin(angle) * 0.25f;
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectHighRumble(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 3.14159265f;
    m_effects[index].left = fast_sin(angle);
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectHighLowBump(int index)
{
    float progress = EffectProgress(m_effects[index].start, m_effects[index].duration);
    float angle = progress * 6.2831853f;
    float scale = 1.0f;
    if (!(angle < 3.14159265f))
        scale = 0.5f;
    m_effects[index].left = fast_fabs(fast_sin(angle)) * scale;
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectLowLowRumble(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 3.14159265f;
    m_effects[index].left = fast_sin(angle) * 0.3f;
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectVeryLowBump(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 1.57079633f;
    m_effects[index].left = fast_cos(angle) * 0.3f;
    m_effects[index].right = 0.0f;
}

void ZHapticsBase::UpdateEffectHighToLowRumble(int index)
{
    float angle = EffectProgress(m_effects[index].start, m_effects[index].duration) * 1.57079633f;
    m_effects[index].left = fast_cos(angle);
    m_effects[index].right = 0.0f;
}

#include "engine/zstdlib/trigonometry_sincos.inl"

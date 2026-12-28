#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\optionsmenu.cpp"

#include "hitman2/gui/optionsmenu.h"
#include "engine/zwindows/controlstate.h"
#include "engine/zwindows/zwinpic.h"
#include "engine/zwindows/zbutton.h"
#include "engine/zwindows/winsys.h"
#include "hitman2/gui/errordialog.inl"
#include "engine/zwindows/zslider.h"
#include "engine/zwindows/zscrollarea.h"
#include "engine/audio/soundengine/soundpc.h"
#include "engine/system/_wintel/cconfigurationwintel.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "hitman2/gui/menu_sound_inline.h"
#include "engine/timetype_math.inl"

#include "engine/zwindows/zlineobj.h"
#include "engine/system/sysinput.h"
#include "engine/geomsbase/zroom.h"
#include "hitman2/gui/interface_text_inline.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/soundstop_inline.h"
#include "engine/zwindows/osdsound_inline.h"
#include "engine/zwindows/window_position_inline.h"
#include "engine/zstdlib/trigonometry.h"
#include "engine/zstdlib/zmath.h"
#include "engine/drawing/renderwin.h"
#include "hitman2/gui/display_inline.h"
#include <string.h>

// SLUS global. Windows type and placement are inferred from storage order.
int Link_OptionsMenu = 0;

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_OptionsMenu_ClassInfo(
    "ZWINDOW_OptionsMenu", sizeof(COptionsMenu), 0, "OptionsMenu", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<COptionsMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_GraphicsMenu_ClassInfo(
    "ZWINDOW_GraphicsMenu", sizeof(CGraphicsMenu), 0, "GraphicsMenu", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CGraphicsMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_SoundMenu_ClassInfo(
    "ZWINDOW_SoundMenu", sizeof(CSoundMenu), 0, "SoundMenu", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSoundMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_CreditsMenu_ClassInfo(
    "ZWINDOW_CreditsMenu", sizeof(CCreditsMenu), 0, "CreditsMenu", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CCreditsMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_EndCredits_ClassInfo(
    "ZWINDOW_EndCredits", sizeof(CEndCredits), 0, "EndCredits", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CEndCredits>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_ControlsMenu_ClassInfo(
    "ZWINDOW_ControlsMenu", sizeof(CControlsMenu), 0, "ControlsMenu", "ZWINDOW",
    0, EventType::Init | EventType::End | EventType::Command | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CControlsMenu>::AllocOne);

void COptionsMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInput(input);
    m_geom->Hide(true);
}

void COptionsMenu::ReadInput(DBREAD& input)
{
    m_graphics = input;
    m_sound = input;
    m_controls = input;
}

void COptionsMenu::Load2()
{
    ReadInput(*GetInput());
}

bool COptionsMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZBUTTON::TypeID))
        {
            ZCONTROL* control = static_cast<ZCONTROL*>(geom->m_pExtraGeom);
            if (control->GetControlId() == Sound)
            {
                control->Disable();
                if (g_pSysInterface->m_sound &&
                    static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDeviceCount())
                    control->Enable();
            }
        }
    }
    return CMenuWindow::OnWindowOpen(sender, opening);
}

bool COptionsMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case Back:
        GetSystem()->PopWindow();
        g_pSysInterface->GetConfiguration()->WriteIniSettings();
        break;
    case Graphics:
        GetSystem()->PushWindow(m_graphics);
        break;
    case Sound:
        GetSystem()->PushWindow(m_sound);
        break;
    case Controls:
        GetSystem()->PushWindow(m_controls);
        break;
    }
    return false;
}

void CGraphicsMenu::ReadInput(DBREAD& input)
{
    m_background = input;
    m_moreOptions = input;
    m_adjustSelector = input;
    SetFadeOutGroup(m_background);
}

void CGraphicsMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInput(input);
    m_geom->Hide(true);
    ScaleSubpositionsToAspect();
}

void CGraphicsMenu::Load2()
{
    ReadInput(*GetInput());
}

static const char* szEnabled[] = {
    "/AllLevels/Interface/Disabled", "/AllLevels/Interface/Enabled"
};

// These UI labels follow szEnabled in the Windows data section.
// No surviving reference to the resolution or color-depth arrays is known.
static const char* szScreenResolutions[] = {
    "%640x480", "%800x600", "%1024x768", "%1280x1024", "%1600x1200"
};

static const char* szColorDepths[] = { "%16 bit", "%32 bit" };

static const char* sz4Levels[] = {
    "/AllLevels/Interface/VeryLow", "/AllLevels/Interface/Low",
    "/AllLevels/Interface/MediumOptions", "/AllLevels/Interface/High"
};

static const char** sz3Levels = sz4Levels + 1;

static const char* szTextureFilters[] = {
    "/AllLevels/Interface/Bilinear", "/AllLevels/Interface/Trilinear",
    "/AllLevels/Interface/Anisotropic"
};

static const char* szDrawDistance[] = {
    "/AllLevels/Interface/VeryNear", "/AllLevels/Interface/Near",
    "/AllLevels/Interface/Normal", "/AllLevels/Interface/Far"
};

static const float afDrawDistances[] = { 0.5f, 0.8f, 1.0f, 1.2f };

bool CGraphicsMenu::OnSliderChange(unsigned int id, unsigned int value)
{
    ZSlider* slider = static_cast<ZSlider*>(g_pSysInterface->m_engine->GeomRefToPtr(id));
    ZRenderWin* render = static_cast<ZRenderWin*>(g_pSysInterface->m_currentRender);
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    char text[12];
    float gamma;
    int control = slider->GetControlId();
    if (slider->m_state == ControlState::Disabled)
        return false;
    switch (control)
    {
    case TextureResolution:
        slider->SetExtraText(sz4Levels[value]);
        PlaySound(m_cursor);
        config->SetGenericOptionValue("TextureResolution", 3 - int(value));
        g_pSysInterface->m_textureMip = 3 - value;
        break;
    case TextureFilter:
        if (value == 1)
        {
            config->RemoveOption("DisableTrilinearFiltering");
            render->SetRenderOption(RenderOption::Trilinear, 1);
        }
        else
        {
            config->SetGenericOption("DisableTrilinearFiltering", "1");
            render->SetRenderOption(RenderOption::Trilinear, 0);
        }
        if (value >= 2)
        {
            config->SetGenericOption("Anisotropy", "1");
            render->SetRenderOption(RenderOption::Anisotropy, 1);
        }
        else
        {
            config->RemoveOption("Anisotropy");
            render->SetRenderOption(RenderOption::Anisotropy, 0);
        }
        slider->SetExtraText(szTextureFilters[value]);
        PlaySound(m_cursor);
        break;
    case DrawDistance:
        {
            slider->SetExtraText(szDrawDistance[value]);
            config->SetGenericOptionValue("DrawDistance", afDrawDistances[value]);
            REF camera = ReadSceneCom("MainCamera");
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(camera);
            if (geom)
                geom->SendCommand(REH2_REGISTER_MESSAGE("UpdateConfiguration", 238), 0, 0);
            PlaySound(m_cursor);
        }
        break;
    case LevelOfDetail:
        g_pSysInterface->m_lod = value;
        slider->SetExtraText(sz4Levels[value + 1]);
        config->SetGenericOptionValue("LevelOfDetail", int(value));
        render->SetRenderOption(RenderOption::LevelOfDetail, value);
        PlaySound(m_cursor);
        break;
    case ShadowDetail:
        g_pSysInterface->m_shadowDetail = value;
        g_pSysInterface->m_displaySettingsChanged = true;
        slider->SetExtraText(sz4Levels[value + 1]);
        config->SetGenericOptionValue("ShadowDetail", int(value));
        PlaySound(m_cursor);
        break;
    case Weather:
        slider->SetExtraText(szEnabled[value]);
        config->SetGenericOptionValue("WeatherEffects", int(value));
        PlaySound(m_cursor);
        break;
    case AntiAliasing:
        if (value)
        {
            SRenderCapabilities caps;
            render->QueryCapabilities(&caps);
            int samples = 1;
            for (unsigned int bit = 2; bit && value; bit <<= 1)
            {
                if (caps.sampleMask & bit)
                    --value;
                ++samples;
            }
            char text[16];
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%dx", samples);
            slider->SetExtraText(text);
            render->SetRenderOption(RenderOption::Multisample, samples);
            config->SetGenericOptionValue("Antialias", samples);
            g_pSysInterface->m_displaySettingsChanged = true;
        }
        else
        {
            slider->SetExtraText(szEnabled[0]);
            render->SetRenderOption(RenderOption::Multisample, 0);
            config->SetGenericOptionValue("Antialias", 0);
            g_pSysInterface->m_displaySettingsChanged = true;
        }
        PlaySound(m_cursor);
        break;
    case DXT:
        if (!value)
        {
            config->SetGenericOption("DisableDXT", "1");
            render->SetRenderOption(RenderOption::DXT, 0);
        }
        else
        {
            config->RemoveOption("DisableDXT");
            render->SetRenderOption(RenderOption::DXT, 1);
        }
        slider->SetExtraText(szEnabled[value]);
        PlaySound(m_cursor);
        break;
    case Subtitles:
        slider->SetExtraText(szEnabled[value]);
        config->SetGenericOptionValue("Subtitles", int(value));
        PlaySound(m_cursor);
        break;
    case Blood:
        slider->SetExtraText(szEnabled[value]);
        if (value)
            config->RemoveOption("NoBlood");
        else
            config->SetGenericOptionValue("NoBlood", 1);
        g_pSysInterface->m_blood = value != 0;
        PlaySound(m_cursor);
        break;
    case EMBM:
        slider->SetExtraText(szEnabled[value]);
        if (!value)
            config->SetGenericOptionValue("DisableEMBM", true);
        else
            config->RemoveOption("DisableEMBM");
        render->SetRenderOption(RenderOption::EMBM, value);
        PlaySound(m_cursor);
        break;
    case Gamma:
        {
            gamma = value * 0.01f;
            if (gamma < 0.1f)
                gamma = 0.1f;
            else if (gamma > 10.0f)
                gamma = 10.0f;
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%.2f", gamma);
            slider->SetExtraText(text);
            gamma = 1.0f / gamma;
            render->SetRenderOption(RenderOption::Gamma, reinterpret_cast<unsigned int>(&gamma));
            config->SetGenericOptionValue("GammaValue", gamma);
            PlaySound(m_cursor);
        }
        break;
    }
    return false;
}

static inline void RecordInitialSlider(ZSlider* slider, int* values, unsigned int& mask)
{
    values[slider->GetControlId()] = slider->GetValue();
    mask |= 1u << slider->GetControlId();
}

void CGraphicsMenu::UpdateSliders(bool initial)
{
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    ZRenderWin* render = static_cast<ZRenderWin*>(g_pSysInterface->m_currentRender);
    SRenderCapabilities caps;
    render->QueryCapabilities(&caps);
    m_soundEnabled = false;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZSlider::TypeID))
        {
            ZSlider* slider = static_cast<ZSlider*>(geom->m_pExtraGeom);
            int setting;
            switch (slider->GetControlId())
            {
            case TextureResolution:
                slider->SetValue(3 - g_pSysInterface->m_textureMip, true);
                break;
            case TextureFilter:
                if (caps.flags & SRenderCapabilities::Anisotropy)
                    slider->SetRange(0, 2);
                else if (caps.flags & SRenderCapabilities::Trilinear)
                    slider->SetRange(0, 1);
                else
                {
                    slider->Disable();
                    slider->SetExtraText("");
                }
                render->GetRenderOption(RenderOption::Anisotropy, &setting);
                if (setting)
                    slider->SetValue(2, true);
                else
                {
                    render->GetRenderOption(RenderOption::Trilinear, &setting);
                    if (setting)
                        slider->SetValue(1, true);
                    else
                        slider->SetValue(0, true);
                }
                break;
            case DrawDistance:
                {
                    float distance = config->GetGenericFloat("DrawDistance", 1.0f);
                    unsigned int i;
                    for (i = 0; i < 4; ++i)
                        if (afDrawDistances[i] + REH2_MATH_EPSILON >= distance)
                            break;
                    slider->SetValue(i, true);
                }
                break;
            case LevelOfDetail:
                slider->SetValue(g_pSysInterface->m_lod, true);
                break;
            case ShadowDetail:
                slider->SetValue(g_pSysInterface->m_shadowDetail, true);
                break;
            case Weather:
                {
                    int weather = config->GetGenericInt("WeatherEffects", 1);
                    slider->SetValue(weather, true);
                }
                break;
            case AntiAliasing:
                {
                    // QueryCapabilities sets flag 2 only when at least one sample
                    // bit is set. The original code relies on that guarantee.
                    bool enabled;
                    int count = 0;
                    int index = 0;
                    if (g_pSysInterface->m_fullscreen && (caps.flags & SRenderCapabilities::Multisample))
                    {
                        unsigned int samples;
                        render->GetRenderOption(RenderOption::Multisample, reinterpret_cast<int*>(&samples));
                        for (unsigned int bit = 2; bit; bit <<= 1)
                        {
                            if (caps.sampleMask & bit)
                                ++count;
                            if (LogBaseTwo(float(bit)) < samples)
                                ++index;
                        }
                        if (count > 0)
                            enabled = true;
                    }
                    else
                        enabled = false;
                    if (enabled)
                    {
                        slider->Enable();
                        slider->SetRange(0, count);
                    }
                    else
                    {
                        slider->Disable();
                        slider->SetExtraText(szEnabled[0]);
                    }
                    render->GetRenderOption(RenderOption::Multisample, &setting);
                    slider->SetValue(index, true);
                }
                break;
            case DXT:
                if (caps.flags & SRenderCapabilities::DXT)
                    slider->Enable();
                else
                {
                    slider->Disable();
                    slider->SetExtraText("");
                }
                render->GetRenderOption(RenderOption::DXT, &setting);
                slider->SetValue(setting, true);
                break;
            case Subtitles:
                slider->SetValue(config->GetGenericInt("Subtitles", 1), true);
                break;
            case Blood:
                slider->SetValue(g_pSysInterface->m_blood, true);
                break;
            case EMBM:
                if (caps.flags & SRenderCapabilities::EMBM)
                    slider->Enable();
                else
                {
                    slider->Disable();
                    slider->SetExtraText("");
                }
                render->GetRenderOption(RenderOption::EMBM, &setting);
                slider->SetValue(setting, true);
                break;
            case Gamma:
                slider->SetValue(int(100.0f / config->GetGenericFloat("GammaValue", 1.0f)), true);
                break;
            }
            OnSliderChange(g_pSysInterface->m_engine->GeomPtrToRef(slider), slider->GetValue());
            if (initial)
                RecordInitialSlider(slider, m_initialValues, m_initialMask);
        }
    }
    m_soundEnabled = true;
}

#define REH2_LOG_BASE_TWO
#include "engine/zstdlib/zmath_logarithms.h"

template<class T>
static inline bool HandleSliderMenuKey(T* menu, unsigned int key)
{
    if (key == ZWK_CANCEL)
        menu->RestoreValues();
    return menu->CMenuWindow::OnKeyDown(key);
}

bool CGraphicsMenu::OnKeyDown(unsigned int key)
{
    return HandleSliderMenuKey(this, key);
}

static inline void RestoreMenuValues(CMenuWindow* menu, const unsigned int& mask, const int* values, unsigned int count)
{
    for (unsigned int i = 0; i < count; ++i)
        if (mask & (1u << i))
            static_cast<ZSlider*>(menu->FindControl(i))->SetValue(values[i], true);
}

void CGraphicsMenu::RestoreValues()
{
    RestoreMenuValues(this, m_initialMask, m_initialValues, ControlCount);
}

bool CGraphicsMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case Back:
        SetFadeOutGroup(m_background);
        m_groupFade = 0.4f;
        GetSystem()->PopWindow();
        break;
    case MoreOptions:
        SetFadeOutGroup(0);
        GetSystem()->PopWindow();
        GetSystem()->PushWindow(m_moreOptions);
        m_groupFade = -1.0f;
        break;
    }
    return false;
}

template<class T>
static inline void OpenSliderMenu(T* menu, unsigned int sender, bool opening)
{
    menu->CMenuWindow::OnWindowOpen(sender, opening);
    menu->GetSystem()->AddSubscriber(ZWM_SLIDER_CHANGE, _evdata(0u), menu->m_geom, 10.0f, false);
    menu->UpdateSliders(true);
}

static inline void CloseSliderMenu(CMenuWindow* menu, unsigned int sender, bool closing)
{
    menu->CMenuWindow::OnWindowClose(sender, closing);
    menu->GetSystem()->RemoveSubscriber(ZWM_SLIDER_CHANGE, _evdata(0u), menu->m_geom);
}

bool CGraphicsMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    m_initialMask = 0;
    ZGROUP* group = static_cast<ZGROUP*>(g_pSysInterface->m_engine->GeomRefToPtr(m_background));
    if (group)
    {
        if (GetVisibility(group) == 1.0f)
            SetFadeOutGroup(m_background);
        else
            SetFadeOutGroup(0);
    }
    OpenSliderMenu(this, sender, opening);
    return false;
}

bool CGraphicsMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CloseSliderMenu(this, sender, closing);
    if (!g_pSysInterface->m_disableOptions)
        g_pSysInterface->GetConfiguration()->Save();
    return false;
}

void CSoundMenu::ReadInput(DBREAD& input)
{
    m_eaxLogo = input;
    SetFadeOutGroup(input);
    m_alpha = 0;
    m_sound = 0;
    m_target = 0;
    m_time = TIMETYPE();
    if (g_pSysInterface->m_sound)
    {
        int soundSet = FindOSDSoundSet();
        m_reload = FindSoundSetMember(soundSet, "OSD_Reload");
        m_okay = FindSoundSetMember(soundSet, "OSD_Okay");
    }
    else
    {
        m_reload = 0;
        m_okay = 0;
    }
    m_notifySliders = true;
}

void CSoundMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInput(input);
    ScaleSubpositionsToAspect();
    m_geom->Hide(true);
}

void CSoundMenu::RestoreValues()
{
    RestoreMenuValues(this, m_initialMask, m_initialValues, ControlCount);
}

inline void CSoundMenu::UpdateEaxLogo(ZWINOBJ* object)
{
    if (object)
    {
        object->SetAlpha(m_alpha * m_alpha * 255.0f);
        if (m_alpha == 0.0f)
            object->Hide(true);
        else
            object->Hide(false);
    }
}

bool CSoundMenu::OnSliderChange(unsigned int id, unsigned int value)
{
    ZSlider* slider = static_cast<ZSlider*>(g_pSysInterface->m_engine->GeomRefToPtr(id));
    int control = slider->GetControlId();
    CConfigurationWin* config = static_cast<CConfigurationWin*>(g_pSysInterface->GetConfiguration());
    switch (control)
    {
    case Music:
        config->SetMusicVolume(value);
        break;
    case Speech:
        config->SetSpeechVolume(value);
        if (!slider->m_dragging)
            PlaySound(m_okay, SoundGroup::Speech);
        break;
    case Effects:
        config->SetSfxVolume(value);
        if (!slider->m_dragging)
            PlaySound(m_reload, SoundGroup::Effects);
        break;
    case Renderer:
        if (g_pSysInterface->m_sound)
        {
            CWindowsSoundModule::Device* device =
                static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDevice(int(value));
            if (device)
            {
                slider->SetExtraText(device->description);
                config->SetGenericOptionValue("SoundRender", device->name);
            }
        }
        PlaySound(m_cursor, SoundGroup::Effects);
        m_notifySliders = false;
        UpdateSliders(false);
        m_notifySliders = true;
        break;
    case UseEAX:
        {
            config->SetUseEAX(value != 0);
            slider->SetExtraText(szEnabled[value]);
            PlaySound(m_cursor, SoundGroup::Effects);
            ZWINOBJ* object = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_eaxLogo));
            m_alpha = m_target = float(value);
            UpdateEaxLogo(object);
        }
        break;
    case NumVoices:
        {
            MYSTR text;
            text = int(value);
            config->SetNumSoundBuffers(value);
            slider->SetExtraText(text);
            PlaySound(m_cursor, SoundGroup::Effects);
        }
        break;
    }
    return false;
}

void CSoundMenu::FrameUpdate()
{
    if (m_alpha != m_target)
    {
        if (m_alpha > m_target)
        {
            m_alpha -= g_pSysInterface->m_displayDelta * 4.0f;
            if (m_alpha < 0.0f)
                m_alpha = 0.0f;
        }
        else
        {
            m_alpha += g_pSysInterface->m_displayDelta * 4.0f;
            if (m_alpha > 1.0f)
                m_alpha = 1.0f;
        }
        ZWINOBJ* object = static_cast<ZWINOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_eaxLogo));
        UpdateEaxLogo(object);
    }
    else
        Deactivate(EventType::FrameUpdate, false);
    if (m_fade != 1.0f || m_groupFade != 1.0f)
    {
        CMenuWindow::FrameUpdate();
        Activate(EventType::FrameUpdate);
    }
}

bool CSoundMenu::OnKeyDown(unsigned int key)
{
    return HandleSliderMenuKey(this, key);
}

bool CSoundMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    m_initialMask = 0;
    OpenSliderMenu(this, sender, opening);
    m_device = 0;
    m_buffers = 16;
    m_eax = 0;
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    if (config)
    {
        const char* render = config->GetGenericOption("SoundRender");
        if (g_pSysInterface->m_sound)
            m_device = static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDeviceId(render);
        m_eax = config->GetGenericInt("UseEAX", 0);
        m_buffers = config->GetGenericInt("NumSoundBuffers", 16);
    }
    return false;
}

bool CSoundMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CloseSliderMenu(this, sender, closing);
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    const char* render = config->GetGenericOption("SoundRender");
    if (g_pSysInterface->m_sound)
    {
        if (m_device != static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDeviceId(render) ||
            m_eax != config->GetGenericInt("UseEAX", 0) ||
            m_buffers != config->GetGenericInt("NumSoundBuffers", 16))
            static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->ReinstallSynth();
    }
    if (!g_pSysInterface->m_disableOptions)
        g_pSysInterface->GetConfiguration()->Save();
    m_target = 0;
    m_alpha = 0;
    return false;
}

void CSoundMenu::UpdateSliders(bool initial)
{
    CConfigurationWin* config = static_cast<CConfigurationWin*>(g_pSysInterface->GetConfiguration());
    int count = 0;
    if (g_pSysInterface->m_sound)
        count = static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDeviceCount();
    const char* render = config->GetGenericOption("SoundRender");
    CWindowsSoundModule::Device* device = 0;
    if (g_pSysInterface->m_sound)
        device = static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDevice(render);
    m_soundEnabled = false;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        bool notify = true;
        if (!m_notifySliders)
            notify = false;
        if (geom->IsDerivedFrom(ZSlider::TypeID))
        {
            ZSlider* slider = static_cast<ZSlider*>(geom->m_pExtraGeom);
            switch (slider->GetControlId())
            {
            case Music:
                slider->SetValue(config->GetMusicVolume(), true);
                break;
            case Speech:
                slider->SetValue(config->GetSpeechVolume(), true);
                break;
            case Effects:
                slider->SetValue(config->GetSfxVolume(), true);
                break;
            case Renderer:
                {
                    const char* name = config->GetGenericOption("SoundRender");
                    int id = 0;
                    if (g_pSysInterface->m_sound)
                        id = static_cast<CWindowsSoundModule*>(g_pSysInterface->m_sound)->GetDeviceId(name);
                    if (count <= 1)
                        slider->Disable();
                    else
                        slider->SetRange(0, count - 1);
                    slider->SetValue(id, true);
                }
                break;
            case UseEAX:
                if (device && device->supportsEAX)
                {
                    slider->Enable();
                    slider->SetValue(config->m_useEAX, true);
                }
                else
                {
                    slider->SetValue(0, true);
                    slider->Disable();
                }
                break;
            case NumVoices:
                if (device)
                {
                    slider->SetRange(3, device->maxBuffers);
                    if (config->m_numSoundBuffers > device->maxBuffers)
                        slider->SetValue(device->maxBuffers, true);
                    else
                        slider->SetValue(config->m_numSoundBuffers, true);
                }
                else
                    slider->Disable();
                break;
            }
            if (initial)
                RecordInitialSlider(slider, m_initialValues, m_initialMask);
            if (notify)
                OnSliderChange(g_pSysInterface->m_engine->GeomPtrToRef(slider), slider->GetValue());
        }
    }
    m_soundEnabled = true;
}

void CSoundMenu::PlaySound(int wave, int group)
{
    if (MenuSoundReady(m_time, m_soundEnabled))
    {
        m_time = g_pSysInterface->m_actTime;
        DeleteSoundObject(m_sound);
        m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
        if (sound)
            sound->m_group = group;
    }
}

void CSoundMenu::Load2()
{
    ReadInput(*GetInput());
}

void CCreditsMenu::ReadInput(DBREAD& input)
{
    (void)(unsigned int)input;
    m_loaded = false;
    m_geom->Hide(true);
    float aspect = GetSystem()->m_widthScale;
    if (aspect != 1.0f)
    {
        float scale[2] = { aspect, 1.0f };
        for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
        {
            if (geom->IsDerivedFrom(ZWINPIC::TypeID))
                static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->SetScale(scale, false);
        }
    }
}

void CCreditsMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInput(input);
    ScaleSubpositionsToAspect();
}

void CCreditsMenu::Load2()
{
    ReadInput(*GetInput());
}

// These two handlers share one Windows body immediately after CreditsMenu::Load2.
bool CSoundMenu::OnCommand(unsigned int command)
{
    if (command == Back)
        GetSystem()->PopWindow();
    return false;
}

bool CCreditsMenu::OnCommand(unsigned int command)
{
    if (!command)
        GetSystem()->PopWindow();
    return false;
}

bool CCreditsMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    m_frames = 0;
    if (!m_loaded)
    {
        m_loaded = true;
        for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
        {
            if (!stricmp(geom->Name(), "ScrollText"))
            {
                ZCHAROBJ* text = static_cast<ZCHAROBJ*>(geom->m_pExtraGeom);
                text->SetText(GetInterfaceText("CreditsText"));
            }
        }
    }
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZScrollArea::TypeID))
        {
            m_scroll = static_cast<ZScrollArea*>(geom->m_pExtraGeom);
            m_scroll->Hide(false);
            m_scroll->ScrollToAbs(0.0f, true);
            m_scroll->SetCameraPri(3000);
            m_height = m_scroll->GetContentHeight();
            m_scroll->ScrollToAbs(-221.0f, true);
        }
    }
    m_time = g_pSysInterface->m_actTime;
    CMenuWindow::OnWindowOpen(sender, opening);
    return false;
}

bool CCreditsMenu::OnWindowClose(unsigned int sender, bool closing)
{
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZScrollArea::TypeID))
            static_cast<ZScrollArea*>(geom->m_pExtraGeom)->Hide(true);
    }
    CMenuWindow::OnWindowClose(sender, closing);
    m_scroll = 0;
    return false;
}

void CCreditsMenu::FrameUpdate()
{
    if (m_fade != 1.0f)
    {
        CMenuWindow::FrameUpdate();
        Activate(EventType::FrameUpdate);
    }
    if (m_scroll)
    {
        if ((g_pSysInterface->m_actTime - m_time).secs < 1024)
        {
            ++m_frames;
            return;
        }
        // The Windows path tests and sets this flag once.
        static bool initialized = false;
        if (!initialized)
            initialized = true;
        int fps = m_frames;
        float scale = 1.0f;
        while (fps > 120)
            fps = int(m_frames / ++scale);
        int distance;
        if (fps < 30)
        {
            while (fps < 30)
                fps = int(m_frames * ++scale);
            distance = (TIMETYPE::FromSeconds(120.0f * scale) *
                (g_pSysInterface->m_actTime - m_time - TIMETYPE(1)) - TIMETYPE(220)).secs >> 10;
        }
        else
        {
            float rate = 120.0f / scale;
            distance = (TIMETYPE::FromSeconds(rate) *
                (g_pSysInterface->m_actTime - m_time - TIMETYPE(1)) - TIMETYPE(220)).secs >> 10;
        }
        m_scroll->ScrollToAbs(distance, true);
        if (int(m_scroll->m_scroll) > m_height + 200)
            GetSystem()->PopWindow();
    }
}

void CEndCredits::ReadInput(DBREAD& input)
{
    m_scroll = 0;
    m_text = 0;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZScrollArea::TypeID))
        {
            m_scroll = static_cast<ZScrollArea*>(geom->m_pExtraGeom);
            if (!g_pSysInterface->m_engine->IsLoading())
            {
                m_scroll->Hide(true);
                m_scroll->ScrollToAbs(0.0f, true);
                m_scroll->SetCameraPri(10000);
            }
        }
        else if (geom->IsDerivedFrom(ZLINEOBJ::TypeID))
            m_text = static_cast<ZLINEOBJ*>(geom->m_pExtraGeom);
    }
    m_time = TIMETYPE();
    m_startScrolling = REH2_REGISTER_MESSAGE("StartScrolling", 1208);
}

void CEndCredits::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInput(input);
}

void CEndCredits::Load2()
{
    ReadInput(*GetInput());
}

int CEndCredits::Command(unsigned short message, void* data)
{
    if (message == m_startScrolling)
    {
        GetSystem()->PushWindow(m_geom);
        return 0;
    }
    return CMenuWindow::Command(message, data);
}

bool CEndCredits::OnWindowOpen(unsigned int sender, bool opening)
{
    if (opening)
    {
        int size = int(g_pSysInterface->m_displayHeight * 0.75f);
        m_scroll->SetHeight(size);
        m_scroll->SetWidth(size);
        int y = int(g_pSysInterface->m_displayHeight * 0.125f);
        float width = DisplayWidthScale(GetSystem()) * size;
        int x = int(g_pSysInterface->m_displayWidth - width * 0.9f);
        SetMenuPosition(m_scroll, x, y, 0);
        m_text->SetWidth(size);
        Activate(EventType::FrameUpdate);
        m_time = g_pSysInterface->m_frameTime;
        m_scroll->ScrollToAbs(-g_pSysInterface->m_displayHeight * 2, true);
    }
    m_scroll->Hide(false);
    return CMenuWindow::OnWindowOpen(sender, opening);
}

bool CEndCredits::OnWindowClose(unsigned int sender, bool closing)
{
    m_scroll->Hide(true);
    return CMenuWindow::OnWindowClose(sender, closing);
}

void CEndCredits::FrameUpdate()
{
    m_scroll->ScrollToAbs(AsSeconds(
        MultiplyTime(g_pSysInterface->m_frameTime - m_time, TIMETYPE(30)) -
        TIMETYPE(2 * g_pSysInterface->m_displayHeight)), true);
    if (int(m_scroll->m_scroll) > m_scroll->GetContentHeight() + 400)
    {
        g_pSysInterface->m_engine->PopScene();
        g_pSysInterface->m_engine->PushScene("MainMenu");
    }
}

void CControlsMenu::ReadInput(DBREAD& input)
{
    m_buttonViewer = input;
    SetFadeOutGroup(input);
    m_geom->Hide(true);
}

void CControlsMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    ReadInput(input);
    ScaleSubpositionsToAspect();
}

void CControlsMenu::Load2()
{
    ReadInput(*GetInput());
}

void CControlsMenu::RestoreValues()
{
    RestoreMenuValues(this, m_initialMask, m_initialValues, ControlCount);
}

bool CControlsMenu::OnCommand(unsigned int command)
{
    switch (command)
    {
    case Back:
        GetSystem()->PopWindow();
        break;
    case KeyboardSetup:
        GetSystem()->PushWindow(m_buttonViewer);
        break;
    }
    return false;
}

// The slider maps the three steps 0, 9 and 19 to reciprocal,
// normal and maximum mouse speed respectively.
static const float maxMouseSpeed = 3.5f;
static const float speedC = 1.0f / maxMouseSpeed;
static const float speedA = ((maxMouseSpeed * 9.0f - 19.0f) / 9.0f +
    10.0f / (maxMouseSpeed * 9.0f)) / 190.0f;
static const float speedB = 1.0f / 9.0f - 1.0f / (maxMouseSpeed * 9.0f) - speedA * 9.0f;

static inline float MouseSpeed(unsigned int step)
{
    return (speedA * step + speedB) * step + speedC;
}

static inline float MouseStep(float speed)
{
    float discriminant = speedB * speedB - (speedC - speed) * speedA * 4.0f;
    return (fast_sqr(discriminant) - speedB) / (speedA * 2.0f) + 0.5f;
}

bool CControlsMenu::OnSliderChange(unsigned int id, unsigned int value)
{
    ZSlider* slider = static_cast<ZSlider*>(g_pSysInterface->m_engine->GeomRefToPtr(id));
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    char text[16];
    switch (slider->GetControlId())
    {
    case MouseSensitivity:
        {
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%d", value + 1);
            slider->SetExtraText(text);
            PlaySound(m_cursor);
            float speed = MouseSpeed(value);
            if (!slider->m_dragging)
            {
                config->SetMouseSpeed(speed);
                GetSystem()->SetMouseSpeed(speed);
            }
        }
        break;
    case InvertMouse:
        slider->SetExtraText(szEnabled[value]);
        PlaySound(m_cursor);
        if (!slider->m_dragging)
            config->SetInvertMouse(value != 0);
        break;
    case VibrationMode:
        slider->SetExtraText(szEnabled[value]);
        PlaySound(m_cursor);
        if (!slider->m_dragging)
        {
            config->SetGenericOptionValue("VibrationMode", int(value));
            if (!m_initializing && value)
            {
                g_pSysInput->m_controlsEnabled = true;
                g_pSysInput->StartGCEffect(0, 2);
            }
            else
                g_pSysInput->m_controlsEnabled = false;
        }
        break;
    case TurnSensitivity:
        {
            g_pSysInterface->BeforeFormat()->SPrintF(text, "%d", value + 1);
            slider->SetExtraText(text);
            PlaySound(m_cursor);
            value += TurnStepOffset;
            float speed = MouseSpeed(value);
            if (!slider->m_dragging)
            {
                // Both calls target the same setter on Windows and PS2.
                config->SetMouseSpeed(speed);
                config->SetMouseSpeed(speed);
            }
        }
        break;
    }
    return false;
}

bool CControlsMenu::OnKeyDown(unsigned int key)
{
    return HandleSliderMenuKey(this, key);
}

bool CControlsMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    m_initializing = true;
    m_initialMask = 0;
    OpenSliderMenu(this, sender, opening);
    g_pSysInput->AllowPauseRumble(0, 2);
    g_pSysInput->StopAllGCEffects(2);
    m_initializing = false;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZBUTTON::TypeID))
        {
            ZCONTROL* control = static_cast<ZCONTROL*>(geom->m_pExtraGeom);
            if (control->GetControlId() == KeyboardSetup)
            {
                control->Disable();
                if (!g_pSysInput->HasP5())
                    control->Enable();
            }
        }
    }
    return false;
}

bool CControlsMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CloseSliderMenu(this, sender, closing);
    if (!g_pSysInterface->m_disableOptions)
        g_pSysInterface->GetConfiguration()->Save();
    g_pSysInput->AllowPauseRumble(0, 0);
    return false;
}

void CControlsMenu::UpdateSliders(bool initial)
{
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    m_soundEnabled = false;
    for (const ZBaseGeom* geom = m_geom->m_pBaseGeom; geom; m_geom->RecurGetNext(&geom))
    {
        if (geom->IsDerivedFrom(ZSlider::TypeID))
        {
            ZSlider* slider = static_cast<ZSlider*>(geom->m_pExtraGeom);
            switch (slider->GetControlId())
            {
            case MouseSensitivity:
                {
                    int step = int(float_floor(MouseStep(config->GetMouseSpeed())));
                    slider->SetValue(step, true);
                }
                break;
            case InvertMouse:
                slider->SetValue(config->GetInvertMouse(), true);
                break;
            case VibrationMode:
                slider->SetValue(config->GetGenericInt("VibrationMode", 0), true);
                break;
            case TurnSensitivity:
                {
                    float step = MouseStep(config->GetMouseSpeed()) - TurnStepOffset;
                    slider->SetValue(int(float_floor(step)), true);
                }
                break;
            }
            OnSliderChange(g_pSysInterface->m_engine->GeomPtrToRef(slider), slider->GetValue());
            if (initial)
                RecordInitialSlider(slider, m_initialValues, m_initialMask);
        }
    }
    m_soundEnabled = true;
}

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_AdjustScreenMenu_ClassInfo(
    "ZWINDOW_AdjustScreenMenu", sizeof(CAdjustScreenMenu), 0, "AdjustScreenMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::FrameUpdate |
        EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CAdjustScreenMenu>::AllocOne);

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_DiskErrorDialog_ClassInfo(
    "ZWINDOW_DiskErrorDialog", sizeof(CDiskErrorDialog), 0, "DiskErrorDialog", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::End | EventType::Command,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CDiskErrorDialog>::AllocOne);

inline void CAdjustScreenMenu::Init2()
{
    m_geom->Hide(true);
}

inline void CDiskErrorDialog::Init2()
{
    const ZBaseGeom* geom = m_geom->m_pBaseGeom;
    SetMenuPosition(m_geom, g_pSysInterface->m_displayWidth / 2 - geom->Size()[0],
        g_pSysInterface->m_displayHeight / 2 - geom->Size()[1], 0);
    GetSystem()->PushWindow(m_geom);
    GetSystem()->GetCamera()->SetBackColor(-1);
}

// Both error dialogs share a non-inline OnCommand contribution under VC6.
inline bool CDiskErrorDialog::OnCommand(unsigned int command)
{
    return ErrorDialogCommand(this, command);
}

inline bool CDiskErrorDialog::OnKeyDown(unsigned int key)
{
    CMenuWindow::OnKeyDown(key);
    return false;
}

inline bool CDiskErrorDialog::OnWindowClose(unsigned int sender, bool closing)
{
    g_pSysInterface->m_engine->PopAllScenes();
    g_pSysInterface->m_engine->PushScene(
        CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "strErrorScene"));
    return false;
}

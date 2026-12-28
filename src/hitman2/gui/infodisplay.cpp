#define REH2_INLINE_TIME_CONVERSION
#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\infodisplay.cpp"

#include "engine/zwindows/winsys.h"
#include "engine/geomsbase/zroom.h"
#include "engine/drawing/renderbase.h"
#include "engine/zwindows/wingfx.h"
#include "engine/zwindows/zlineobj.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/zmath.h"
#include "engine/audio/soundset_inline.h"
#include "engine/timetype_math.inl"
#include "hitman2/gui/infodisplay.h"

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_InfoDisplay_ClassInfo(
    "ZWINGROUP_InfoDisplay", sizeof(CInfoDisplay), 0, "InfoDisplay", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CInfoDisplay>::AllocOne);

CInfoDisplay::CInfoDisplay()
    : m_alpha(1.0f), m_index(1), m_failed(false), m_enabled(true)
{
    m_msgInfo = REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 18);
    m_msgWarning = REH2_REGISTER_MESSAGE("MSG_DISPLAYWARNING", 19);
    m_msgHint = REH2_REGISTER_MESSAGE("MSG_DISPLAYHINT", 20);
    m_msgFailed = REH2_REGISTER_MESSAGE("MSG_MISSIONFAILED", 21);
    m_msgEnable = REH2_REGISTER_MESSAGE("MSG_ENABLEINFOS", 22);
    m_msgDisable = REH2_REGISTER_MESSAGE("MSG_DISABLEINFOS", 23);
}

void CInfoDisplay::Init(ZWINGROUP* group, DBREAD& input)
{
    CWinEvent<ZWINGROUP>::Init(group, input);
    m_infoColor = 0x2b72ff;
    m_warningColor = 0xff0000;
    m_hintColor = 0xff00;
    m_textColor = 0xccddff;
    m_fadeDelay = 5.0f;
    m_clearDelay = 10.0f;
    m_fontRef = input;
    m_x = input;
    m_y = input;
    unsigned int set = input;
    if (g_pSysInterface->m_sound && set)
    {
        m_warningSound = FindSoundSetMember(set, "OSD_Warning*");
        m_infoSound = FindSoundSetMember(set, "OSD_Info*");
        m_hintSound = FindSoundSetMember(set, "OSD_Hint*");
    }
}

void CInfoDisplay::Init2()
{
    ZWinGfxHandler* gfx = GetSystem()->GetGfxHandler();
    ZFONT* font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(m_fontRef));
    ZFONT* outline = static_cast<ZFONT*>(gfx->FindGeom("CopperplateGothic-18_Outline", 0));
    Line* line = m_lines;
    for (int i = 0; i < LineCount; ++i, ++line)
    {
        unsigned int width = g_pSysInterface->m_displayWidth - 170;
        line->message = gfx->CreateMultiLineText(m_geom, "", width);
        line->messageOutline = gfx->CreateText(m_geom, "");
        line->heading = gfx->CreateText(m_geom, "");
        line->headingOutline = gfx->CreateText(m_geom, "");
        line->heading->m_lineSpacing = -6;
        line->headingOutline->m_lineSpacing = -12;
        line->message->m_lineSpacing = -6;
        line->messageOutline->m_lineSpacing = -12;
        line->y = line->height = 0;
        line->heading->SetFont(font);
        line->headingOutline->SetFont(outline);
        line->message->SetFont(font);
        line->messageOutline->SetFont(outline);
        line->message->SetColor(m_textColor);
        line->messageOutline->SetColor(0u);
    }
    InitLocations();
    m_height = 0;
}

void CInfoDisplay::End()
{
}

void CInfoDisplay::InitLocations()
{
    m_y = g_pSysInterface->m_displayHeight - 20.0f - 20.0f;
    m_x = 43.0f;
    for (int i = 0; i < LineCount; ++i)
        m_lines[i].y = g_pSysInterface->m_displayHeight - m_y;
}

void CInfoDisplay::UpdateDisplay()
{
    float progress = m_progress;
    progress *= progress;
    float offset = progress * m_height - m_height;
    float alpha = m_alpha * 255.0f;
    for (int i = 0; i < LineCount; ++i)
    {
        int index = (m_index + i) & (LineCount - 1);
        float fade = 1.0f - offset * 0.015f;
        if (fade < 0.0f)
            fade = 0.0f;
        else if (fade > 1.0f)
            fade = 1.0f;
        offset += m_lines[index].height;
        m_lines[index].y = m_y - offset;
        ZCHAROBJ* heading = m_lines[index].heading;
        float intensity = (float)((double)(fade * fade) * alpha);
        int opacity = (int)intensity;
        heading->SetAlpha(opacity);
        m_lines[index].headingOutline->SetAlpha(opacity);
        m_lines[index].message->SetAlpha(opacity);
        m_lines[index].messageOutline->SetAlpha(opacity);
    }
}

void CInfoDisplay::Hide(bool hide)
{
    for (int i = 0; i < LineCount; ++i)
    {
        m_lines[i].message->Hide(hide);
        m_lines[i].heading->Hide(hide);
        m_lines[i].messageOutline->Hide(hide);
        m_lines[i].headingOutline->Hide(hide);
    }
}

inline void CInfoDisplay::ClearLines()
{
    for (int i = 0; i < LineCount; ++i)
    {
        m_lines[i].heading->Clear();
        m_lines[i].message->Clear();
        m_lines[i].headingOutline->Clear();
        m_lines[i].messageOutline->Clear();
    }
}

void CInfoDisplay::FrameUpdate()
{
    float speed = 80.0f / (m_height + REH2_MATH_EPSILON);
    if (m_height != 0 && m_progress >= 1.0f)
    {
        if (m_failed)
            Deactivate(EventType::FrameUpdate, false);
        m_height = m_progress = 0;
    }
    else
    {
        float delta = g_pSysInterface->m_frameDelta;
        m_progress += delta * speed;
    }
    TIMETYPE elapsed = g_pSysInterface->m_frameTime - TIMETYPE(m_start);
    if (elapsed > TIMETYPE(m_fadeDelay))
    {
        if (elapsed > TIMETYPE(m_clearDelay))
        {
            if (m_alpha > REH2_MATH_EPSILON)
            {
                m_alpha -= g_pSysInterface->m_frameDelta * 2.0f;
                if (m_alpha <= REH2_MATH_EPSILON)
                {
                    m_alpha = 0;
                    ClearLines();
                }
            }
            else
                Deactivate(EventType::FrameUpdate, false);
        }
        else if (m_alpha > 0.6)
            m_alpha -= g_pSysInterface->m_frameDelta * 2.0f;
    }
    UpdateDisplay();
}

inline void CInfoDisplay::DisplayMessage(MYSTR& heading, const char* label, const char* text,
                                        const unsigned int& sound, const unsigned int& color, bool info)
{
    InitialiseDisplay();
    heading = g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Info", label);
    heading += ": ";
    g_pSysInterface->m_engine->m_pRoot->AddSound2d(sound);
    m_lines[m_index].heading->SetColor(color);
    m_lines[m_index].headingOutline->SetColor(HalfBrite(color));
    AddLine(heading, text, info);
}

void CInfoDisplay::AddInfo(const char* text)
{
    if (!CanDisplay())
        return;
    MYSTR heading;
    DisplayMessage(heading, "Information", text, m_infoSound, m_infoColor, true);
}

void CInfoDisplay::AddWarning(const char* text)
{
    if (!CanDisplay())
        return;
    MYSTR heading;
    DisplayMessage(heading, "Warning", text, m_warningSound, m_warningColor, false);
}

void CInfoDisplay::AddHint(const char* text)
{
    if (!CanDisplay())
        return;
    MYSTR heading;
    DisplayMessage(heading, "Hint", text, m_hintSound, m_hintColor, false);
}

void CInfoDisplay::AddLine(const char* heading, const char* text, bool)
{
    MYSTR message(g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("", text));
    m_lines[m_index].heading->SetText(heading);
    m_lines[m_index].headingOutline->SetText(heading);
    m_lines[m_index].y = m_y;
    m_lines[m_index].message->SetText(message);
    if (m_lines[m_index].message->m_text)
        m_lines[m_index].messageOutline->SetText(m_lines[m_index].message->m_text);
    else
        m_lines[m_index].messageOutline->Clear();
    m_lines[m_index].height = m_lines[m_index].message->m_pBaseGeom->Size()[1] * 2.0f + 4.0f;
    m_height = m_lines[m_index].height;
}

void CInfoDisplay::Disable(bool disable)
{
    m_enabled = !disable;
}

void CInfoDisplay::MissionFailed()
{
    if (CanDisplay())
    {
        ClearLines();
        AddInfo("AllLevels/Statistics/MissionFailed");
        m_failed = true;
    }
}

void CInfoDisplay::InitialiseDisplay()
{
    m_index = (m_index - 1) & (LineCount - 1);
    m_start = AsSeconds(g_pSysInterface->m_frameTime);
    m_progress = REH2_MATH_EPSILON;
    m_alpha = 1.0f;
    Hide(false);
    Activate(EventType::FrameUpdate);
}

void CInfoDisplay::Draw(ZRender* render, ZCAMERA* camera, const float*, const float*)
{
    if (!m_enabled)
        return;
    float matrix[9], pos[3];
    mreset(matrix);
    Line* line = m_lines;
    for (int i = 0; i < LineCount; ++i, ++line)
    {
        pos[0] = m_x + 2.0f;
        pos[1] = line->y - 2.0f;
        pos[2] = 0;
        line->headingOutline->Draw(render, camera, matrix, pos);
        pos[0] += 2.0f;
        pos[1] += 2.0f;
        line->heading->Draw(render, camera, matrix, pos);
        pos[0] = pos[0] + line->heading->m_pBaseGeom->Size()[0] * 2.0f + 2.0f;
        pos[0] -= 2.0f;
        pos[1] -= 2.0f;
        line->messageOutline->Draw(render, camera, matrix, pos);
        pos[0] += 2.0f;
        pos[1] += 2.0f;
        line->message->Draw(render, camera, matrix, pos);
    }
}

void CInfoDisplay::SetModified(bool modified)
{
    for (int i = 0; i < LineCount; ++i)
    {
        m_lines[i].heading->m_positionChanged = modified;
        m_lines[i].message->m_positionChanged = modified;
        m_lines[i].headingOutline->m_positionChanged = modified;
        m_lines[i].messageOutline->m_positionChanged = modified;
    }
}

bool CInfoDisplay::Load(ZLoadGame* game)
{
    CWinEvent<ZWINGROUP>::Load(game);
    for (int i = 0; i < LineCount; ++i)
    {
        *game >> reinterpret_cast<ZGEOM*&>(m_lines[i].heading);
        *game >> reinterpret_cast<ZGEOM*&>(m_lines[i].headingOutline);
        *game >> reinterpret_cast<ZGEOM*&>(m_lines[i].message);
        *game >> reinterpret_cast<ZGEOM*&>(m_lines[i].messageOutline);
        *game >> m_lines[i].height;
        *game >> m_lines[i].y;
    }
    *game >> m_warningSound;
    *game >> m_infoSound;
    *game >> m_hintSound;
    *game >> m_fontRef;
    *game >> m_x;
    *game >> m_y;
    *game >> m_warningColor;
    *game >> m_infoColor;
    *game >> m_hintColor;
    *game >> m_textColor;
    *game >> m_alpha;
    *game >> m_fadeDelay;
    *game >> m_clearDelay;
    *game >> m_start;
    *game >> m_index;
    *game >> m_progress;
    *game >> m_enabled;
    *game >> m_failed;
    return true;
}

bool CInfoDisplay::Save(ZSaveGame* game)
{
    CWinEvent<ZWINGROUP>::Save(game);
    for (int i = 0; i < LineCount; ++i)
    {
        *game << m_lines[i].heading;
        *game << m_lines[i].headingOutline;
        *game << m_lines[i].message;
        *game << m_lines[i].messageOutline;
        *game << m_lines[i].height;
        *game << m_lines[i].y;
    }
    *game << m_warningSound;
    *game << m_infoSound;
    *game << m_hintSound;
    *game << m_fontRef;
    *game << m_x;
    *game << m_y;
    *game << m_warningColor;
    *game << m_infoColor;
    *game << m_hintColor;
    *game << m_textColor;
    *game << m_alpha;
    *game << m_fadeDelay;
    *game << m_clearDelay;
    *game << m_start;
    *game << m_index;
    *game << m_progress;
    *game << m_enabled;
    *game << m_failed;
    return true;
}

void CInfoDisplay::Load2()
{
    InitLocations();
}

unsigned int CInfoDisplay::HalfBrite(unsigned int color)
{
    return (color & 0xff000000) | ((color >> 2) & 0x3f3f3f);
}

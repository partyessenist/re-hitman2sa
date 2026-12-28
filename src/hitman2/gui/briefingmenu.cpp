#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\gui\\briefingmenu.cpp"

#include "engine/zwindows/windowalignment.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zstring.h"
#include "hitman2/characters/globalval.h"
#include "engine/zwindows/zscrollarea.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "hitman2/characters/difficulty.h"
#include "engine/timetype_math.inl"
#include "engine/system/actionmapdefinition.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/drawing/renderbase.h"
#include "engine/audio/audio.h"
#include "hitman2/gui/MainMenu.h"
#include "engine/zwindows/winsys.h"
#include "hitman2/gui/menu_window_inline.h"
#include "hitman2/gui/menu_osd_inline.h"
#include "hitman2/gui/menu_position_inline.h"
#include "hitman2/gui/ingamemap.h"
#include "engine/enginedata/resourcecollection.h"
#include "hitman2/characters/levelcontrol.h"
#include <string.h>

#pragma pack(push, 1)
class CBriefingMenu : public CMenuWindow
{
public:
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Init2();
    virtual void End();
    virtual void Load2();
    virtual void Load3();
    virtual bool OnCommand(unsigned int command);
    virtual int Command(unsigned short message, void* data);
    virtual void FrameUpdate();
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual bool OnKeyDown(unsigned int key);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);

    struct Objective
    {
        int index;
        const char* text;
    };

    struct Completion
    {
        int index;
        int completed;
    };

    // Inferred command names. Button 3 has a Savegames caption but opens LevelMenu.
    enum
    {
        Quit = 11, ReplayNarration = 12, OpenLevelMenu = 13, Continue = 14,
        CancelQuit = 30, ConfirmQuit = 31,
        MediaBase = 200, MediaCount = 6
    };

    void ReadInputs(DBREAD& input);
    void InitPositions();
    void AllignButtons();
    void SetMediaCaptions();
    void StretchBitmaps(ZGROUP* group, char* name);
    void SetLocaleFolder(char* folder);
    void StartNarrating();
    void StopNarrating();
    void HackC3_2(char* name);
    bool NarrateBriefing(int index);
    void ShowBriefingMenu(bool show, bool);
    void SetObjective(void* data);
    void SetObjective(int index, const char* text);
    void SetObjectiveCompleted(void* data);
    void ShowConfirmationDialog();
    void HideConfirmationDialog();
    void PauseScene(bool pause);

    // The second volume calculation reloads the scale after the first call.
    void ApplyNarrationFade(const float& scale)
    {
        g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Effects,
            m_sfxVolume * scale, SoundGroup::Linear);
        g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Music,
            m_musicVolume * scale, SoundGroup::Linear);
    }

    ZScrollArea* m_scroll;
    SREF m_sound;
    MYSTR m_sceneName;
    ZCAMERA* m_camera;
    float m_duration;
    float m_scrollSpeed;
    float m_scrollRemaining;
    float m_scrollOffset;
    int m_narrationIndex;
    int m_startupFrames;
    TIMETYPE m_narrationDelay;
    float m_sfxVolume;
    float m_musicVolume;
    float m_volumeScale;
    float m_fadeStart;
    unsigned int m_confirmation;
    ZGEOM* m_photo;
    char m_media[MediaCount][128];
    char m_folder[128];
    char m_narrationFormat[128];
    char m_nextScene[128];
    char m_lines[16];
    unsigned int m_refs[MediaCount];
    unsigned short m_msgShow;
    unsigned short m_msgFolder;
    unsigned short m_msgObjective;
    unsigned short m_msgCompleted;
    unsigned short m_msgCutEnd;
    unsigned short m_msgAvailable;
    int m_completed;
    TIMETYPE m_notifyTime;
    float m_buttonPositions[8][3];
    bool m_buttonsAligned;
    bool m_show;
    bool m_standalone;
    bool m_skipSelection;
    bool m_narrating;
    bool m_advanceScene;
    bool m_mediaActive;
    bool m_hasObjectives;
    bool m_fadeDown;
    bool m_fadeUp;
    bool m_clearScreen;
    bool m_photoActions;
};
#pragma pack(pop)

__declspec(dllexport) ZROUTCLASSINFO ZWINDOW_BriefingMenu_ClassInfo(
    "ZWINDOW_BriefingMenu", sizeof(CBriefingMenu), 0, "BriefingMenu", "ZWINDOW",
    1, EventType::Init | EventType::Init2 | EventType::FrameUpdate | EventType::Command |
        RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CBriefingMenu>::AllocOne);

SInputActionDefinition ZActionMapActionsPhotoActions[] = {
    {"PhotoCancel1", ActionActivation::Tap, "K_ESCAPE", "0", 0, 0, 0},
    {"PhotoCancel2", ActionActivation::Tap, "M_LBUTTON", "0", 0, 0, 0},
    {0}
};

REH2_ACTION_MAP(PhotoActions, false)

// SLUS local symbol for the folder passed from ReadInputs to Init2.
static char defekt[128];

void CBriefingMenu::ReadInputs(DBREAD& input)
{
    for (int i = 0; i < MediaCount; ++i)
    {
        strcpy(m_media[i], input);
        m_refs[i] = input;
    }
    strcpy(defekt, input);
    m_standalone = (int)input != 0;
    strcpy(m_nextScene, input);
    if (input.GetType() == DataTag::Long)
        m_skipSelection = (int)input != 0;
    else
        m_skipSelection = false;
    m_photo = 0;
    m_advanceScene = true;
    m_mediaActive = false;
    m_msgShow = REH2_REGISTER_MESSAGE("MSG_SHOWBRIEFINGMENU", 56);
    m_msgObjective = REH2_REGISTER_MESSAGE("SetObjective", 57);
    m_msgFolder = REH2_REGISTER_MESSAGE("SetLocaleFolder", 58);
    m_msgCompleted = REH2_REGISTER_MESSAGE("SetObjectiveCompleted", 59);
    m_msgCutEnd = REH2_REGISTER_MESSAGE("CutSequence_End", 60);
    m_msgAvailable = REH2_REGISTER_MESSAGE("BriefingAvailable", 61);
    m_scrollSpeed = 0;
}

void CBriefingMenu::End()
{
    g_pSysInterface->m_actions->RemoveActionMap("PhotoActions");
}

void CBriefingMenu::Init(ZWINDOW* window, DBREAD& input)
{
    CMenuWindow::Init(window, input);
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapPhotoActionsInstance, "PhotoActions", 0);
    ReadInputs(input);
    m_sound = 0;
    m_fadeUp = false;
    m_fadeDown = false;
    m_show = false;
    m_narrating = false;
    m_hasObjectives = false;
    m_buttonsAligned = false;
    m_scrollRemaining = 0;
    m_scrollOffset = 0;
    m_narrationIndex = 0;
    m_narrationDelay = TIMETYPE();
    m_narrationFormat[0] = 0;
    m_completed = 0;
    m_notifyTime = TIMETYPE(1);
    REF* entry = g_pSysInterface->m_engine->m_SceneStack.GetRefPtrNr(0);
    m_sceneName = reinterpret_cast<NewScene*>(entry + 1)->_SceneName;
    g_pSysInterface->m_engine->GetGlobalCom()->SetVal("strCurrentBriefing", (char*)m_sceneName);
    m_clearScreen = false;
    m_startupFrames = 0;
}

void CBriefingMenu::Init2()
{
    ScaleSubpositionsToAspect();
    InitPositions();
    m_scroll = static_cast<ZScrollArea*>(m_geom->FindGeom("Briefing\\dummy00\\ScrollArea", 0));
    if (g_pSysInterface->m_currentRender->IsWideScreen())
    {
        float center[3];
        m_scroll->m_pBaseGeom->GetPos(center);
        center[0] += 30.0f;
        m_scroll->SetPos(center);
    }
    SetSceneGeomRef("rBRIEFINGMENU", m_geom);
    if (m_standalone)
    {
        SetLocaleFolder(defekt);
        StretchBitmaps(g_pSysInterface->m_engine->m_pRoot, "Bitmaps");
        SetMediaCaptions();
    }
    m_geom->Hide(true);
    ZGROUP* photos = static_cast<ZGROUP*>(
        g_pSysInterface->m_engine->m_pRoot->FindGeom("BriefingPhotos", 0));
    if (photos)
    {
        for (int i = 0; i < 5; ++i)
        {
            char name[12];
            g_pSysInterface->BeforeFormat()->SPrintF(name, "Photo%d", i + 1);
            ZGEOM* photo = photos->FindGeom(name, 0);
            if (photo)
                photo->Hide(true);
        }
    }
    m_scroll->ScrollToAbs(-208.0f, true);
    m_camera = GetSystem()->GetCamera();
    m_camera->DeactivateCam();
}

static inline void SetWindowPosition(ZWINDOW* window, float x, float y)
{
    float position[3] = { x, y, 0 };
    window->SetPos(position);
}

void CBriefingMenu::InitPositions()
{
    float x = MenuLayout::OffsetX();
    float y = MenuLayout::OffsetY();
    SetWindowPosition(m_geom, x > 0 ? x : 0, y > 0 ? y : 0);
    ZGEOM* dialog = m_geom->FindGeom("ConfirmationDialog", 0);
    if (dialog)
    {
        dialog->Hide(true);
        m_confirmation = g_pSysInterface->m_engine->GeomPtrToRef(dialog);
        ZBaseGeom* base = dialog->m_pBaseGeom;
        float center[3];
        base->GetCen(center);
        center[0] += (g_pSysInterface->m_displayWidth >> 1) - base->Size()[0];
        center[1] += (g_pSysInterface->m_displayHeight >> 1) - base->Size()[1];
        dialog->SetPos(center);
    }
}

// SLUS 0x1f6dc0. Windows retains the positions and flag in Save and Load.
inline void CBriefingMenu::AllignButtons()
{
    const char* names[] = {"Buttons\\1", "Buttons\\3", "Buttons\\4", "Briefing",
                           "Objectives", "Files", "FilesTitle", "MissionBriefingTitle"};
    float extraWidth = 0.0f;
    if (g_pSysInterface->m_displayWidth > MenuLayout::Width)
        extraWidth = static_cast<float>(g_pSysInterface->m_displayWidth - MenuLayout::Width);
    const float offsets[][2] = {{extraWidth + 30.0f, 5.0f}, {extraWidth + 15.0f, 5.0f}, {0.0f, 5.0f},
                                {0.0f, 15.0f}, {0.0f, 15.0f}, {0.0f, 15.0f}, {0.0f, 15.0f}, {0.0f, 15.0f}};
    for (int i = 0; i < 8; ++i)
    {
        ZGEOM* geom = m_geom->FindGeom(names[i], 0);
        float* pos = m_buttonPositions[i];
        if (!m_buttonsAligned)
        {
            geom->m_pBaseGeom->GetPos(pos);
            pos[0] += offsets[i][0];
            pos[1] += offsets[i][1];
        }
        geom->SetPos(pos);
    }
    m_buttonsAligned = true;
}

void CBriefingMenu::SetMediaCaptions()
{
    for (int i = 0; i < MediaCount; ++i)
    {
        char name[32];
        g_pSysInterface->BeforeFormat()->SPrintF(name, "Files\\%d", i + 1);
        ZCONTROL* control = static_cast<ZCONTROL*>(m_geom->FindGeom(name, 0));
        if (m_media[i][0])
        {
            const char* states[] = {"Normal", "Disabled", "Focused"};
            for (int j = 0; j < 3; ++j)
            {
                ZCHAROBJ* text = static_cast<ZCHAROBJ*>(control->FindGeom(states[j], 0));
                if (text)
                    text->SetTextId("", m_media[i]);
            }
            control->Enable();
        }
        else
            control->Disable();
    }
}

void CBriefingMenu::StretchBitmaps(ZGROUP* group, char* name)
{
    ZGROUP* bitmaps = static_cast<ZGROUP*>(group->FindGeom(name, 0));
    if (bitmaps)
    {
        const char* names[] = {"Background", "Photo1", "Photo2", "Photo3", "Photo4", "Photo5"};
        for (int i = 0; i < 6; ++i)
        {
            ZWINOBJ* bitmap = static_cast<ZWINOBJ*>(bitmaps->FindGeom(names[i], 0));
            if (bitmap)
            {
                bitmap->SetAlignment(WindowAlign::CenterX | WindowAlign::CenterY);
                bitmap->SetPos(g_pSysInterface->m_displayWidth >> 1,
                    g_pSysInterface->m_displayHeight >> 1, 100.0f);
                if (i)
                    bitmap->Hide(true);
            }
        }
    }
}

void CBriefingMenu::Load2()
{
    g_pSysInterface->m_actions->AddActionMap(&ZActionMapPhotoActionsInstance, "PhotoActions", 0);
}

void CBriefingMenu::Load3()
{
    CMenuWindow::Load3();
    InitPositions();
    if (g_pSysInterface->m_displayWidth > MenuLayout::Width)
    {
        SetWindowPosition(m_geom, MenuLayout::OffsetX(), MenuLayout::OffsetY());
    }
}

bool CBriefingMenu::OnCommand(unsigned int command)
{
    if (command >= MediaBase + 1 && command <= MediaBase + MediaCount)
    {
        PlaySound(m_cursor);
        command -= MediaBase;
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(m_refs[command - 1]);
        if (stristr(m_media[command - 1], "video"))
        {
            m_mediaActive = true;
            ShowBriefingMenu(false, false);
            Activate(EventType::FrameUpdate);
            m_geom->SendCommand(target, REH2_REGISTER_MESSAGE("CutSequence_Start", 421),
                (void*)g_pSysInterface->m_engine->GeomPtrToRef(m_geom));
        }
        else if (stristr(m_media[command - 1], "map"))
        {
            m_mediaActive = true;
            Activate(EventType::FrameUpdate);
            CIngameMap* map = GetIngameMap();
            if (map)
                map->OpenMap();
        }
        else if (stristr(m_media[command - 1], "photo") && target)
        {
            m_mediaActive = true;
            ShowBriefingMenu(false, false);
            Activate(EventType::FrameUpdate);
            GetSystem()->SetClearScreen(true);
            m_photo = target;
            m_photoActions = false;
            target->Hide(false);
        }
        ZGEOM* background = GetSystem()->FindGeom("Bitmaps\\Background", 0);
        if (background)
            background->Hide(true);
    }
    else if (command == ReplayNarration)
    {
        PlaySound(m_cursor);
        StopNarrating();
        StartNarrating();
    }
    else if (command == Continue)
    {
        PlaySound(m_enter);
        StopNarrating();
        GetSystem()->PopWindow();
    }
    else if (command == Quit)
        ShowConfirmationDialog();
    else if (command == OpenLevelMenu)
    {
        FlushGlobalVal("strPrevScene");
        PushGlobalVal("strPrevScene", m_sceneName);
        g_pSysInterface->m_engine->PopScene();
        g_pSysInterface->m_engine->PushScene("AllLevels\\LevelMenu");
    }
    else if (command == CancelQuit)
        HideConfirmationDialog();
    else if (command == ConfirmQuit)
    {
        PlaySound(m_exit);
        StopNarrating();
        if (m_standalone)
        {
            HideConfirmationDialog();
            PauseScene(false);
            g_pSysInterface->m_engine->PopScene();
            g_pSysInterface->m_engine->PushScene("MainMenu");
        }
        else
            ShowBriefingMenu(false, false);
    }
    return false;
}

int CBriefingMenu::Command(unsigned short message, void* data)
{
    if (message == m_msgShow)
    {
        bool show = data != 0;
        ShowBriefingMenu(show, false);
        if (show)
            StartNarrating();
        else
            StopNarrating();
        unsigned int osd = ReadSceneCom("rOSD");
        bool disable = show;
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISABLEFRAMEUPD", 529), &disable);
    }
    else if (message == m_msgCutEnd)
    {
        ShowBriefingMenu(true, false);
        m_mediaActive = false;
    }
    else if (message == m_msgObjective)
        SetObjective(data);
    else if (message == m_msgFolder)
        SetLocaleFolder(static_cast<char*>(data));
    else if (message == m_msgCompleted)
        SetObjectiveCompleted(data);
    else if (message == m_msgAvailable)
        *static_cast<int*>(data) = m_hasObjectives;
    else
        return CMenuWindow::Command(message, data);
    return 0;
}

void CBriefingMenu::SetLocaleFolder(char* folder)
{
    strncpy(m_folder, folder, sizeof(m_folder));
    MYSTR prefix(m_folder);
    prefix += "/Laptop/";
    if (m_standalone)
    {
        unsigned int osd = ReadSceneCom("rOSD");
        bool disable = true;
        m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISABLEFRAMEUPD", 575), &disable);
        for (unsigned int i = 1; i < 7; ++i)
        {
            char digit[] = "0";
            digit[0] = '0' + i;
            MYSTR objective = prefix + digit;
            if (g_pSysInterface->m_engine->m_pLocaleResources->HasResource(objective))
            {
                SetObjective(i, objective);
                Completion status;
                status.index = i;
                status.completed = 0;
                SetObjectiveCompleted(&status);
            }
        }
    }

    MYSTR key(m_folder);
    key += "/formatstring";
    char format[128] = "";
    strcat(format, m_folder);
    strcat(format, "/");
    Resource resource;
    Resource* entry = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(key, &resource);
    if (entry)
        strcat(format, entry->GetMetaInfo());
    else
        strcat(format, "MissionBriefing/%da");
    strncpy(m_narrationFormat, format, sizeof(m_narrationFormat));

    MYSTR text;
    char name[256];
    int index = 1;
    g_pSysInterface->BeforeFormat()->SPrintF(name, m_narrationFormat, index);
    HackC3_2(name);
    while ((entry = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(name, &resource)) != 0)
    {
        text += entry->GetText();
        text += "\n\x02\n";
        ++index;
        g_pSysInterface->BeforeFormat()->SPrintF(name, m_narrationFormat, index);
        HackC3_2(name);
    }

    ZCHAROBJ* label = static_cast<ZCHAROBJ*>(m_scroll->FindGeom("Text", 0));
    label->SetText(text);
    char* displayed = label->m_text;
    if (displayed)
    {
        int lines = 0;
        int section = 0;
        m_lines[section] = 8;
        for (index = 0; index < strlen(displayed); ++index)
        {
            if (displayed[index] == '\n')
                ++lines;
            if (displayed[index] == 2)
            {
                ++index;
                m_lines[++section] = lines + 1;
                lines = 0;
            }
        }
    }
    if (!m_standalone)
    {
        ZGROUP* photos = static_cast<ZGROUP*>(GetSystem()->FindGeom("BriefingPhotos", 0));
        if (photos)
        {
            for (int i = 0; i < 5; ++i)
            {
                char photoName[8];
                g_pSysInterface->BeforeFormat()->SPrintF(photoName, "Photo%d", i + 1);
                ZGEOM* photo = photos->FindGeom(photoName, 0);
                if (photo)
                {
                    g_pSysInterface->BeforeFormat()->SPrintF(m_media[i], "%s/Laptop/Files/Photo%d",
                        m_folder, i + 1);
                    photo->Hide(true);
                    m_refs[i] = g_pSysInterface->m_engine->GeomPtrToRef(photo);
                }
            }
            StretchBitmaps(GetSystem(), "BriefingPhotos");
        }
        SetMediaCaptions();
    }
}

void CBriefingMenu::StartNarrating()
{
    m_narrating = true;
}

void CBriefingMenu::StopNarrating()
{
    m_scroll->ScrollToAbs(-208.0f, true);
    m_scrollRemaining = 0;
    m_scrollOffset = 0;
    m_narrationIndex = 0;
    m_narrationDelay = TIMETYPE();
    ZCONTROL* button = static_cast<ZCONTROL*>(m_geom->FindGeom("Buttons\\2", 0));
    if (button)
        button->Enable();
    m_narrating = false;
    ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
    if (sound)
    {
        delete sound;
        m_sound = 0;
    }
}

void CBriefingMenu::HackC3_2(char* name)
{
    if (!memicmp(name, "C3-2", 4))
    {
        memcpy(name + 4, name + 5, strlen(name + 5));
        name[strlen(name) - 1] = 0;
    }
}

bool CBriefingMenu::NarrateBriefing(int index)
{
    char name[128];
    g_pSysInterface->BeforeFormat()->SPrintF(name, m_narrationFormat, index);
    HackC3_2(name);
    Resource resource;
    Resource* entry = g_pSysInterface->m_engine->m_pLocaleResources->GetResource(name, &resource);
    if (!entry)
        return false;
    const char* file = entry->GetFilename();
    if (!file || !g_pSysInterface->m_sound)
        return false;

    MYSTR path("*");
    path += file;
    char* waveName = path;
    if (!striwcmp(name, "C6-2*"))
    {
        m_duration = 8.0f;
        return true;
    }

    int wave = g_pSysInterface->m_sound->FindWave(waveName);
    m_duration = g_pSysInterface->m_sound->GetWaveDuration(wave);
    m_sound = g_pSysInterface->m_engine->m_pRoot->AddSound2d(wave);
    ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
    if (sound)
    {
        sound->m_volume = 60.0f;
        sound->m_group = SoundGroup::Speech;
        return true;
    }
    return false;
}

void CBriefingMenu::ShowBriefingMenu(bool show, bool update)
{
    if (!show && m_photo)
        return;

    m_show = show;
    m_advanceScene = update;
    unsigned int osd = ReadSceneCom("rOSD");
    SetMenuOSDHidden(m_geom, osd, show, 758);
    if (show)
    {
        m_camera->ActivateCam();
        GetSystem()->PushWindow(m_geom);
    }
    else
    {
        while (WindowCount(GetSystem()) > 0)
            GetSystem()->PopWindow();
    }
    m_advanceScene = true;
}

void CBriefingMenu::FrameUpdate()
{
    ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
    if (m_narrating && (!m_sound || !sound))
    {
        if (m_narrationDelay.secs > 0)
        {
            // The x87 comparisons keep the converted delay and requested distance unrounded.
            double left = AsSeconds(m_narrationDelay);
            m_narrationDelay += TIMETYPE::FromSeconds(
                -(g_pSysInterface->m_displayDelta < left ? g_pSysInterface->m_displayDelta : left));
        }
        else
        {
            m_narrating = NarrateBriefing(++m_narrationIndex);
            if (m_narrating)
            {
                m_scrollRemaining = m_lines[m_narrationIndex - 1] * 26;
                m_scrollSpeed = m_scrollRemaining / (m_duration + 0.4f);
                if (!striwcmp(m_narrationFormat, "C6-2*"))
                    m_narrationDelay = TIMETYPE(8);
                else
                    m_narrationDelay = TIMETYPE::FromSeconds(0.4f);
            }
            else
            {
                m_scrollRemaining = 234.0f;
                m_narrationIndex = 0;
            }
        }
    }

    if (m_scrollRemaining != 0.0f)
    {
        double requested = g_pSysInterface->m_displayDelta * m_scrollSpeed;
        float step = requested < m_scrollRemaining ? requested : m_scrollRemaining;
        m_scroll->ScrollToAbs(m_scrollOffset - 182.0f, true);
        m_scrollRemaining -= step;
        m_scrollOffset += step;
        if (m_scrollRemaining == 0.0f && !m_narrating)
            StopNarrating();
    }
    if (m_standalone && ++m_startupFrames == 3)
    {
        ShowBriefingMenu(true, false);
        StartNarrating();
    }
    if (m_photo)
    {
        if (m_photoActions && (g_pSysInterface->m_actions->CheckAction("PhotoCancel1", 0) ||
            g_pSysInterface->m_actions->CheckAction("PhotoCancel2", 0) ||
            g_pSysInterface->m_actions->CheckAction("Briefing", 0)))
        {
            GetSystem()->SetClearScreen(m_clearScreen);
            m_photo->Hide(true);
            g_pSysInterface->m_actions->DeActivateMap("PhotoActions");
            m_photo = 0;
            ShowBriefingMenu(true, false);
            ZGEOM* background = GetSystem()->FindGeom("Bitmaps\\Background", 0);
            if (background)
                background->Hide(false);
            m_mediaActive = false;
        }
        if (!g_pSysInterface->m_actions->CheckAction("ZW_SELECT", 0) && !m_photoActions)
        {
            g_pSysInterface->m_actions->ActivateMap("PhotoActions");
            m_photoActions = true;
        }
    }
    if (m_fadeDown)
    {
        if (g_pSysInterface->m_sound &&
            g_pSysInterface->m_time.secs <= TIMETYPE::FromSeconds(m_fadeStart + 0.5f).secs)
        {
            m_volumeScale -= g_pSysInterface->m_frameDelta * 2.0f;
            if (m_volumeScale < 0.5f)
                m_volumeScale = 0.5f;
            ApplyNarrationFade(m_volumeScale);
        }
        else
            m_fadeDown = false;
    }
    if (m_fadeUp)
    {
        if (g_pSysInterface->m_sound &&
            g_pSysInterface->m_time.secs <= TIMETYPE::FromSeconds(m_fadeStart + 0.5f).secs)
        {
            m_volumeScale += g_pSysInterface->m_frameDelta * 2.0f;
            if (m_volumeScale > 1.0f)
                m_volumeScale = 1.0f;
            ApplyNarrationFade(m_volumeScale);
        }
        else
        {
            m_fadeUp = false;
            if (g_pSysInterface->m_sound)
                ApplyNarrationFade(1.0f);
        }
    }
}

void CBriefingMenu::SetObjective(void* data)
{
    Objective* objective = static_cast<Objective*>(data);
    SetObjective(objective->index, objective->text);
}

void CBriefingMenu::SetObjective(int index, const char* text)
{
    if (index)
    {
        char name[32];
        g_pSysInterface->BeforeFormat()->SPrintF(name, "Objectives\\%d\\Text", index);
        ZCHAROBJ* label = static_cast<ZCHAROBJ*>(m_geom->FindGeom(name, 0));
        if (label)
        {
            m_hasObjectives = true;
            label->SetTextId("", text);
        }
    }
}

void CBriefingMenu::SetObjectiveCompleted(void* data)
{
    Completion* status = static_cast<Completion*>(data);
    if (status->index < 1)
        return;
    int mask = 1 << status->index;
    if (status->completed != ((mask & m_completed) >> status->index))
    {
        m_completed ^= mask;
        if (g_pSysInterface->m_frameTime.secs > m_notifyTime.secs)
        {
            m_notifyTime = g_pSysInterface->m_frameTime + TIMETYPE(1);
            unsigned int ref = ReadSceneCom("rOSD");
            ZGEOM* osd = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            osd->SendCommand(REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 954),
                "AllLevels/JustInCase/ObjectiveStatusChanged", 0);
        }
    }
    char name[32];
    g_pSysInterface->BeforeFormat()->SPrintF(name, "Objectives\\%d\\Check", status->index);
    ZCHAROBJ* check = static_cast<ZCHAROBJ*>(m_geom->FindGeom(name, 0));
    check->SetTextId("AllLevels/Symbols", status->completed ? "Complete" : "Incomplete");
}

bool CBriefingMenu::OnWindowOpen(unsigned int sender, bool opening)
{
    char* name = m_geom->CalcTotalName(true);
    CMenuWindow::OnWindowOpen(sender, opening);
    if (opening)
    {
        if (!m_standalone)
        {
            unsigned int osd = ReadSceneCom("rOSD");
            ShowMenuBlack(m_geom, osd, true, 976);
        }
        if (m_standalone)
            m_clearScreen = GetSystem()->SetClearScreen(true);
        if (!m_mediaActive)
        {
            if (!m_standalone && g_pSysInterface->m_sound)
                g_pSysInterface->m_sound->Pause(true);
            PauseScene(true);
            unsigned int control = ReadSceneCom("LevelControl");
            m_geom->SendCommand(control, REH2_REGISTER_MESSAGE("BriefingMenuOpened", 989), (void*)1);
        }

        unsigned int ref = ReadSceneCom("LevelControlCode");
        CLevelControl* level = static_cast<CLevelControl*>(ResolveReference(ref));
        int saves = 3;
        if (level)
            saves = level->RemainingSaves();
        else
            Difficulty::SetSaveLimit(saves);
        ZCHAROBJ* label = static_cast<ZCHAROBJ*>(m_geom->FindGeom("Objectives\\SavesLeft\\Text", 0));
        if (saves)
        {
            char text[256];
            g_pSysInterface->BeforeFormat()->SPrintF(text,
                g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText("AllLevels/Interface", "SavesLeft"),
                saves);
            label->SetText(text);
        }
        else
            label->SetTextId("AllLevels/Interface", "NoMoreSaves");
    }
    else
        m_mediaActive = false;
    if (m_standalone)
    {
        ZCAMERA* camera = GetSystem()->GetCamera();
        if (camera)
            camera->ActivateCam();
    }
    else
    {
        ZCONTROL* first = static_cast<ZCONTROL*>(m_geom->FindGeom("Buttons\\1", 0));
        first->Disable();
        first->Hide(true);
        ZCONTROL* third = static_cast<ZCONTROL*>(m_geom->FindGeom("Buttons\\3", 0));
        third->Disable();
        third->Hide(true);
    }
    if (!g_pSysInterface->m_useGameController)
        GetSystem()->SetShowMouse(true);
    m_scroll->Hide(false);
    ZGEOM* background = GetSystem()->FindGeom("Bitmaps\\Background", 0);
    if (background)
        background->Hide(false);
    if (g_pSysInterface->m_sound && !m_mediaActive)
    {
        m_sfxVolume = g_pSysInterface->m_sound->GetGroupVolume(SoundGroup::Effects);
        m_musicVolume = g_pSysInterface->m_sound->GetGroupVolume(SoundGroup::Music);
        m_volumeScale = 1.0f;
        m_fadeStart = AsSeconds(g_pSysInterface->m_time);
        m_fadeDown = true;
        m_fadeUp = false;
    }
    return false;
}

bool CBriefingMenu::OnWindowClose(unsigned int sender, bool closing)
{
    CMenuWindow::OnWindowClose(sender, closing);
    if (closing)
    {
        g_pSysInterface->m_actions->ResetActionMap("GeneralActions");
        g_pSysInterface->m_actions->ResetActionMap("ActionSelectionClosed");
        GetSystem()->SetClearScreen(m_clearScreen);
        if (!m_mediaActive)
        {
            if (g_pSysInterface->m_sound)
                g_pSysInterface->m_sound->Pause(false);
            REF cameraRef = ReadSceneCom("MainCamera");
            ZGEOM* camera = g_pSysInterface->m_engine->GeomRefToPtr(cameraRef);
            if (camera && camera->IsDerivedFrom(ZCAMERA::TypeID))
                static_cast<ZCAMERA*>(camera)->ActivateCam();
            unsigned int osd = ReadSceneCom("rOSD");
            bool hide = true;
            if (!m_standalone)
                SetMenuOSDHidden(m_geom, osd, hide, 1092);
            if (!m_standalone)
            {
                unsigned int screen = ReadSceneCom("rOSD");
                ShowMenuBlack(m_geom, screen, false, 1097);
            }
            m_camera->DeactivateCam();
            hide = false;
            m_geom->SendCommand(osd, REH2_REGISTER_MESSAGE("MSG_DISABLEFRAMEUPD", 1102), &hide);
            if (!g_pSysInterface->m_useGameController)
                GetSystem()->SetShowMouse(false);
            PauseScene(false);
            unsigned int level = ReadSceneCom("LevelControl");
            m_geom->SendCommand(level, REH2_REGISTER_MESSAGE("BriefingMenuOpened", 1107), 0);
            if (g_pSysInterface->m_sound)
            {
                TIMETYPE now = g_pSysInterface->m_time;
                m_fadeStart = AsSeconds(now);
                m_fadeUp = true;
                m_fadeDown = false;
                ZSoundObject* sound = REH2_RESOLVE_SOUND(m_sound);
                if (sound)
                {
                    delete sound;
                    m_sound = 0;
                }
                StopNarrating();
            }
        }

        if (m_standalone && m_advanceScene)
        {
            PauseScene(false);
            g_pSysInterface->m_engine->PopScene();
            CGlobalCom* global = g_pSysInterface->m_engine->GetGlobalCom();
            MYSTR force;
            bool select = global->GetVal("strForceWeaponSelection", (char*)force) != 0;
            if (m_skipSelection && !select)
                g_pSysInterface->m_engine->PushScene(m_nextScene);
            else
            {
                global->RemoveVal("strForceWeaponSelection", 0);
                global->SetVal("strNextScene", m_nextScene);
                PushGlobalVal("strPrevScene", g_pSysInterface->m_engine->GetSceneName());
                g_pSysInterface->m_engine->PushScene("InventoryMenu");
            }
        }
        else
            ShowBriefingMenu(false, false);
    }
    else
        Activate(EventType::FrameUpdate | RoutCase::UpdateWhenPaused);
    m_scroll->Hide(true);
    ZGEOM* background = g_pSysInterface->m_engine->m_pRoot->FindGeom("Bitmaps\\Background", 0);
    if (background)
        background->Hide(true);
    return false;
}

bool CBriefingMenu::OnKeyDown(unsigned int key)
{
    if (key == ZWK_CANCEL)
    {
        if (!m_standalone)
            ShowBriefingMenu(false, false);
        else if (!m_mediaActive)
        {
            char* previous = CComRead(g_pSysInterface->m_engine->GetGlobalCom(), "strPrevScene");
            if (previous && !stristr(previous, "MainMenu"))
            {
                g_pSysInterface->m_engine->PopScene();
                char* scene = PopGlobalVal("strPrevScene");
                g_pSysInterface->m_engine->PushScene(scene);
                return false;
            }
            return true;
        }
    }
    return CMenuWindow::OnKeyDown(key);
}

void CBriefingMenu::ShowConfirmationDialog()
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->Pause(true);
    GetSystem()->AddSubscriber(ZWM_COMMAND, _evdata(unsigned(CancelQuit)), m_geom, 10.0f, true);
    GetSystem()->AddSubscriber(ZWM_COMMAND, _evdata(unsigned(ConfirmQuit)), m_geom, 10.0f, true);
    GetSystem()->PushWindow(m_confirmation);
    Deactivate(EventType::FrameUpdate, false);
}

void CBriefingMenu::HideConfirmationDialog()
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->Pause(false);
    GetSystem()->RemoveSubscriber(ZWM_COMMAND, _evdata(unsigned(CancelQuit)), m_geom);
    GetSystem()->RemoveSubscriber(ZWM_COMMAND, _evdata(unsigned(ConfirmQuit)), m_geom);
    GetSystem()->PopWindow();
    Activate(EventType::FrameUpdate);
}

bool CBriefingMenu::Save(ZSaveGame* save)
{
    if (!CMenuWindow::Save(save))
        return false;
    *save << m_show << m_narrating << m_hasObjectives;
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_scroll);
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_camera);
    *save << m_sound;
    *save << m_duration;
    *save << m_scrollSpeed;
    *save << m_scrollRemaining;
    *save << m_scrollOffset;
    *save << m_narrationIndex;
    *save << m_startupFrames;
    *save << m_narrationDelay;
    *save << m_sfxVolume;
    *save << m_musicVolume;
    *save << m_volumeScale;
    *save << m_fadeStart;
    *save << m_fadeDown;
    *save << m_fadeUp;
    *save << m_buttonsAligned;
    save->Add(m_buttonPositions, sizeof(m_buttonPositions));
    *save << g_pSysInterface->m_engine->GeomPtrToRef(m_photo);
    save->Add(m_media, sizeof(m_media));
    save->Add(m_folder, sizeof(m_folder));
    save->Add(m_narrationFormat, sizeof(m_narrationFormat));
    save->Add(m_nextScene, sizeof(m_nextScene));
    save->Add(m_lines, sizeof(m_lines));
    save->Add(m_refs, sizeof(m_refs));
    *save << m_clearScreen;
    *save << m_confirmation;
    *save << m_completed;
    *save << m_notifyTime;
    return true;
}

bool CBriefingMenu::Load(ZLoadGame* load)
{
    if (!CMenuWindow::Load(load))
        return false;
    ReadInputs(*GetInput());
    *load >> m_show >> m_narrating >> m_hasObjectives;
    unsigned int ref;
    *load >> ref;
    m_scroll = static_cast<ZScrollArea*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> ref;
    m_camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    *load >> m_sound;
    *load >> m_duration;
    *load >> m_scrollSpeed;
    *load >> m_scrollRemaining;
    *load >> m_scrollOffset;
    *load >> m_narrationIndex;
    *load >> m_startupFrames;
    *load >> m_narrationDelay;
    *load >> m_sfxVolume;
    *load >> m_musicVolume;
    *load >> m_volumeScale;
    *load >> m_fadeStart;
    *load >> m_fadeDown;
    *load >> m_fadeUp;
    *load >> m_buttonsAligned;
    load->Get(m_buttonPositions, sizeof(m_buttonPositions));
    *load >> ref;
    m_photo = static_cast<ZGEOM*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
    load->Get(m_media, sizeof(m_media));
    load->Get(m_folder, sizeof(m_folder));
    load->Get(m_narrationFormat, sizeof(m_narrationFormat));
    load->Get(m_nextScene, sizeof(m_nextScene));
    load->Get(m_lines, sizeof(m_lines));
    load->Get(m_refs, sizeof(m_refs));
    *load >> m_clearScreen;
    *load >> m_confirmation;
    *load >> m_completed;
    *load >> m_notifyTime;
    return true;
}

void CBriefingMenu::PauseScene(bool pause)
{
    if (!m_standalone)
        g_pSysInterface->m_engine->PauseScene(pause);
}

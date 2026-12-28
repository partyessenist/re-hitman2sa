#ifndef REH2_OPTIONS_MENU_H
#define REH2_OPTIONS_MENU_H

#include "hitman2/gui/MainMenu.h"

class ZScrollArea;
class ZLINEOBJ;
class ZWINOBJ;

#pragma pack(push, 1)
class COptionsMenu : public CMenuWindow
{
public:
    enum { Back = 0, Graphics = 1, Sound = 2, Controls = 3 };

    virtual void Init(ZWINDOW* window, DBREAD& input);
    void ReadInput(DBREAD& input);
    virtual void Load2();
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnCommand(unsigned int command);

    unsigned int m_graphics;
    unsigned int m_sound;
    unsigned int m_controls;
};

class CGraphicsMenu : public CMenuWindow
{
public:
    // Reconstructed from the GraphicsMenu controls and slider dispatch.
    enum
    {
        Back = 0,
        TextureResolution = 1,
        TextureFilter = 2,
        DrawDistance = 3,
        LevelOfDetail = 4,
        ShadowDetail = 5,
        Weather = 6,
        AntiAliasing = 7,
        DXT = 8,
        Subtitles = 9,
        Blood = 10,
        EMBM = 11,
        Gamma = 12,
        ControlCount = 13,
        MoreOptions = 100
    };

    void ReadInput(DBREAD& input);
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load2();
    virtual bool OnSliderChange(unsigned int id, unsigned int value);
    void UpdateSliders(bool initial);
    virtual bool OnKeyDown(unsigned int key);
    void RestoreValues();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);

    unsigned int m_initialMask;
    int m_initialValues[ControlCount];
    unsigned int m_adjustSelector;
    unsigned int m_moreOptions;
    unsigned int m_background;
};

class CSoundMenu : public CMenuWindow
{
public:
    // Only the Windows main menu packs sliders 4 through 6.
    enum
    {
        Back = 0, Music = 1, Speech = 2, Effects = 3,
        Renderer = 4, UseEAX = 5, NumVoices = 6, ControlCount = 7
    };

    void ReadInput(DBREAD& input);
    virtual void Init(ZWINDOW* window, DBREAD& input);
    void RestoreValues();
    virtual bool OnSliderChange(unsigned int id, unsigned int value);
    virtual void FrameUpdate();
    virtual bool OnKeyDown(unsigned int key);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    void UpdateSliders(bool initial);
    void PlaySound(int wave, int channel);
    void UpdateEaxLogo(ZWINOBJ* object);
    virtual void Load2();
    virtual bool OnCommand(unsigned int command);

    unsigned int m_initialMask;
    int m_initialValues[ControlCount];
    int m_device;
    int m_buffers;
    int m_eax;
    unsigned int m_eaxLogo;
    float m_alpha;
    float m_target;
    int m_reload;
    int m_okay;
    SREF m_sound;
    TIMETYPE m_time;
    bool m_notifySliders;
};

class CCreditsMenu : public CMenuWindow
{
public:
    void ReadInput(DBREAD& input);
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load2();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual void FrameUpdate();

    int m_height;
    TIMETYPE m_time;
    bool m_loaded;
    int m_frames;
    ZScrollArea* m_scroll;
};

class CEndCredits : public CMenuWindow
{
public:
    void ReadInput(DBREAD& input);
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load2();
    virtual int Command(unsigned short message, void* data);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual void FrameUpdate();

    unsigned short m_startScrolling;
    TIMETYPE m_time;
    ZScrollArea* m_scroll;
    ZLINEOBJ* m_text;
};

class CControlsMenu : public CMenuWindow
{
public:
    // Reconstructed from the ControlsMenu focus links and slider ranges.
    enum
    {
        Back = 0,
        KeyboardSetup = 1,
        MouseSensitivity = 2,
        InvertMouse = 3,
        VibrationMode = 4,
        TurnSensitivity = 6,
        ControlCount = 7
    };
    enum { TurnStepOffset = 5 };

    void ReadInput(DBREAD& input);
    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load2();
    void RestoreValues();
    virtual bool OnCommand(unsigned int command);
    virtual bool OnSliderChange(unsigned int id, unsigned int value);
    virtual bool OnKeyDown(unsigned int key);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    void UpdateSliders(bool initial);

    bool m_initializing;
    unsigned int m_initialMask;
    int m_initialValues[ControlCount];
    unsigned int m_buttonViewer;
};

class CAdjustScreenMenu : public CMenuWindow
{
public:
    virtual void Init2();
};

class CDiskErrorDialog : public CMenuWindow
{
public:
    virtual bool OnCommand(unsigned int command);
    virtual void Init2();
    virtual bool OnKeyDown(unsigned int key);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
};

#pragma pack(pop)

#endif

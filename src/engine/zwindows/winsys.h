#ifndef REH2_WINSYS_H
#define REH2_WINSYS_H

#include "engine/zwindows/winevents.h"
#include "engine/zstdlib/reftab.h"

// Six window actions follow the 256 physical keys. The ordinal names
// are inferred from the two columns of ZW_* bindings.
enum ZWM_KEY
{
    ZWK_FIRST = 256,
    ZWK_DOWN = ZWK_FIRST,
    ZWK_UP,
    ZWK_LEFT,
    ZWK_RIGHT,
    ZWK_SELECT,
    ZWK_CANCEL,
    ZWK_COUNT
};

class CConsoleCommandVar;
class ZCAMERA;
class ZWINDOW;
class ZWinGfxHandler;

#pragma pack(push, 1)
class ZWINDOWS : public ZWINGROUP
{
public:
    enum { TypeID = 0x100030 };

    ZWINDOWS(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);

    virtual ~ZWINDOWS();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void ClassInit();
    virtual void ClassFrameUpdate();
    virtual ZGEOM* Duplicate(ZGROUP*, DBLK*, char*, char*, bool);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    void LoadInit();

    // VC6 puts the two Notify overloads together, in reverse order.
    // Return types remain provisional where the call sites discard the result.
    virtual void KeyBoardCheck();
    virtual bool Notify(ZWMEVENT*, ZWINGROUP*);
    virtual bool NotifySubscribers(ZWMEVENT*);
    virtual void CheckCommands();
    virtual void SetFocusedControl(ZWINGROUP*);
    virtual ZWINGROUP* GetFocusedControl() const { return m_focused; }
    virtual void ReleaseFocusedControl(ZWINGROUP*, bool);
    virtual void PushWindow(ZWINDOW*);
    virtual void PushWindow(REF);
    virtual void PopWindow();
    virtual REF SetMousePos(float*);
    virtual void GetMousePos(float (&)[2]);
    virtual void SetShowMouse(bool);
    virtual REF UpdateMouse();
    virtual void SetMouseSpeed(float);
    virtual void SetMousePosition(float*);
    virtual REF GetMouseGeom() const { return m_mouseRef; }
    virtual int GetKey(unsigned char) const;
    virtual void EnableActionMap();
    virtual void DisableActionMap();
    virtual void AddCamera(ZCAMERA*);
    virtual void RemoveCamera(ZCAMERA*);
    virtual void SetUseZBuffer(bool);
    virtual bool SetClearScreen(bool);
    virtual void SetBackColor(int, int, int);
    virtual void SetBackColor(int);
    virtual void SetGfxHandler(ZWinGfxHandler*);
    virtual ZWinGfxHandler* GetGfxHandler() const;
    virtual bool Notify(ZWM_MESSAGE, _evdata, _evdata, ZWINGROUP*);
    virtual void AddSubscriber(unsigned int, _evdata, ZWINGROUP*, float, bool);
    virtual void RemoveSubscriber(unsigned int, _evdata, ZWINGROUP*);

    ZCAMERA* GetCamera() { return m_camera; }

    CConsoleCommandVar* m_show2d;
    ZWINGROUP* m_focused;
    ZCAMERA* m_camera;
    REF m_mouseRef;
    float m_pos[2];
    float m_lastInput[2];
    float m_delta[2];
    float m_lastPos[2];
    float m_mouseSpeed;
    float m_widthScale;
    LINKSORTREFTAB m_subscribers;
    LINKREFTAB m_windows;
    REFTAB32 m_unknown_00ec;
    REF m_hover;
    REF m_pressed;
    LINKSORTREFTAB m_cameras;
    REF m_hitRef;
    float m_cameraCommand;
    ZWinGfxHandler* m_handler;
    float m_repeat[ZWK_COUNT];
    bool m_wasDown;
    bool m_unknown_05f1;
    bool m_actionsEnabled;
    bool m_mouseVisible;
    bool m_useZBuffer;
    bool m_clearScreen;
    bool m_windowChanged;
};
#pragma pack(pop)

#endif

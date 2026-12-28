#ifndef REH2_ZCONTROL_H
#define REH2_ZCONTROL_H

#include "engine/ref.h"
#include "engine/zwindows/interface.h"
#include "engine/zwindows/controlstate.h"

// Provisional direction names derived from the four arrow bindings.
enum EFocusMove
{
    FOCUS_ANY = 0,
    FOCUS_LEFT,
    FOCUS_RIGHT,
    FOCUS_UP,
    FOCUS_DOWN
};

class ZCONTROL : public ZWINGROUP
{
public:
    // Provisional constant name for the registered geometry type.
    enum { TypeID = 0x80100032 };

    ZCONTROL(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Hide(bool);
    virtual void HideRecursive(bool);
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual ZGEOM* Duplicate(ZGROUP*, DBLK*, char*, char*, bool);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual bool WndMessage(ZWMEVENT*);

    virtual void Enable();
    virtual void Disable();
    virtual bool NotifyControl() { return m_notify; }
    virtual void SetNotifyControl(bool enabled) { m_notify = enabled; }
    virtual void SetOwner(REF owner) { m_owner = owner; }
    virtual void SetState(unsigned int);
    virtual void UpdateStateGraphics(unsigned int);
    virtual void MouseLeave();
    virtual void MouseEnter(bool);
    virtual void Push(bool);
    virtual void Release();
    virtual void Click();
    virtual void SetControlId(int);
    virtual int GetControlId();
    virtual void GrabFocus();
    virtual ZCONTROL* GetNextFocus(EFocusMove);
    virtual void SetNextFocus(ZCONTROL*, EFocusMove);
    virtual bool OnCommand(unsigned int);
    virtual bool OnMouseMove(float*);
    virtual bool OnKeyUp(unsigned int);
    virtual bool OnKeyDown(unsigned int);
    virtual bool OnKeyPress(unsigned int);
    virtual bool OnKeyRepeat(unsigned int);
    virtual bool OnFocusReceived(unsigned int);
    virtual bool OnFocusLost(unsigned int);
    virtual bool OnClick(float*, unsigned int);
    virtual bool OnSliderChange(unsigned int, unsigned int);
    virtual bool OnScrollbarChange(unsigned int, float);
    virtual bool OnFocusChanged(unsigned int, unsigned int);
    virtual bool OnStateChanged(REF, unsigned int);

    void HideNonStateObject(unsigned int state, ZBaseGeom* geom);

    REF m_owner;
    unsigned int m_unknown_0064;
    int m_id;
    unsigned int m_flags;
    unsigned int m_state;
    unsigned int m_graphics;
    REF m_focus[4];
    bool m_notify;
    unsigned char m_unknown_0089[2];
    bool m_colorText;
    ControlColors m_colors; // +0x8c
};

#pragma pack(push, 1)
class ZScrollbar : public ZCONTROL
{
public:
    ZScrollbar(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CopyDataBlock(DBLK*);
    virtual void ClassInit2();
    virtual ZGEOM* Duplicate(ZGROUP*, DBLK*, char*, char*, bool);
    virtual ZGEOM* DuplicateToResource(ZGROUP*, unsigned int, DBLK*, char*, bool);
    virtual bool OnMouseMove(float*);
    virtual bool OnStateChanged(REF, unsigned int);

    virtual void Update();
    virtual void UpdateBarPos(float);
    virtual void SetBarSize(int);
    virtual void SetMoveAxis(int);
    virtual int GetMoveAxis() { return m_axis; }
    virtual void SetSliderButton(REF);
    virtual void SetPosition(float);
    virtual float GetPosition();

    void CopySettingsTo(ZScrollbar* copy) const;

    int m_axis;
    unsigned int m_unknown_00a8;
    unsigned int m_unknown_00ac;
    REF m_slider;
    float m_lastMouse[2];
    float m_position;
    int m_size;
    int m_offset;
    bool m_dragging;
};
#pragma pack(pop)

#endif

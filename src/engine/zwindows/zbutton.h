#ifndef REH2_ZBUTTON_H
#define REH2_ZBUTTON_H

#include "engine/ref.h"
#include "engine/zwindows/zcontrol.h"

// Enumerator names are provisional.
enum _ButtonTypes
{
    BUTTON_NORMAL = 0,
    BUTTON_CHECK = 1
};

class ZBUTTON : public ZCONTROL
{
public:
    enum { TypeID = 0x100033 };

    ZBUTTON(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual void Push(bool);
    virtual bool OnKeyUp(unsigned int);
    virtual void Release();
    virtual bool OnMouseMove(float*);
    virtual void MouseLeave();
    virtual void MouseEnter(bool);
    virtual void Click();

    virtual void CheckButton(bool);
    virtual void SetButtonType(_ButtonTypes);
    virtual bool IsChecked();
    virtual void SetClickSound(SREF ref) { m_clickSound = ref; }
    virtual void SetFocusSound(SREF ref) { m_focusSound = ref; }
    virtual void PlaySound(SREF);

    unsigned int m_buttonType;
    unsigned int m_unknown_00a8;
    SREF m_focusSound;
    SREF m_clickSound;
};

#endif

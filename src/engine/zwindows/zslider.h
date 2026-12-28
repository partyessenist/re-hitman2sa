#ifndef REH2_ZSLIDER_H
#define REH2_ZSLIDER_H

#include "engine/zwindows/zcontrol.h"
#include "engine/zstdlib/reftab.h"

#pragma pack(push, 1)
class ZSlider : public ZCONTROL
{
public:
    enum { TypeID = 0x100034 };

    ZSlider(ZGEOMCLASSINFO*, const char*, ZBaseGeom*);
    virtual ~ZSlider();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void CopyDataBlock(DBLK*);
    virtual void CopyData(const ZGEOM*);
    virtual void ClassInit();
    virtual bool OnStateChanged(REF, unsigned int);
    virtual bool OnMouseMove(float*);
    virtual bool OnKeyPress(unsigned int);
    virtual void SetState(unsigned int);

    // PS2 uses int here, giving this overload its own slot after ZCONTROL.
    virtual ZGEOM* Duplicate(ZGROUP*, DBLK*, char*, char*, int);
    virtual void SetRange(int minimum, int maximum)
    {
        m_min = minimum;
        m_max = maximum;
        SetSteps(maximum - minimum + 1);
        Update(false);
    }
    virtual void SetSteps(int);
    virtual int GetValue();
    virtual bool SetValue(int, bool);
    virtual void UpdateSlidePos(float);
    virtual void Update(bool);
    virtual void SetExtraText(const char*);
    void NotifyChange();

    int m_min;
    int m_max;
    int m_steps;
    float m_step;
    float m_position;
    float m_length;
    int m_offset;
    REF m_button;
    REF m_track;
    REFTAB m_labels;
    float m_mouseX;
    bool m_dragging;
};
#pragma pack(pop)

#endif

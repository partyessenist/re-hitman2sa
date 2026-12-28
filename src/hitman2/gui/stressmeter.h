#ifndef REH2_STRESSMETER_H
#define REH2_STRESSMETER_H

#include "engine/zwindows/winevents.h"
#include "hitman2/gui/displayframe.h"

#pragma pack(push, 1)
class CStressMeter : public CWinEvent<ZWINGROUP>
{
public:
    CStressMeter();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void Show(bool);
    virtual void UpdateSound();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void SetModified(bool);

    void SetPtrs(REF, REF, REF, REF);
    void ReadInput(DBREAD&);
    void InitLocations();
    void UpdateBar();

    unsigned short m_setValue;
    unsigned short m_hitmanDead;
    unsigned int m_unknown_0076[2];
    ZWINPIC* m_icon;
    ZWINPIC* m_bar;
    DisplayFrame m_frame;
    int m_unknown_008e;
    int m_stress;
    int m_unknown_0096;
    int m_unknown_009a;
    float m_width;
    float m_height;
    float m_framePos[3];
    float m_iconPos[3];
    float m_barPos[3];
    float m_right;
    float m_progress;
    float m_rate;
    float m_target;
    bool m_rising;
    bool m_dead;
    bool m_visible;
    bool m_showBar;
    int m_short;
    int m_long;
    int m_phase;
    bool m_sound;
    float m_interval;
    TIMETYPE m_last;
};
#pragma pack(pop)

#endif

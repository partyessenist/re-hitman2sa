#ifndef REH2_ZMATPOSANIM_H
#define REH2_ZMATPOSANIM_H

#include "engine/geomsbase/baseevent.h"
#include "engine/zstdlib/zrunmatposanim.h"

#pragma pack(push, 1)
class ZMatPosAnim : public CBaseEvent<ZGEOM>
{
public:
    static unsigned short s_msgFrameStart;
    static unsigned short s_msgFrameEnd;
    static unsigned short s_msgGetFrameNr;
    static unsigned short s_msgStopAnim;
    static unsigned short s_msgForceStopAnim;
    static unsigned short s_msgRunOffScreen;
    static unsigned short s_msgContinueAnim;

    ZMatPosAnim();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void SetRotMat(float*);
    void RunOffscreen(bool);
    void RegisterMessages();

    ZRunMatPosAnim m_anim;
    unsigned short m_start;
    V3 m_pos;
    M33 m_matrix;
    bool m_delete;
    bool m_inactive;
    bool m_deleteParent;
    bool m_offscreen;
    M33 m_rotation;
    TIMETYPE m_stopped;
    float m_delay;
    float m_maxKeyDistOnCam;
};
#pragma pack(pop)

#endif

#ifndef REH2_CAMERACONTROL_H
#define REH2_CAMERACONTROL_H

#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/baseevent.h"

#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/reftab.h"

class ZSortCameraList;

void __fastcall MouseConVect1(float* direction, float* previous, float* current, float x, float y);

struct SCamWithPrio
{
    unsigned int ref;
    float priority;
};

#pragma pack(push, 1)
class CSORTCAMERALINK
{
public:
    CSORTCAMERALINK(ZSortCameraList* list, unsigned int ref);
    CSORTCAMERALINK(ZSortCameraList* list, unsigned int ref, float priority);
    ~CSORTCAMERALINK();
    void RemoveLink();
    void AddLinkAfter(CSORTCAMERALINK* link);
    void Sort();
    void SetQuality(float value);

    unsigned int m_ref;
    float m_priority;
    CSORTCAMERALINK* m_prev;
    CSORTCAMERALINK* m_next;
    ZSortCameraList* m_owner;
    bool m_fixed;
};

class ZSortCameraList : public CBaseEvent<ZLIST>
{
public:
    virtual void Init(ZLIST* list, DBREAD& input);
    virtual void Init2();
    virtual void End();
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void FrameUpdate();
    virtual int Command(unsigned short message, void* data);

    void ReadInput(ZLIST* list, DBREAD& input);
    void FreeCameraList();
    void SortAll();
    float RequestQuality(unsigned int ref);
    CSORTCAMERALINK* FindCamera(unsigned int ref);
    CSORTCAMERALINK* AddCamera(unsigned int ref);
    CSORTCAMERALINK* AddCamera(SCamWithPrio* camera);
    void RemoveCamera(unsigned int ref);

    CSORTCAMERALINK* m_first;
    CSORTCAMERALINK* m_last;
    CSORTCAMERALINK* m_current;
    unsigned short m_add;
    unsigned short m_remove;
    unsigned short m_requestQuality;
    unsigned short m_requestList;
    unsigned short m_sendList;
    unsigned short m_cameraPosition;
    unsigned short m_addWithPrio;
};

class CMAINCAMERACONTROL : public CBaseEvent<ZCAMERA>
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual void Init2();
    virtual int Command(unsigned short message, void* data);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void Load2();
    virtual void FrameUpdate();
    virtual void End();
    virtual void SetCrossHairMode(int, float*);
    virtual unsigned int GetOldCam();
    virtual ZCAMERA* GetCamera();
    virtual void SetBaseViewport(const float*);
    virtual void GetBaseViewport(float*) const;

    void RegisterMessages();
    bool FreeCam();
    void UpdateMainCamera();
    void RequestCameraList();
    void SetDefaultFog();

    unsigned int m_follow;
    bool m_toggleGates;
    bool m_flag;
    float m_baseViewport[4];
    float m_drawDistance;
    unsigned short m_activate;
    unsigned short m_deactivate;
    unsigned short m_crossHair;
    bool m_freeCam;
    int m_crossHairMode; // Saved by FreeCam. SetCrossHairMode only sends a message.
    unsigned int m_crossHairRef;
    unsigned short m_setFollow;
    unsigned int m_oldCam;
    unsigned int m_listRef;
    unsigned short m_cameraUpdate;
    unsigned short m_cameraPosition;
    unsigned short m_requestList;
    unsigned short m_sendList;
    ZSortCameraList* m_sort;
    unsigned short m_updateCrossHair;
    unsigned short m_planeStart;
    unsigned short m_planeEnd;
    unsigned short m_getFollow;
    unsigned short m_addForce;
    unsigned short m_removeForce;
    unsigned short m_reset;
    unsigned short m_config;
    REFTAB32 m_cameras;
    unsigned int m_unknown_016d;
    int m_unknown_0171;
    unsigned short m_outOfCutSeq;
    unsigned int m_leftCutSeqRef;
    int m_backColor;
    unsigned int m_unknown_017f;
};
#pragma pack(pop)

#endif

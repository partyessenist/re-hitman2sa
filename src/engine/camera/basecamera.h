#ifndef REH2_BASE_CAMERA_H
#define REH2_BASE_CAMERA_H

#include "engine/geomsbase/zcamera.h"
#include "engine/geomsbase/baseevent.h"

class CMAINCAMERACONTROL;

#pragma pack(push, 1)
class ZBaseCamera : public CBaseEvent<ZCAMERA>
{
public:
    virtual void Init(ZCAMERA* camera, DBREAD& input);
    virtual int Command(unsigned short message, void* data);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual void RegisterMessages();
    virtual float GetQuality();
    virtual void ActivateCamera(CMAINCAMERACONTROL* control);
    virtual void DeactivateCamera();
    virtual void EnableCamera(bool enable);
    virtual void ResetCamToBestPos();

    unsigned short m_request;
    unsigned short m_send;
    unsigned short m_activate;
    unsigned short m_deactivate;
    unsigned short m_enable;
    unsigned short m_disable;
    unsigned short m_add;
    unsigned short m_remove;
    unsigned short m_reset;
    bool m_active;
    bool m_enabled;
};
#pragma pack(pop)

#endif

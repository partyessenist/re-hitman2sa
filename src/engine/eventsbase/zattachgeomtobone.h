#ifndef REH2_ZATTACHGEOMTOBONE_H
#define REH2_ZATTACHGEOMTOBONE_H

#include "engine/geomsbase/baseevent.h"

class ZLNKOBJ;

#pragma pack(push, 1)
class ZAttachGeomToBone : public CBaseEvent<ZGEOM>
{
public:
    virtual void Init(ZGEOM*, DBREAD&);
    virtual void FrameUpdate();
    virtual int Command(unsigned short, void*);
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Attach();
    virtual void Detach();

    unsigned short m_attach;
    unsigned short m_detach;
    unsigned int m_object;
    unsigned int m_bone;
    unsigned int m_ownerDraw;
    bool m_attached;
    ZLNKOBJ* m_link;

private:
    void AttachObject();
};
#pragma pack(pop)

#endif

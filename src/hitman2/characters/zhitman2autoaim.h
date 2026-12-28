#ifndef REH2_ZHITMAN2AUTOAIM_H
#define REH2_ZHITMAN2AUTOAIM_H

#include "engine/zstdlib/ztreftab.h"

class ZBaseGeom;
class ZCAMERA;
class ZGEOM;
class ZHITMAN2;
class ZLoadGame;
class ZRender;
class ZSaveGame;

class ZHitman2AutoAim
{
public:
    ZHitman2AutoAim(ZHITMAN2*);
    void Init();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    void Update();
    void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    bool GetScreenCoord(ZGEOM*, float*);
    bool IsCoordInBounds(float*);
    void CheckSetAsTarget(ZBaseGeom*, float*);
    bool GetAimCoord(float*);
    ZBaseGeom* GetAimTarget();
    bool IsAimTargetActive();
    void AddNotTarget(unsigned int);

private:
    ZHITMAN2* m_owner;
    ZGEOM* m_actorList;
    ZCAMERA* m_camera;
    ZBaseGeom* m_target;
    float m_coord[3];
    ZStackArray<8, ZBaseGeom*> m_excluded;
};

#endif

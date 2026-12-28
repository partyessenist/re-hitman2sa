#ifndef REH2_RENDER_WINTEL_DLL_H
#define REH2_RENDER_WINTEL_DLL_H

#include "engine/drawing/renderbasedll.h"

// Retail OpenGL and Direct3D share this Windows module base. Both
// the class name and original Windows header name remain provisional.
#pragma pack(push, 1)
class ZRenderD3DBase : public ZRenderBaseDll
{
public:
    ZRenderD3DBase();
    virtual void CrashFree();
    virtual void InitCollision();
};
#pragma pack(pop)

#endif

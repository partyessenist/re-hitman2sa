#ifndef REH2_ZPRIMCONTROLD3D_H
#define REH2_ZPRIMCONTROLD3D_H

#include "engine/drawing/_wintel/zprimcontrolwintel.h"

// The Windows class name follows ZPrimControlPS2. The exact leaf
// spelling and the filename remain provisional.
#pragma pack(push, 1)
class ZPrimControlD3D : public ZPrimControlWintel
{
public:
    ZPrimControlD3D(bool value);
    virtual ~ZPrimControlD3D();
};
#pragma pack(pop)

#endif

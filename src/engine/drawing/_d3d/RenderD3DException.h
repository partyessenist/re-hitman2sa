#ifndef RENDER_D3D_EXCEPTION_H
#define RENDER_D3D_EXCEPTION_H

#include "engine/zstdlib/zexception.h"

class ZExceptionRender : public ZException
{
public:
    ZExceptionRender(char* category, char* message) : ZException(category, message) {}
};

#endif

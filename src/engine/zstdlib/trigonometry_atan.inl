#include "trigonometry.h"
#include <math.h>

// The EXE emits a copy in both vehicle and math code. The DLL has
// only the math unit and places the wrapper before mreset.
#ifndef REH2_RENDER_D3D
inline
#endif
float __stdcall RenderAtan(float value)
{
    return (float)atan(value);
}

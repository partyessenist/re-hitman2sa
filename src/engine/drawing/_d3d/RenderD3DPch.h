#ifndef REH2_RENDER_D3D_PCH_H
#define REH2_RENDER_D3D_PCH_H

#include <windows.h>
#include <d3d8.h>
#include <d3dx8math.h>
#include <new>

#include "engine/system/module_delete.h"
#ifdef REH2_RENDER_MODULE_ALLOCATION
#include "engine/system/module_operators.h"
#endif
#include "engine/zstdlib/zbitmap.h"
#include "RenderD3DException.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/renderbase.h"
#include "engine/drawing/zprimcontrolbase.h"

#include "engine/system/sysfile.h"
#include "RenderD3DGeometryCache.h"

#endif

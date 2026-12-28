#ifndef REH2_TARGET_H
#define REH2_TARGET_H

// RenderD3D and separately compiled engine modules import EXE definitions.
#if defined(REH2_RENDER_D3D) || defined(REH2_GAME_IMPORT_VIEW)
#define REH2_GAME_IMPORT __declspec(dllimport)
#else
#define REH2_GAME_IMPORT
#endif

#endif

#ifndef REH2_WINDOW_FACES_INLINE_H
#define REH2_WINDOW_FACES_INLINE_H

#include "engine/zwindows/interface.h"
#include "engine/zwindows/zwindowspack.h"

static inline void BuildWindowFaces(ZWINOBJ* window, STextureRef* textures)
{
    window->m_arrayCount = CreateWinFaces(textures, window->m_sprites, window->m_handles,
        window->m_arrays, window->m_spriteCount, window->m_drawMode, window);
    window->RecalcMaxMin();
    window->m_positionChanged = true;
}

#endif

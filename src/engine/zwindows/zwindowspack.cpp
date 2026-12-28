#include "engine/zwindows/zwindowspack.h"
#include "engine/zwindows/interface.h"
#include "engine/system/sysinterface.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/drawing/spritearray.h"
#include <stdlib.h>

void __fastcall memswap(void* first, void* second, unsigned int size)
{
    unsigned int* a = (unsigned int*)first;
    unsigned int* b = (unsigned int*)second;
    for (unsigned int i = 0; i < size / 4; ++i, ++a, ++b)
    {
        *a ^= *b;
        *b ^= *a;
        *a ^= *b;
    }
    unsigned char* left = (unsigned char*)a;
    unsigned char* right = (unsigned char*)b;
    for (i = 0; i < size % 4; ++i, ++left, ++right)
    {
        *left ^= *right;
        *right ^= *left;
        *left ^= *right;
    }
}

int __cdecl SimpleUInt32Compare(const void* a, const void* b)
{
    return *(const unsigned int*)a - *(const unsigned int*)b;
}

unsigned int __fastcall CreateWinFaces(STextureRef* textures, SSpriteArrayElementUV* sprites,
    unsigned int*& handles, SSpriteArray*& arrays, unsigned int count, unsigned int mode, ZWINOBJ* window)
{
    if (!count)
        return 0;
    qsort(textures, count, sizeof(STextureRef), SimpleUInt32Compare);
    for (unsigned int i = 0; i < count; ++i)
    {
        unsigned int index = textures[i].index;
        // Follow earlier swaps to find where the requested sprite now lives.
        while (index < i)
            index = textures[index].index;
        if (index != i)
            memswap(&sprites[index], &sprites[i], sizeof(SSpriteArrayElementUV));
    }

    unsigned int groups = 0;
    unsigned int previous = 0;
    for (i = 0; i < count; ++i)
    {
        if (previous != textures[i].texture)
        {
            ++groups;
            previous = textures[i].texture;
        }
    }
    if (!groups)
        return 0;
    if (!handles)
    {
        handles = g_pSysInterface->m_renderer->m_frame->AllocPrimList(groups);
        arrays = g_pSysInterface->m_renderer->m_frame->AllocSpriteArrays(groups);
    }

    unsigned int group = 0, length = 0;
    previous = 0;
    for (i = 0; i <= count; ++i)
    {
        if (i == count || previous != textures[i].texture)
        {
            if (i < count)
            {
                if (window)
                    handles[group] = window->CreateSpriteArray(textures[i].texture, mode, SPRITETYPE_ARRAY_UV);
                else
                    handles[group] = g_pSysInterface->m_renderer->m_frame->CreateSpriteArray(textures[i].texture, mode, SPRITETYPE_ARRAY_UV);
                previous = textures[i].texture;
                arrays[group].pSpritesUV = &sprites[i];
            }
            if (length > 0)
                arrays[group - 1].lNumSprites = length;
            ++group;
            length = 0;
        }
        if (i != count)
            ++length;
    }
    return groups;
}

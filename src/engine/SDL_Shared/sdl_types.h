#ifndef REH2_SDL_TYPES_H
#define REH2_SDL_TYPES_H

#include "engine/zstl/string"

// SLUS sdl_types.cpp. An all-whitespace string is returned intact.
inline istring trim(istring& text)
{
    if (text.size())
    {
        unsigned int first = text.find_first_not_of(" \t", 0, 2);
        unsigned int last = text.find_last_not_of(" \t", -1, 2);
        if (first != -1)
            return istring(text, first, last - first + 1);
    }
    return text;
}

inline istring trimEnd(istring& text)
{
    if (text.size())
    {
        unsigned int last = text.find_last_not_of(" \t", -1, 2);
        if (last != -1)
            return istring(text, 0, last + 1);
    }
    return text;
}

#endif

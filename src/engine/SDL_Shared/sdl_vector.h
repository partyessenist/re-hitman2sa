#ifndef REH2_SDL_VECTOR_H
#define REH2_SDL_VECTOR_H

#include "engine/zstl/vector"

namespace SDL
{
    template<class T> class Vector : public zstd::vector<T> {};
}

#endif

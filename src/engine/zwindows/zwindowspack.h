#ifndef REH2_ZWINDOWSPACK_H
#define REH2_ZWINDOWSPACK_H

class ZWINOBJ;
struct SSpriteArray;
struct SSpriteArrayElementUV;

struct STextureRef
{
    unsigned int texture;
    unsigned int index;
};

int __cdecl SimpleUInt32Compare(const void*, const void*);
unsigned int __fastcall CreateWinFaces(STextureRef* textures, SSpriteArrayElementUV* sprites,
    unsigned int*& handles, SSpriteArray*& arrays, unsigned int count, unsigned int mode, ZWINOBJ* window);

#endif

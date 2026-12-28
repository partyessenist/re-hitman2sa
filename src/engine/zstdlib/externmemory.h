#ifndef REH2_EXTERNMEMORY_H
#define REH2_EXTERNMEMORY_H

#ifdef __cplusplus
extern "C" {
#endif

void* __cdecl GlacierMalloc(unsigned size);
void* __cdecl GlacierRealloc(void* pMemory, unsigned lNewSize);
void __cdecl GlacierFree(void* ptr);

#ifdef __cplusplus
}
#endif

#endif

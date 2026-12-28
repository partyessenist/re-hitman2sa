#ifndef REH2_Z_LOAD_GAME_H
#define REH2_Z_LOAD_GAME_H

#include "engine/target.h"
#include "engine/timetype.h"
#include "engine/zstdlib/reftab.h"

class LINKSORTTIMEPRIOREFTAB;
class ZGEOM;
#if defined(REH2_SAVEGAME_EXPORTS)
class ZGROUP;
class ZSTDOBJ;
#endif

struct SLoadBuffer
{
    unsigned int m_lBufferNr;
    char* m_pData;
    unsigned int m_lDataSize;
    unsigned int m_lCurOffset;
};

#pragma pack(push, 1)
#if defined(REH2_SAVEGAME_EXPORTS)
class __declspec(dllexport) ZLoadGame
#else
class ZLoadGame
#endif
{
public:
    ZLoadGame(char* buffer, unsigned int size);
    virtual ~ZLoadGame();
    virtual void SetBufferRange(unsigned int start, unsigned int end);
    virtual void Load(unsigned int first, unsigned int second);
    virtual void SetBufferNr(unsigned int count);
    virtual void GetPtrAndSkip(void** destination, unsigned int size);
    virtual void Get(void* destination, unsigned int size);
    virtual void Get(unsigned int* destination);
    virtual void GetRefTabRaw(REFTAB* destination);
    virtual void GetRefTabRaw(LINKREFTAB* destination);
    virtual void GetRefTabRaw(LINKSORTREFTAB* destination);
    virtual void GetRefTabRaw(LINKSORTTIMEPRIOREFTAB* destination);
    virtual void* GetSafePointer();
    virtual bool CheckMark(unsigned int mark);
    virtual unsigned int GetCurOffset();
    virtual void SetCurOffset(unsigned int offset);
    void FreeAll();
    REH2_GAME_IMPORT ZLoadGame& operator>>(short& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(unsigned short& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(int& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(unsigned int& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(float& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(bool& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(TIMETYPE& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(double& destination);
#if defined(REH2_SAVEGAME_EXPORTS)
    REH2_GAME_IMPORT ZLoadGame& operator>>(__int64& destination);
#endif
    REH2_GAME_IMPORT ZLoadGame& operator>>(float (&destination)[3]);
    REH2_GAME_IMPORT ZLoadGame& operator>>(float (&destination)[9]);
    REH2_GAME_IMPORT ZLoadGame& operator>>(char* destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(char** destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(LINKSORTREFTAB& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(REFTAB& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(LINKSORTTIMEPRIOREFTAB& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(LINKREFTAB& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(ZGEOM*& destination);
#if defined(REH2_SAVEGAME_EXPORTS)
    REH2_GAME_IMPORT ZLoadGame& operator>>(ZGROUP*& destination);
    REH2_GAME_IMPORT ZLoadGame& operator>>(ZSTDOBJ*& destination);
#endif

protected:
    void ForceBufferNr(unsigned int count);

private:
    char* m_data;
    unsigned int m_bufferCount;
    SLoadBuffer* m_buffer;
    SLoadBuffer* m_bufferTable;
    unsigned int m_bufferRange[2];
    char* m_loadBuffer;
    unsigned int m_bufferSize;
};
#pragma pack(pop)

#endif

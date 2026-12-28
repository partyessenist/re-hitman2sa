#ifndef REH2_Z_SAVE_GAME_H
#define REH2_Z_SAVE_GAME_H

#include "engine/target.h"
#include "engine/timetype.h"
#include "engine/zstdlib/reftab.h"

class ZGEOM;
class ZSaveGame;

struct SSaveDataHeader
{
    SSaveDataHeader(ZSaveGame* owner);
    ~SSaveDataHeader();
    void AddData(unsigned int offset, const void* source, unsigned int size);
    void Save(char* dest, unsigned int size);

    SSaveDataHeader* m_pNext;
    ZSaveGame* m_pSaveGame;
};

struct SSaveBuffer
{
    __declspec(nothrow) SSaveBuffer(ZSaveGame* owner);
    void FreeData();
    void SetDataPtr(unsigned int offset);
    void AddData(const void* source, unsigned int size);
    void Save(char* dest);

    SSaveDataHeader* m_pData;
    unsigned int m_lDataSize;
    unsigned int m_lCurOffset;
    ZSaveGame* m_pSaveGame;
};

class ZOffsetAlloc;
class ZCLASSINFO;

#pragma pack(push, 1)
#if defined(REH2_SAVEGAME_EXPORTS)
class __declspec(dllexport) ZSaveGame
#else
class ZSaveGame
#endif
{
public:
    ZSaveGame(char* buffer, unsigned int size);
    virtual ~ZSaveGame();
    virtual void SetBufferRange(unsigned int start, unsigned int end);
    virtual void SetBufferNr(unsigned int count);
    virtual void Add(const void* data, unsigned int size);
    virtual void Add(unsigned int value);
    virtual void AddRefTabRaw(REFTAB* destination);
    virtual void AddRefTabRaw(LINKREFTAB* destination);
    virtual void AddRefTabRaw(LINKSORTREFTAB* destination);
    virtual void AddRefTabRaw(LINKSORTTIMEPRIOREFTAB* destination);
    virtual void AddSafePointer(void* pointer);
    virtual void SetMark(unsigned int mark);
    virtual unsigned int GetCurOffset();
    virtual void SetCurOffset(unsigned int offset);
    virtual void AddSaveInfo(ZCLASSINFO* info, unsigned int value);
    virtual bool Save(unsigned int first, unsigned int second);
    REH2_GAME_IMPORT ZSaveGame& operator<<(short value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(unsigned short value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(int value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(unsigned int value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(float value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(bool value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(TIMETYPE value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(double value);
#if defined(REH2_SAVEGAME_EXPORTS)
    REH2_GAME_IMPORT ZSaveGame& operator<<(__int64 value);
#endif
    REH2_GAME_IMPORT ZSaveGame& operator<<(float (&value)[3]);
    REH2_GAME_IMPORT ZSaveGame& operator<<(float (&value)[9]);
    REH2_GAME_IMPORT ZSaveGame& operator<<(const char* value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(REFTAB& value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(LINKREFTAB& value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(LINKSORTREFTAB& value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(LINKSORTTIMEPRIOREFTAB& value);
    REH2_GAME_IMPORT ZSaveGame& operator<<(ZGEOM* value);
    char* Alloc(unsigned int size);
    void Free(void* pointer);
    void FreeAll();
    void PrintSaveInfo();

protected:
    void ForceBufferNr(unsigned int count);
    void AddNoSizeCheck(const void* data, unsigned int size);

private:
    ZOffsetAlloc* m_allocation;
    LINKSORTREFTAB* m_bufferTable;
    SSaveBuffer* m_buffer;
    unsigned int m_bufferRange[2];
    char* m_saveBuffer;
    unsigned int m_bufferSize;
    REFTAB* m_saveInfo;
};
#pragma pack(pop)

#endif

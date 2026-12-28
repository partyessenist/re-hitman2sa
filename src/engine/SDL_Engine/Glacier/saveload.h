#ifndef REH2_SCRIPT_SAVELOAD_H
#define REH2_SCRIPT_SAVELOAD_H

#include "engine/SDL_Shared/serialize.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/module_debug.h"

#pragma pack(push, 1)
class SaveSerialInfo_t : public SerialInfo_t
{
public:
    SaveSerialInfo_t(ZSaveGame& stream) : game(stream) { current = 0; }
    virtual void allocBulk(int size) { setStreamSize(size); }

    virtual void saveuint16(unsigned short value) { game << value; }
    virtual void saveint16(short value) { game << value; }
    virtual void saveuint32(unsigned int value) { game << value; }
    virtual void saveint32(int value) { game << value; }
    virtual void savebool(bool value) { game << value; }
    virtual void savefloat(float value) { game << value; }
    virtual void savestring(const zstd::string& value) { game << value.c_str(); }
    virtual void saveistring(const istring& value) { game << value.c_str(); }
    virtual void savecharptr(const char* value) { game << value; }
    virtual void savevoiddata(const char* data, int size) { game.Add(data, size); }

    virtual void loadbool(bool&) { ModuleDebugBreak(); }
    virtual void loadcharptr(const char*&) { ModuleDebugBreak(); }
    virtual void loaduint16(unsigned short&) { ModuleDebugBreak(); }
    virtual void loadint16(short&) { ModuleDebugBreak(); }
    virtual void loaduint32(unsigned int&) { ModuleDebugBreak(); }
    virtual void loadint32(int&) { ModuleDebugBreak(); }
    virtual void loadfloat(float&) { ModuleDebugBreak(); }
    virtual void loadvoiddata(char*, int) { ModuleDebugBreak(); }

    // Both base readers survive. This extra overload occupies the final slot.
    virtual void loadstring(istring&) { ModuleDebugBreak(); }

    ZSaveGame& gameStream() { return game; }

private:
    ZSaveGame& game;
};

class LoadSerialInfo_t : public SerialInfo_t
{
public:
    LoadSerialInfo_t(ZLoadGame& stream) : game(stream) { current = 0; }
    virtual void allocBulk(int size) { setStreamSize(size); }

    virtual void saveuint16(unsigned short) { ModuleDebugBreak(); }
    virtual void saveint16(short) { ModuleDebugBreak(); }
    virtual void saveuint32(unsigned int) { ModuleDebugBreak(); }
    virtual void saveint32(int) { ModuleDebugBreak(); }
    virtual void savebool(bool) { ModuleDebugBreak(); }
    virtual void savefloat(float) { ModuleDebugBreak(); }
    virtual void savestring(const zstd::string&) { ModuleDebugBreak(); }
    virtual void saveistring(const istring&) { ModuleDebugBreak(); }
    virtual void savecharptr(const char*) { ModuleDebugBreak(); }
    virtual void savevoiddata(const char*, int) { ModuleDebugBreak(); }

    virtual void loadbool(bool& value) { game >> value; }
    virtual void loadcharptr(const char*& value) { game >> const_cast<char**>(&value); }
    virtual void loaduint16(unsigned short& value) { game >> value; }
    virtual void loadint16(short& value) { game >> value; }
    virtual void loaduint32(unsigned int& value) { game >> value; }
    virtual void loadint32(int& value) { game >> value; }
    virtual void loadfloat(float& value) { game >> value; }

    virtual void loadstring(zstd::string& value)
    {
        char buffer[10000];
        game >> buffer;
        value = buffer;
    }

    virtual void loadistring(istring& value)
    {
        char buffer[10000];
        game >> buffer;
        value = buffer;
    }

    virtual void loadvoiddata(char* data, int size) { game.Get(data, size); }

    ZLoadGame& gameStream() { return game; }

private:
    ZLoadGame& game;
};
#pragma pack(pop)

#endif

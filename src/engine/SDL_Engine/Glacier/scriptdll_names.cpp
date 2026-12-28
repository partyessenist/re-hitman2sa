// Comparison split of scriptdll.cpp. At this depth the two suffix
// concatenations call operator+ and its first append stays out of line.
#define REH2_STRING_INLINE_BASE
#define REH2_STRING_CHAR_RANGE
#define REH2_STRING_OUT_OF_LINE
#define REH2_STRING_INLINE_INITIALIZE
#pragma inline_depth(3)
#include "scriptdll.h"
#include "scriptdata.h"
#include "engine/SDL_Engine/scriptlist.h"
#include "engine/system/module_debug.h"

extern template char* __fastcall zstd::copyChars(const char*, const char*, char*);
extern template char* __fastcall zstd::copy(char*, char*, char*);
extern template class zstd::list<istring, zstd::member_glacier_allocator>;

bool ZScriptDll::CollectPpoNames(const char* name, SDL::List<istring>* names)
{
    istring path(name);
    unsigned int dot = path.find_last_of(".");
    if (dot == -1)
        ModuleDebugBreak();
    path = path.substr(0, dot) + ".ppo";
    Process_t* process = data->engine->addScript(path.c_str(), 0, true, names);
    if (process != 0)
    {
        for (SDL::List<istring>::iterator it = names->begin(); it != names->end(); ++it)
        {
            unsigned int pos = (*it).find_last_of(".");
            if (pos == -1)
                ModuleDebugBreak();
            *it = (*it).substr(0, pos) + ".ppo";
        }
        names->push_front(path);
        data->engine->recycleAllProcesses();
        return true;
    }
    ModuleDebugBreak();
    data->engine->recycleAllProcesses();
    return false;
}

// Comparison split of scriptengine.cpp. The map uses the same inlining as
// type registration, while both string assignments use the iterator range.
// The script DLL supplies substr, find_last_of and list insertion.
#define REH2_PPO_LOADER
// Empty PPO strings call the shared block allocator.
#define REH2_STRING_EXTERNAL_BLOCK
// Depth five keeps the image tree searches identical to the registry.
// Share range replacement, typed deallocation and __copy out of line.
#pragma inline_depth(5)
#define REH2_TYPE_REGISTRATION
#define REH2_STRING_EXTERNAL_DESTRUCTOR
#include "engine/system/module_operators.h"
#include <new>
#include "scriptengine.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/SDL_Shared/hostinterface.h"
#include "engine/system/module_debug.h"
#include "engine/SDL_Engine/scriptlist.h"

namespace zstd
{
    extern template char* __fastcall __copy(char*, char*, char*, random_access_iterator_tag, int*);
    extern template const unsigned int& (__fastcall min)(const unsigned int&, const unsigned int&);
}

PPOLibrary_t::PPOAndVMImage_t* PPOLibrary_t::loadDependencies(const char* name, SDL::List<istring>* names)
{
    static int debugCnt;
    static int debugCntInst;
    static int overhead;

    ImageMap::iterator it = images.find(name);
    if (it != images.end())
    {
        ++debugCntInst;
        return it->second;
    }
    ++debugCnt;
    ++debugCntInst;
    istring path(name);
    path = path.substr(0, path.find_last_of("."));
    path += ".ppo";
    int size = 0;
    char* bytes = ScriptHostInterface_t::getHostInterface()->loadFile(path.c_str(), size);
    if (bytes)
    {
        PPOAndVMImage_t* item = new PPOAndVMImage_t;
        images[name] = item;
        SerialInfo_t serial;
        serial.setBulk(bytes, size);
        item->ppo.fromSerial(serial);
        delete[] bytes;

        if (item->ppo.inheritedPath.size())
        {
            path = name;
            unsigned int pos = path.rfind("\\");
            if (pos != -1)
            {
                ++pos;
                path.replace(pos, path.size() - pos, item->ppo.inheritedPath);
            }
            else
                path = item->ppo.inheritedPath;
            if (names)
                names->push_front(path);
            item->image.next = &loadDependencies(path.c_str(), names)->image;
        }
        item->image.fromDisk(*item->ppo.serial);
        delete item->ppo.serial;
        item->ppo.serial = 0;
        // Both platforms charge 80 here, even though a Windows patch occupies 72 bytes.
        overhead += item->ppo.patches.getNumStacked() * 80;
        return item;
    }

    char error[100];
    ScriptHostInterface_t::getHostInterface()->sprintf(error, "ERROR: Cannot load script '%s'\n", name);
    ScriptHostInterface_t::getHostInterface()->printf(error);
    ModuleDebugBreak();
    return 0;
}

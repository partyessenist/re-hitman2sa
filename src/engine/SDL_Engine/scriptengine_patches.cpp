// Comparison split of scriptengine.cpp. Removing a patch inlines both
// the case-insensitive comparison and the iterator increment.
#define REH2_PPO_PATCHES
#define REH2_TREE_EXTERNAL_INCREMENT
#define REH2_STRING_INLINE_INITIALIZE
#include "scriptengine.h"
#include "engine/system/module_operators.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/system/module_debug.h"
#include "engine/SDL_Shared/opaque_type.h"

// Only the signed length comparison calls the shared minimum.
namespace zstd
{
    extern template const int& (__fastcall min)(const int&, const int&);
}

// All four operations have the same dispatch table. Only type 21
// refers to an opaque object in the root process data segment.
enum PatchAction { ReadPatches, WritePatches, CollectObjects, RemoveObjects };

static inline void ApplyPatch(PatchAction action, Process_t* process,
                              PPO_t::PPOPatch_t* patch, SerialInfo_t* serial,
                              OpaqueObjectSerialBuffer_t* objects, unsigned int* index)
{
    switch (patch->type)
    {
    case PPO_t::ImportNumber:
    case PPO_t::ImportOpaqueNif:
    case PPO_t::ImportInteger:
        break;
    case PPO_t::ImportObject:
        if (action == RemoveObjects)
        {
            if (patch->typeName == "STRING")
                (*(OpaqueType_t**)(process->data.start + patch->offset))->dispose();
        }
        else if (action == ReadPatches)
        {
            serial->loaduint32(*index);
            *(OpaqueType_t**)(process->data.start + patch->offset) = objects->getOpaqueObject(*index);
        }
        else if (action == WritePatches)
            serial->saveuint32(objects->getOpaqueObjectIndex(*(OpaqueType_t**)(process->data.start + patch->offset)));
        else
        {
            (*(OpaqueType_t**)(process->data.start + patch->offset))->collectOpaqueInfo(*objects);
            objects->addUniqueOpaqueObject(*(OpaqueType_t**)(process->data.start + patch->offset));
        }
        break;
    default:
        ModuleDebugBreak();
    }
}

void PPOLibrary_t::fromSerialPatchData(Process_t* process, SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& objects)
{
    if (!process || process->parent)
        return;

    unsigned int index;
    VMImageInfo_t* image = process->code;
    for (ImageMap::iterator it = images.begin(); it != images.end(); it++)
    {
        if (image != &it->second->image)
            continue;

        PPO_t* ppo = &it->second->ppo;
        PPO_t::PPOPatch_t* patch = ppo->firstPatch();
        while (patch)
        {
            ApplyPatch(ReadPatches, process, patch, &serial, &objects, &index);
            patch = ppo->nextPatch();
        }
        return;
    }
    ModuleDebugBreak();
}

void PPOLibrary_t::toSerialPatchData(Process_t* process, SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& objects)
{
    if (!process || process->parent)
        return;

    VMImageInfo_t* image = process->code;
    for (ImageMap::iterator it = images.begin(); it != images.end(); it++)
    {
        if (image != &it->second->image)
            continue;

        PPO_t* ppo = &it->second->ppo;
        PPO_t::PPOPatch_t* patch = ppo->firstPatch();
        while (patch)
        {
            ApplyPatch(WritePatches, process, patch, &serial, &objects, 0);
            patch = ppo->nextPatch();
        }
        return;
    }
    ModuleDebugBreak();
}

void PPOLibrary_t::collectOpaqueObjectInfo(Process_t* process, OpaqueObjectSerialBuffer_t& objects)
{
    if (!process || process->parent)
        return;

    VMImageInfo_t* image = process->code;
    for (ImageMap::iterator it = images.begin(); it != images.end(); it++)
    {
        if (image != &it->second->image)
            continue;

        PPO_t* ppo = &it->second->ppo;
        PPO_t::PPOPatch_t* patch = ppo->firstPatch();
        while (patch)
        {
            ApplyPatch(CollectObjects, process, patch, 0, &objects, 0);
            patch = ppo->nextPatch();
        }
        return;
    }
    ModuleDebugBreak();
}

const char* PPOLibrary_t::getFilenameOfVMImage(VMImageInfo_t* image)
{
    for (ImageMap::iterator it = images.begin(); it != images.end(); it++)
        if (image == &it->second->image)
            return it->first.c_str();
    ModuleDebugBreak();
    return 0;
}

void PPOLibrary_t::removePatchObjects(Process_t* process)
{
    if (!process || process->parent)
        return;

    istring name(process->code->ppoImageName());
    // Strip through the penultimate dot, retaining the final two components.
    unsigned int pos = name.rfind(".");
    if (pos != -1)
    {
        pos = name.rfind(".", pos - 1);
        if (pos != -1)
        {
            ++pos;
            name = name.substr(pos, name.size() - pos);
        }
    }

    for (ImageMap::iterator it = images.begin(); it != images.end(); it++)
    {
        if (it->first.find(name) == -1)
            continue;

        PPO_t* ppo = &it->second->ppo;
        PPO_t::PPOPatch_t* patch = ppo->firstPatch();
        while (patch)
        {
            ApplyPatch(RemoveObjects, process, patch, 0, 0, 0);
            patch = ppo->nextPatch();
        }
    }
}

// This comparison split also supplies the engine constructor. The first
// string calls _M_allocate_block. The second calls the typed allocator
// directly. The image map inlines through its node allocator.
#pragma inline_depth(6)
extern template class zstd::member_alloc<char, zstd::member_glacier_allocator>;

ScriptEngine_t::ScriptEngine_t(ScriptHostInterface_t& source, unsigned int)
    : types(RunTimeTypeLibrary_t::produce()), processes(10), activeProcesses(10),
      host(source), unknown_0034(0), unknown_0038(0), scheduler(0)
{
    currentScriptInstance = this;
    library = new PPOLibrary_t;
}

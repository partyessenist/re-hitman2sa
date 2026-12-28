// Each of the four empty strings calls the shared base constructor.
#define REH2_STRING_EXTERNAL_BASE
#include "engine/system/module_operators.h"
#include "ppo.h"
#include "engine/system/module_debug.h"

inline void PPO_t::toSerial(SerialInfo_t& output)
{
    output.saveistring(importDeclarations.value);
    output.saveistring(inheritedPath);
    output.saveistring(scriptPath);
    output.saveint32(patches.getNumStacked());
    for (unsigned int i = 0; i < patches.getNumStacked(); ++i)
    {
        PPOPatch_t* patch = patches[i];
        output.saveint32(patch->type);
        output.saveint32(patch->valueType);
        output.saveint32(patch->offset);
        output.saveistring(patch->name);
        output.saveistring(patch->typeName);
        output.saveistring(patch->unknown_2c);
        output.saveistring(patch->objectType);
        output.saveint32(patch->hasValue);
        if (patch->hasValue)
        {
            switch (patch->type)
            {
            case IntegerValue:
                output.saveint32(patch->integer);
                break;
            case FloatValue:
                output.savefloat(patch->real);
                break;
            case StringValue:
                output.savecharptr(patch->text);
                break;
            case ImportNumber:
            case ImportObject:
                break;
            default:
                ModuleDebugBreak();
            }
        }
    }
    output.saveint32(serial->getBulkSize());
    output.savevoiddata(serial->getBulk(), serial->getBulkSize());
}

void PPO_t::fromSerial(SerialInfo_t& input)
{
    input.loadistring(importDeclarations.value);
    input.loadistring(inheritedPath);
    input.loadistring(scriptPath);
    int count;
    input.loadint32(count);
    for (int i = 0; i < count; ++i)
    {
        PPOPatch_t* patch = new PPOPatch_t;
        int word;
        input.loadint32(word);
        patch->type = word;
        input.loadint32(word);
        patch->valueType = word;
        input.loadint32(patch->offset);
        input.loadistring(patch->name);
        input.loadistring(patch->typeName);
        input.loadistring(patch->unknown_2c);
        input.loadistring(patch->objectType);
        input.loadint32(patch->hasValue);
        if (patch->hasValue)
        {
            switch (patch->type)
            {
            case IntegerValue:
                input.loadint32(patch->integer);
                break;
            case FloatValue:
                input.loadfloat(patch->real);
                break;
            case StringValue:
                input.loadcharptr(patch->text);
                break;
            case ImportNumber:
            case ImportObject:
                break;
            default:
                ModuleDebugBreak();
            }
        }
        patches.push(patch);
    }
    input.loadint32(count);
    serial = new SerialInfo_t;
    serial->allocBulk(count);
    input.loadvoiddata(serial->getBulk(), count);
}

// SLUS 0x362450 breaks here. The parent computes the whole patch loop.
inline unsigned int PPO_t::PPOPatch_t::serialSize()
{
    ModuleDebugBreak();
    return 0;
}

inline unsigned int PPO_t::serialSize()
{
    // Three string terminators and the patch count. Each patch adds
    // four words and four string terminators before its optional value.
    unsigned int size = importDeclarations.value.size() + inheritedPath.size() + scriptPath.size() + 7;
    for (unsigned int i = 0; i < patches.getNumStacked(); ++i)
    {
        PPOPatch_t* patch = patches[i];
        size += patch->name.size() + patch->typeName.size() + patch->unknown_2c.size()
                + patch->objectType.size() + 20;
        if (patch->hasValue)
        {
            switch (patch->type)
            {
            case IntegerValue:
            case FloatValue:
                size += 4;
                break;
            case StringValue:
                size += strlen(patch->text) + 1;
                break;
            }
        }
    }
    return size + 4 + serial->getBulkSize();
}

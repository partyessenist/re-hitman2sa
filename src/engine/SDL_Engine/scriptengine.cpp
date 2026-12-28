// Inline clearOwnedMap through the image map allocator.
#pragma inline_depth(7)
#define REH2_STRING_RELEASE_STORAGE
#define REH2_TREE_INLINE_INCREMENT
// VC6 new.h provides placement new without marking ordinary delete
// nonthrowing. The two process stack destructors need unwind actions.
#include "engine/system/module_operators.h"
#include <new.h>
#include "scriptengine.h"
#include "inevent.h"
#include "hostdeif.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/SDL_Shared/hostinterface.h"
#include "engine/system/_wintel/timestamp.h"
#include "engine/system/module_debug.h"
#include "engine/SDL_Shared/opaque_type.h"
#include "engine/SDL_Shared/sdl_types.h"

namespace zstd
{
    extern template const int& (__fastcall min)(const int&, const int&);
}

Process_t* PPOLibrary_t::loadProcess(const char* name, SdlHostDataExchange_t* exchange,
                                     bool flag, SDL::List<istring>* names)
{
    PPOAndVMImage_t* item = loadDependencies(name, names);
    Process_t* process = new Process_t(item->image, exchange, flag);
    if (exchange)
        patchPrecompiledBinary(item->ppo, process, exchange);
    return process;
}

void PPOLibrary_t::clearLibrary()
{
    SDL::clearOwnedMap(images);
}

void PPOLibrary_t::patchPrecompiledBinary(PPO_t& ppo, Process_t* process, SdlHostDataExchange_t* exchange)
{
    PPO_t::PPOPatch_t* patch = ppo.firstPatch();
    while (patch)
    {
        switch (patch->type)
        {
        case PPO_t::ImportOpaqueNif:
            *(void**)(process->data.start + patch->offset) = exchange->getExportSymbolOpaqueNif(
                patch->name.c_str(), patch->objectType, &process->factory);
            break;
        case PPO_t::ImportNumber:
            if (patch->typeName == "Long")
                *(int*)(process->data.start + patch->offset) = exchange->getExportSymbolInt(patch->name.c_str());
            else if (patch->typeName == "Float")
                *(float*)(process->data.start + patch->offset) = exchange->getExportSymbolFloat(patch->name.c_str());
            break;
        case PPO_t::ImportInteger:
            *(int*)(process->data.start + patch->offset) = exchange->getExportSymbolInt(patch->name.c_str());
            break;
        case PPO_t::ImportObject:
            if (patch->typeName == "STRING")
            {
                char* value = exchange->getExportSymbolCharPtr(patch->name.c_str());
                *(OpaqueType_t**)(process->data.start + patch->offset) = process->produceOpaqueObject(
                    patch->objectType.c_str(), (int)value);
            }
            else if (patch->typeName == "LONG")
                *(OpaqueType_t**)(process->data.start + patch->offset) = process->produceOpaqueObject(
                    patch->objectType.c_str(), exchange->getExportSymbolInt(patch->name.c_str()));
            else if (patch->typeName == "FLOAT")
            {
                union { int word; float real; } bits;
                bits.real = exchange->getExportSymbolFloat(patch->name.c_str());
                *(OpaqueType_t**)(process->data.start + patch->offset) = process->produceOpaqueObject(
                    patch->objectType.c_str(), bits.word);
            }
            else
                *(OpaqueType_t**)(process->data.start + patch->offset) = process->produceOpaqueObject(
                    patch->objectType.c_str(), (int)exchange->getExportSymbolRef(patch->name.c_str()));
            break;
        default:
            {
                char message[512];
                ScriptHostInterface_t::getHostInterface()->sprintf(message,
                    "Error: The import symbol '%s' has incomplete (unidentifiable) type", patch->name.c_str());
                ScriptHostInterface_t::getHostInterface()->printf(message);
            }
        }
        patch = ppo.nextPatch();
    }
}

// The four SLUS null paths trap and branch to the epilogue without
// defining a result. Return types follow the host exchange slots.
inline int ScriptEngine_t::importNativeInt(const istring& name, SdlHostDataExchange_t* exchange)
{
    if (exchange)
        return exchange->getExportSymbolInt(name.c_str());
    ModuleDebugBreak();
}

inline float ScriptEngine_t::importNativeFloat(const istring& name, SdlHostDataExchange_t* exchange)
{
    if (exchange)
        return exchange->getExportSymbolFloat(name.c_str());
    ModuleDebugBreak();
}

inline char* ScriptEngine_t::importNativeString(const istring& name, SdlHostDataExchange_t* exchange)
{
    if (exchange)
        return exchange->getExportSymbolCharPtr(name.c_str());
    ModuleDebugBreak();
}

inline void* ScriptEngine_t::importNativeInterface(const istring& name, const istring& type,
                                                  SdlHostDataExchange_t* exchange)
{
    if (exchange)
        return exchange->getExportSymbolNifHandle(name, type);
    ModuleDebugBreak();
}

inline void ScriptEngine_t::jitBindOpaqueObject(Process_t*, PPO_t::PPOPatch_t*)
{
}

void ScriptEngine_t::forkProcess(Process_t* process)
{
    processes.push(process);
    process->bootstrap();
}

inline void ScriptEngine_t::dumpOOUsage()
{
    for (unsigned int i = 0; i < processes.getNumStacked(); ++i)
        processes[i]->dumpOOUsage();
}

void ScriptEngine_t::scheduleProcesses()
{
    if (scheduler)
        scheduler->scheduleProcesses(processes);
    else
    {
        for (unsigned int i = 0; i < processes.getNumStacked(); ++i)
        {
            Process_t* process = processes[i];
            ReadTimeStamp();
            runProcess(process);
            if (process->cpu.flags & Process_t::CPU_State_t::Terminate)
                recycle(process);
        }
    }
}

void ScriptEngine_t::throwDivideByZero(Process_t* process)
{
    char message[100];
    const char* method;
    unsigned short methodIndex;
    ScriptHostInterface_t::getHostInterface()->sprintf(
        message, "Script Exception: Divide by zero. IP : %i", process->getCurrentIP());
    ModuleDebugBreak();
}

// Provisional helpers for untagged values in the data segment. The popped
// integer is passed by value. Float operands refer to the temporary slot.
static __forceinline void multiplyGlobal(Process_t* process, unsigned int address, int scale)
{
    *reinterpret_cast<int*>(process->data.start + address) *= scale;
}

static __forceinline void addGlobal(const float& n, Process_t* process, unsigned int address)
{
    float& dst = *reinterpret_cast<float*>(process->data.start + address);
    // VC6 loads the destination before the operand on the x87 stack.
    const float current = dst;
    dst = current + n;
}

static __forceinline void multiplyGlobal(const float& n, Process_t* process, unsigned int address)
{
    float& dst = *reinterpret_cast<float*>(process->data.start + address);
    dst *= n;
}

// Opcode numbers and mnemonics follow the SLUS disassembler table.
// The high bit of a variable address selects a local or state variable.
// The remaining addresses are byte offsets in the process data segment.
void ScriptEngine_t::runProcess(Process_t* process)
{
    VMImageInfo_t::RunTimeSegment_t& data = process->data;
    if (!process->cpu.supervisorFlag())
    {
        if (process->cpu.status() == Process_t::CPU_State_t::WaitForEvent)
            return;
        float wait = process->waitTime;
        if (host.getCurrentTime() < wait)
            return;
        if (process->cpu.status() == Process_t::CPU_State_t::WaitForEventTO)
            process->cpu.setStatus(Process_t::CPU_State_t::Running);
        if (process->events.getNumStacked())
            handleEventsForProcess(process);
        process->setScheduled(true);
    }
    activeProcesses.push(process);
    StackData_t value;
    StackData_t other;
    unsigned short address;
    int temporary;
    int index;
    char* start;
    unsigned int offset;
    float number;
    char message[100];
    const char* method;
    unsigned short methodIndex;
    bool stop = false;
    int remaining = static_cast<unsigned short>(process->priority);
    int extra = 0;
    if (process->cpu.status() == Process_t::CPU_State_t::Constructing)
        remaining = 0;
    while ((!stop && remaining > 0) || extra || process->cpu.status() == Process_t::CPU_State_t::Constructing)
    {
        if (!process->cpu.supervisorFlag() && process->cpu.status() != Process_t::CPU_State_t::Constructing)
            --remaining;
        if (extra)
            --extra;
        unsigned int op = static_cast<unsigned char>(*process->cpu.instruction++);
        const char* text = process->cpu.instruction;
        switch (op)
        {
        case 0: // nop
            break;

        case 43: // pushcint
        case 149: // pushStateAddr
            process->stack.pushInteger(process->cpu.getInt32AtAddr());
            process->cpu.instruction += 4;
            break;

        case 76: // ret
            process->cpu.instruction = reinterpret_cast<char*>(process->callStack.popInteger());
            break;

        case 1: // inc
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).addInteger(+1);
            else
                ++*reinterpret_cast<int*>(process->data.start + address);
            process->cpu.instruction += 2;
            break;
        }

        case 2: // dec
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).addInteger(-1);
            else
                --*reinterpret_cast<int*>(process->data.start + address);
            process->cpu.instruction += 2;
            break;
        }

        case 3: // logicneg
            process->stack.pop(value);
            switch (value.type)
            {
            case StackData_t::Integer:
                process->stack.pushInteger(!value.integerValue());
                break;
            case StackData_t::Real:
                process->stack.pushInteger(!value.realValue());
                break;
            default:
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
            break;

        case 4: // logicand
            process->stack.pop(value);
            if (process->stack.popInteger() && value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 5: // logicor
            process->stack.pop(value);
            if (process->stack.popInteger() || value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 6: // logicorfloat
            process->stack.pop(value);
            if (process->stack.popReal() || value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 7: // logicandfloat
            process->stack.pop(value);
            if (process->stack.popReal() && value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 8: // bin_neg
            process->stack.pop(value);
            process->stack.pushInteger(~value.integerValue());
            break;

        case 9: // bin_and
            process->stack.pop(value);
            process->stack.pushInteger(process->stack.popInteger() & value.integerValue());
            break;

        case 10: // bin_or
            process->stack.pop(value);
            process->stack.pushInteger(process->stack.popInteger() | value.integerValue());
            break;

        case 11: // neg_int
            process->stack.pushInteger(-process->stack.popInteger());
            break;

        case 12: // neg_float
            {
                const float n = process->stack.popReal();
                process->stack.pushReal(-n);
            }
            break;

        case 13: // neg_fuzzy
            process->stack.pop(value);
            if (value.realValue() > 1.0f)
                value.setFloat(1.0f);
            else if (value.realValue() < 0.0f)
                value.setFloat(0.0f);
            value.setFloat(1.0f - value.realValue());
            process->stack.pushReal(value.realValue());
            break;

        case 14: // addfloat
            process->stack.pop(value);
            process->stack.pushReal(process->stack.popReal() + value.realValue());
            break;

        case 15: // addint
            process->stack.pop(value);
            process->stack.pushInteger(process->stack.popInteger() + value.integerValue());
            break;

        case 16: // subfloat
            process->stack.pop(value);
            process->stack.pushReal(process->stack.popReal() - value.realValue());
            break;

        case 17: // subint
            process->stack.pop(value);
            process->stack.pushInteger(process->stack.popInteger() - value.integerValue());
            break;

        case 18: // mulfloat
            process->stack.pop(value);
            process->stack.pushReal(process->stack.popReal() * value.realValue());
            break;

        case 19: // mulint
            process->stack.pop(value);
            process->stack.pushInteger(process->stack.popInteger() * value.integerValue());
            break;

        case 20: // divfloat
            process->stack.pop(value);
            process->stack.pushReal(process->stack.popReal() / value.realValue());
            break;

        case 21: // divint
            process->stack.pop(value);
            process->stack.pushInteger(process->stack.popInteger() / value.integerValue());
            break;

        case 22: // storei+=float
        case 24: // storei-=float
        case 26: // storei*=float
        case 28: // storei/=float
        {
            address = process->cpu.getUInt16AtOffset(0);
            // The two branches share a zero-based dispatch index.
            unsigned int operation = op - 22;
            if (address & Process_t::LocalOrState)
            {
                switch (operation)
                {
                case 0:
                    process->getLocalOrStateVar(address).addReal(process->cpu.getFloatAtOffset(2));
                    break;
                case 2:
                    process->getLocalOrStateVar(address).addReal(-process->cpu.getFloatAtOffset(2));
                    break;
                case 4:
                    process->getLocalOrStateVar(address).multiplyReal(process->cpu.getFloatAtOffset(2));
                    break;
                case 6:
                    process->getLocalOrStateVar(address).divideReal(process->cpu.getFloatAtOffset(2));
                    break;
                }
            }
            else
            {
                switch (operation)
                {
                case 0:
                    *reinterpret_cast<float*>(process->data.start + address) += process->cpu.getFloatAtOffset(2);
                    break;
                case 2:
                    offset = address;
                    start = process->data.start;
                    *reinterpret_cast<float*>(process->data.start + offset) =
                        *reinterpret_cast<float*>(start + offset) - process->cpu.getFloatAtOffset(2);
                    break;
                case 4:
                    *reinterpret_cast<float*>(process->data.start + address) *= process->cpu.getFloatAtOffset(2);
                    break;
                case 6:
                    offset = address;
                    start = process->data.start;
                    *reinterpret_cast<float*>(process->data.start + offset) =
                        *reinterpret_cast<float*>(start + offset) / process->cpu.getFloatAtOffset(2);
                    break;
                }
            }
            process->cpu.instruction += 6;
            break;
        }

        case 23: // storei+=int
        case 25: // storei-=int
        case 27: // storei*=iint
        case 29: // storei/=int
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 23:
                    process->getLocalOrStateVar(address).addInteger(process->cpu.getInt32AtOffset(2));
                    break;
                case 25:
                    process->getLocalOrStateVar(address).addInteger(-process->cpu.getInt32AtOffset(2));
                    break;
                case 27:
                    process->getLocalOrStateVar(address).multiplyInteger(process->cpu.getInt32AtOffset(2));
                    break;
                case 29:
                    process->getLocalOrStateVar(address).divideInteger(process->cpu.getInt32AtOffset(2));
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 23:
                    *reinterpret_cast<int*>(process->data.start + address) += process->cpu.getInt32AtOffset(2);
                    break;
                case 25:
                    *reinterpret_cast<int*>(process->data.start + address) -= process->cpu.getInt32AtOffset(2);
                    break;
                case 27:
                    *reinterpret_cast<int*>(process->data.start + address) *= process->cpu.getInt32AtOffset(2);
                    break;
                case 29:
                    *reinterpret_cast<int*>(process->data.start + address) /= process->cpu.getInt32AtOffset(2);
                    break;
                }
            }
            process->cpu.instruction += 6;
            break;
        }

        case 30: // storeaaddiint
        case 32: // storeasubiint
        case 34: // storeamuliint
        case 36: // storeadiviint
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 30:
                    process->getLocalOrStateVar(address).addInteger(process->cpu.getInt32AtOffset(0));
                    break;
                case 32:
                    process->getLocalOrStateVar(address).addInteger(-process->cpu.getInt32AtOffset(0));
                    break;
                case 34:
                    process->getLocalOrStateVar(address).multiplyInteger(process->cpu.getInt32AtOffset(0));
                    break;
                case 36:
                    process->getLocalOrStateVar(address).divideInteger(process->cpu.getInt32AtOffset(0));
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 30:
                    *reinterpret_cast<int*>(process->data.start + address) += process->cpu.getInt32AtOffset(0);
                    break;
                case 32:
                    *reinterpret_cast<int*>(process->data.start + address) -= process->cpu.getInt32AtOffset(0);
                    break;
                case 34:
                    *reinterpret_cast<int*>(process->data.start + address) *= process->cpu.getInt32AtOffset(0);
                    break;
                case 36:
                    *reinterpret_cast<int*>(process->data.start + address) /= process->cpu.getInt32AtOffset(0);
                    break;
                }
            }
            process->cpu.instruction += 4;
            break;
        }

        case 31: // storeaaddifloat
        case 33: // storeasubifloat
        case 35: // storeamulifloat
        case 37: // storeadivifloat
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 31:
                    process->getLocalOrStateVar(address).addReal(process->cpu.getFloatAtOffset(0));
                    break;
                case 33:
                    process->getLocalOrStateVar(address).addReal(-process->cpu.getFloatAtOffset(0));
                    break;
                case 35:
                    process->getLocalOrStateVar(address).multiplyReal(process->cpu.getFloatAtOffset(0));
                    break;
                case 37:
                    process->getLocalOrStateVar(address).divideReal(process->cpu.getFloatAtOffset(0));
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 31:
                    *reinterpret_cast<float*>(process->data.start + address) += process->cpu.getFloatAtOffset(0);
                    break;
                case 33:
                    offset = address;
                    start = process->data.start;
                    *reinterpret_cast<float*>(process->data.start + offset) =
                        *reinterpret_cast<float*>(start + offset) - process->cpu.getFloatAtOffset(0);
                    break;
                case 35:
                    *reinterpret_cast<float*>(process->data.start + address) *= process->cpu.getFloatAtOffset(0);
                    break;
                case 37:
                    offset = address;
                    start = process->data.start;
                    *reinterpret_cast<float*>(process->data.start + offset) =
                        *reinterpret_cast<float*>(start + offset) / process->cpu.getFloatAtOffset(0);
                    break;
                }
            }
            process->cpu.instruction += 4;
            break;
        }

        case 38: // maxfloat
            process->stack.pop(value);
            if (value.realValue() > process->stack.peek(0).realValue())
            {
                process->stack.pop();
                process->stack.pushReal(value.realValue());
            }
            break;

        case 39: // minfloat
            process->stack.pop(value);
            if (value.realValue() < process->stack.peek(0).realValue())
            {
                process->stack.pop();
                process->stack.pushReal(value.realValue());
            }
            break;

        case 40: // storeimaxifloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                if (process->cpu.getFloatAtOffset(2) > process->getLocalOrStateVar(address).realValue())
                    process->getLocalOrStateVar(address).setFloat(process->cpu.getFloatAtOffset(2));
            }
            else if (*reinterpret_cast<float*>(process->data.start + address) < process->cpu.getFloatAtOffset(2))
                *reinterpret_cast<float*>(process->data.start + address) = process->cpu.getFloatAtOffset(2);
            process->cpu.instruction += 6;
            break;
        }

        case 41: // storeiminifloat
        {
            // Even the local comparison writes to the data segment on both platforms.
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                if (process->cpu.getFloatAtOffset(2) < process->getLocalOrStateVar(address).realValue())
                    *reinterpret_cast<float*>(process->data.start + address) = process->cpu.getFloatAtOffset(2);
            }
            else if (*reinterpret_cast<float*>(process->data.start + address) > process->cpu.getFloatAtOffset(2))
                *reinterpret_cast<float*>(process->data.start + address) = process->cpu.getFloatAtOffset(2);
            process->cpu.instruction += 6;
            break;
        }

        case 42: // pushcfloat
            process->stack.pushReal(process->cpu.getFloatAtAddr());
            process->cpu.instruction += 4;
            break;

        case 44: // pushidrint
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->stack.pushInteger(process->getLocalOrStateVar(address).integerValue());
            else
                process->stack.pushInteger(*reinterpret_cast<int*>(process->data.start + address));
            break;
        }

        case 45: // pushidrfloat
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->stack.pushReal(process->getLocalOrStateVar(address).realValue());
            else
                process->stack.pushReal(*reinterpret_cast<float*>(process->data.start + address));
            break;
        }

        case 46: // pushreffloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->stack.pushReal(process->getLocalOrStateVar(address).realValue());
            else
                process->stack.pushReal(*reinterpret_cast<float*>(process->data.start + address));
            process->cpu.instruction += 2;
            break;
        }

        case 130: // pushrefopaque
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->stack.push(process->getLocalOrStateVar(address));
            else
                process->stack.pushOpaque(*reinterpret_cast<OpaqueType_t**>(process->data.start + address));
            process->cpu.instruction += 2;
            break;
        }

        case 47: // pushrefint
        case 136: // pushrefstate
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->stack.pushInteger(process->getLocalOrStateVar(address).integerValue());
            else
                process->stack.pushInteger(*reinterpret_cast<int*>(process->data.start + address));
            process->cpu.instruction += 2;
            break;
        }

        case 48: // pushacfloatint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->stack.pushInteger(static_cast<int>(process->getLocalOrStateVar(address).realValue()));
            else
                process->stack.pushInteger(static_cast<int>(*reinterpret_cast<float*>(process->data.start + address)));
            process->cpu.instruction += 2;
            break;
        }

        case 49: // pushacintfloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->stack.pushReal(static_cast<float>(process->getLocalOrStateVar(address).integerValue()));
            else
                process->stack.pushReal(static_cast<float>(*reinterpret_cast<int*>(process->data.start + address)));
            process->cpu.instruction += 2;
            break;
        }

        case 50: // popafloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                number = process->stack.popReal();
                process->getLocalOrStateVar(address).setFloat(number);
            }
            else
                *reinterpret_cast<float*>(process->data.start + address) = process->stack.popReal();
            process->cpu.instruction += 2;
            break;
        }

        case 51: // storei=popint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                index = process->stack.popInteger();
                process->getLocalOrStateVar(address) = index;
            }
            else
                *reinterpret_cast<int*>(process->data.start + address) = process->stack.popInteger();
            process->cpu.instruction += 2;
            break;
        }

        case 52: // popacfloatint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address) = static_cast<int>(process->stack.popReal());
            else
                *reinterpret_cast<int*>(process->data.start + address) = static_cast<int>(process->stack.popReal());
            process->cpu.instruction += 2;
            break;
        }

        case 53: // popacintfloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                const float f = static_cast<float>(process->stack.popInteger());
                StackData_t& dest = process->getLocalOrStateVar(address);
                dest.checkType(StackData_t::Real);
                dest.type = StackData_t::Real;
                dest.number = f;
            }
            else
                *reinterpret_cast<float*>(process->data.start + address) = static_cast<float>(process->stack.popInteger());
            process->cpu.instruction += 2;
            break;
        }

        case 54: // storei+=popfloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).addReal(process->stack.popReal());
            else
                *reinterpret_cast<float*>(process->data.start + address) += process->stack.popReal();
            process->cpu.instruction += 2;
            break;
        }

        case 55: // storei+=popint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).addInteger(process->stack.popInteger());
            else
                *reinterpret_cast<int*>(process->data.start + address) += process->stack.popInteger();
            process->cpu.instruction += 2;
            break;
        }

        case 56: // storei-=popfloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).addReal(-process->stack.popReal());
            else
                *reinterpret_cast<float*>(process->data.start + address) -= process->stack.popReal();
            process->cpu.instruction += 2;
            break;
        }

        case 57: // storei-=popint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).addInteger(-process->stack.popInteger());
            else
                *reinterpret_cast<int*>(process->data.start + address) -= process->stack.popInteger();
            process->cpu.instruction += 2;
            break;
        }

        case 58: // storei*=popfloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).multiplyReal(process->stack.popReal());
            else
                *reinterpret_cast<float*>(process->data.start + address) *= process->stack.popReal();
            process->cpu.instruction += 2;
            break;
        }

        case 59: // storei*=popint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).multiplyInteger(process->stack.popInteger());
            else
                multiplyGlobal(process, address, process->stack.popInteger());
            process->cpu.instruction += 2;
            break;
        }

        case 60: // storei/=popfloat
        {
            process->stack.pop(value);
            if (value.realValue())
            {
                address = process->cpu.getUInt16AtOffset(0);
                if (address & Process_t::LocalOrState)
                    process->getLocalOrStateVar(address).divideReal(value.realValue());
                else
                    *reinterpret_cast<float*>(process->data.start + address) /= value.realValue();
                process->cpu.instruction += 2;
            }
            else
                throwDivideByZero(process);
            break;
        }

        case 61: // storei/=popint
        {
            process->stack.pop(value);
            if (value.integerValue())
            {
                address = process->cpu.getUInt16AtOffset(0);
                if (address & Process_t::LocalOrState)
                    process->getLocalOrStateVar(address).divideInteger(value.integerValue());
                else
                    *reinterpret_cast<int*>(process->data.start + address) /= value.integerValue();
                process->cpu.instruction += 2;
            }
            else
                throwDivideByZero(process);
            break;
        }

        case 62: // popabinandfuzzy
        {
            process->stack.pop(value);
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                if (process->getLocalOrStateVar(address).realValue() > value.realValue())
                    process->getLocalOrStateVar(address).setFloat(value.realValue());
            }
            else if (*reinterpret_cast<float*>(process->data.start + address) > value.realValue())
                *reinterpret_cast<float*>(process->data.start + address) = value.realValue();
            process->cpu.instruction += 2;
            break;
        }

        case 63: // popabinorfuzzy
        {
            process->stack.pop(value);
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
            {
                if (process->getLocalOrStateVar(address).realValue() < value.realValue())
                    process->getLocalOrStateVar(address).setFloat(value.realValue());
            }
            else if (*reinterpret_cast<float*>(process->data.start + address) < value.realValue())
                *reinterpret_cast<float*>(process->data.start + address) = value.realValue();
            process->cpu.instruction += 2;
            break;
        }

        case 64: // popidraddint
        case 66: // popidrsubint
        case 68: // popidrmulint
        case 70: // popidrdivint
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 64:
                    process->getLocalOrStateVar(address).addInteger(value.integerValue());
                    break;
                case 66:
                    process->getLocalOrStateVar(address).addInteger(-value.integerValue());
                    break;
                case 68:
                    process->getLocalOrStateVar(address).multiplyInteger(value.integerValue());
                    break;
                case 70:
                    if (value.integerValue())
                        process->getLocalOrStateVar(address).divideInteger(value.integerValue());
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 64:
                    *reinterpret_cast<int*>(process->data.start + address) += value.integerValue();
                    break;
                case 66:
                    *reinterpret_cast<int*>(process->data.start + address) -= value.integerValue();
                    break;
                case 68:
                    *reinterpret_cast<int*>(process->data.start + address) *= value.integerValue();
                    break;
                case 70:
                    if (value.integerValue())
                        *reinterpret_cast<int*>(process->data.start + address) /= value.integerValue();
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            break;
        }

        case 65: // popidraddfloat
        case 67: // popidrsubfloat
        case 69: // popidrmulfloat
        case 71: // popidrdivfloat
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 65:
                    process->getLocalOrStateVar(address).addReal(value.realValue());
                    break;
                case 67:
                    process->getLocalOrStateVar(address).addReal(-value.realValue());
                    break;
                case 69:
                    process->getLocalOrStateVar(address).multiplyReal(value.realValue());
                    break;
                case 71:
                    process->getLocalOrStateVar(address).divideReal(value.realValue());
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 65:
                    addGlobal(value.realValue(), process, address);
                    break;
                case 67:
                    *reinterpret_cast<float*>(process->data.start + address) =
                        *reinterpret_cast<float*>(data.start + address) - value.realValue();
                    break;
                case 69:
                    multiplyGlobal(value.realValue(), process, address);
                    break;
                case 71:
                    if (value.realValue())
                        *reinterpret_cast<float*>(process->data.start + address) =
                            *reinterpret_cast<float*>(data.start + address) / value.realValue();
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            break;
        }

        case 72: // popidrbinandfuzzy
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
            {
                if (process->getLocalOrStateVar(address).realValue() > value.realValue())
                    process->getLocalOrStateVar(address).copyReal(value.realValue());
            }
            else if (*reinterpret_cast<float*>(process->data.start + address) > value.realValue())
                *reinterpret_cast<float*>(process->data.start + address) = value.realValue();
            break;
        }

        case 73: // popidrbinorfuzzy
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
            {
                if (process->getLocalOrStateVar(address).realValue() < value.realValue())
                    process->getLocalOrStateVar(address).copyReal(value.realValue());
            }
            else if (*reinterpret_cast<float*>(process->data.start + address) < value.realValue())
                *reinterpret_cast<float*>(process->data.start + address) = value.realValue();
            break;
        }

        case 75: // virtualCall
            process->callStack.pushAddress(process->cpu.instruction + 2);
            process->cpu.instruction = process->resolveVirtualFunction(process->cpu.getUInt16AtOffset(0));
            break;

        case 77: // stackclean
            temporary = process->cpu.getInt32AtAddr();
            process->stack.popCount(temporary);
            process->cpu.instruction += 4;
            break;

        case 79: // jmptrue
            temporary = process->cpu.getInt32AtOffset(4)
                ? process->stack.popInteger() : process->stack.peek(0).integerValue();
            if (temporary)
                process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            else
                process->cpu.instruction += 8;
            break;

        case 80: // jmpfalse
            temporary = process->cpu.getInt32AtOffset(4)
                ? process->stack.popInteger() : process->stack.peek(0).integerValue();
            if (!temporary)
                process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            else
                process->cpu.instruction += 8;
            break;

        case 81: // condfalse
            if (process->stack.popInteger())
                process->cpu.instruction += 4;
            else
            {
                process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
                stop = true;
            }
            break;

        case 124: // supervterm
            stop = true;
            break;

        case 82: // switchstate
            process->switchContext(process->cpu.getInt32AtAddr());
            if (process->cpu.supervisorFlag())
                process->cpu.instruction += 4;
            break;

        case 83: // switchvarstate
            process->switchContext(*reinterpret_cast<int*>(process->data.start + process->cpu.getInt32AtAddr()));
            if (process->cpu.supervisorFlag())
                process->cpu.instruction += 4;
            break;

        case 84: // switch_virtual
            process->switchContext(process->code->getFuncAddr(process->cpu.getUInt16AtOffset(0)));
            if (process->cpu.supervisorFlag())
                process->cpu.instruction += 2;
            break;

        case 85: // cmpintless
            process->stack.pop(value);
            if (process->stack.popInteger() < value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 86: // cmpintgreater
            process->stack.pop(value);
            if (process->stack.popInteger() > value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 87: // cmpintle
            process->stack.pop(value);
            if (process->stack.popInteger() <= value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 88: // cmpintge
            process->stack.pop(value);
            if (process->stack.popInteger() >= value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 89: // cmpintequal
            process->stack.pop(value);
            if (process->stack.popInteger() == value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 90: // cmpintnotequal
            process->stack.pop(value);
            if (process->stack.popInteger() != value.integerValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 91: // cmpfloatless
            process->stack.pop(value);
            if (process->stack.popReal() < value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 92: // cmpfloatgreater
            process->stack.pop(value);
            if (process->stack.popReal() > value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 93: // cmpfloatle
            process->stack.pop(value);
            if (process->stack.popReal() <= value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 94: // cmpfloatge
            process->stack.pop(value);
            if (process->stack.popReal() >= value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 95: // cmpfloatequal
            process->stack.pop(value);
            if (process->stack.popReal() == value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 96: // cmpfloatnotequal
            process->stack.pop(value);
            if (process->stack.popReal() != value.realValue())
                process->stack.pushInteger(1);
            else
                process->stack.pushInteger(0);
            break;

        case 97: // stores_iv_int
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).copyInteger(process->cpu.getInt32AtAddr());
            else
                *reinterpret_cast<int*>(process->data.start + address) = process->cpu.getInt32AtAddr();
            process->cpu.instruction += 4;
            break;
        }

        case 98: // stores_iv_float
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).copyReal(process->cpu.getFloatAtAddr());
            else
                *reinterpret_cast<float*>(process->data.start + address) = process->cpu.getFloatAtAddr();
            process->cpu.instruction += 4;
            break;
        }

        case 99: // storestackint
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).copyInteger(value.integerValue());
            else
                *reinterpret_cast<int*>(process->data.start + address) = value.integerValue();
            break;
        }

        case 100: // storestackfloat
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).copyReal(value.realValue());
            else
                *reinterpret_cast<float*>(process->data.start + address) = value.realValue();
            break;
        }

        case 101: // storeifloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).copyReal(process->cpu.getFloatAtOffset(2));
            else
                *reinterpret_cast<float*>(process->data.start + address) = process->cpu.getFloatAtOffset(2);
            process->cpu.instruction += 6;
            break;
        }

        case 102: // storeiint
        {
            address = process->cpu.getUInt16AtOffset(0);
            if (address & Process_t::LocalOrState)
                process->getLocalOrStateVar(address).copyInteger(process->cpu.getInt32AtOffset(2));
            else
                *reinterpret_cast<int*>(process->data.start + address) = process->cpu.getInt32AtOffset(2);
            process->cpu.instruction += 6;
            break;
        }

        case 103: // storeireffloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            unsigned short from = process->cpu.getUInt16AtOffset(2);
            if (address & Process_t::LocalOrState)
            {
                if (from & Process_t::LocalOrState)
                    process->getLocalOrStateVar(address).copyReal(process->getLocalOrStateVar(from).realValue());
                else
                    process->getLocalOrStateVar(address).copyReal(*reinterpret_cast<float*>(process->data.start + from));
            }
            else if (from & Process_t::LocalOrState)
                *reinterpret_cast<float*>(process->data.start + address) = process->getLocalOrStateVar(from).realValue();
            else
                *reinterpret_cast<float*>(process->data.start + address) =
                    *reinterpret_cast<float*>(process->data.start + from);
            process->cpu.instruction += 4;
            break;
        }

        case 104: // storeirefint
        {
            address = process->cpu.getUInt16AtOffset(0);
            unsigned short from = process->cpu.getUInt16AtOffset(2);
            if (address & Process_t::LocalOrState)
            {
                if (from & Process_t::LocalOrState)
                    process->getLocalOrStateVar(address).copyInteger(static_cast<int>(process->getLocalOrStateVar(from)));
                else
                    process->getLocalOrStateVar(address).copyInteger(*reinterpret_cast<int*>(process->data.start + from));
            }
            else if (from & Process_t::LocalOrState)
                *reinterpret_cast<int*>(process->data.start + address) = process->getLocalOrStateVar(from).integerValue();
            else
                *reinterpret_cast<int*>(process->data.start + address) = *reinterpret_cast<int*>(process->data.start + from);
            process->cpu.instruction += 4;
            break;
        }

        case 105: // storeStRefInt
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
            break;

        case 106: // cnvstkboolfuzzy
            temporary = process->stack.popInteger();
            process->stack.pushReal(static_cast<float>(temporary));
            process->cpu.instruction += 4;
            break;

        case 107: // swapdatastack
            process->stack.pop(value);
            process->stack.pop(other);
            process->stack.push(value);
            process->stack.push(other);
            value.cleanup();
            other.cleanup();
            break;

        case 108: // switch
        {
            int count = process->cpu.getInt32AtAddr();
            temporary = process->cpu.getInt32AtOffset(4);
            process->cpu.instruction += 8;
            process->stack.pop(value);
            for (index = 0; index < count; ++index, process->cpu.instruction += 8)
            {
                if (value.integerValue() == process->cpu.getInt32AtAddr())
                {
                    process->cpu.instruction += 4;
                    process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
                    break;
                }
            }
            if (temporary != -1 && index >= count)
                process->cpu.instruction = process->resolveVirtualCodeAddr(temporary);
            break;
        }

        case 109: // switchdist
            temporary = process->cpu.getInt32AtAddr();
            process->cpu.instruction += 8;
            process->stack.pop(value);
            for (index = 0; index < temporary; ++index, process->cpu.instruction += 8)
            {
                if (value.realValue() < process->cpu.getFloatAtAddr())
                {
                    process->cpu.instruction += 4;
                    process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
                    break;
                }
            }
            if (index == temporary)
            {
                process->cpu.instruction -= 4;
                process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            }
            break;

        case 110: // sleep
            if (!process->cpu.supervisorFlag())
            {
                if (process->stack.popInteger())
                {
                    process->cpu.setStatus(Process_t::CPU_State_t::Sleeping);
                    stop = true;
                }
                else
                    process->cpu.setStatus(Process_t::CPU_State_t::DelayedSleep);
                process->setWaitTime(process->stack.popReal() + host.getCurrentTime());
            }
            else
            {
                process->stack.pop();
                process->stack.pop();
                ScriptHostInterface_t::getHostInterface()->printf(
                    "Unable to perform 'sleep()' during event handling (%s:%i)\n",
                        process->getHostObjectName(), process->getCurrentIP());
            }
            break;

        case 111: // sleepi
            if (!process->cpu.supervisorFlag())
            {
                temporary = process->cpu.getInt32AtAddr();
                process->cpu.instruction += 4;
                process->setWaitTime(process->cpu.getFloatAtAddr() + host.getCurrentTime());
                process->cpu.instruction += 4;
                if (temporary)
                {
                    process->cpu.setStatus(Process_t::CPU_State_t::Sleeping);
                    stop = true;
                }
                else
                    process->cpu.setStatus(Process_t::CPU_State_t::DelayedSleep);
            }
            else
            {
                ScriptHostInterface_t::getHostInterface()->printf(
                    "Unable to perform 'sleep()' during event handling (%s:%i)\n",
                        process->getHostObjectName(), process->getCurrentIP());
            }
            break;

        case 112: // waitforevent
            if (!process->cpu.supervisorFlag())
            {
                if (process->cpu.status() == Process_t::CPU_State_t::DelayedSleep)
                    process->cpu.setStatus(Process_t::CPU_State_t::WaitForEventTO);
                else
                    process->cpu.setStatus(Process_t::CPU_State_t::WaitForEvent);
                stop = true;
            }
            else
                ScriptHostInterface_t::getHostInterface()->printf(
                    "Unable to perform 'waitforevent()' during event handling\n");
            break;

        case 113: // prepwaitfornamedev
            if (!process->cpu.supervisorFlag())
            {
                process->waitEvent = process->cpu.instruction;
                process->cpu.instruction += strlen(process->cpu.instruction) + 1;
            }
            else
            {
                process->waitEvent = process->cpu.instruction;
                process->cpu.instruction += strlen(process->cpu.instruction) + 1;
                ScriptHostInterface_t::getHostInterface()->printf(
                    "Unable to perform 'waitfornamedevent()' during event handling\n");
            }
            remaining = 100000000;
            break;

        case 114: // forceextratime
            extra = process->cpu.getInt32AtAddr();
            process->cpu.instruction += 4;
            break;

        case 115: // switchHandler
            temporary = process->cpu.getInt32AtOffset(4);
            if (temporary > -1)
                *reinterpret_cast<int*>(process->getEventResultAddr()) = temporary;
            process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            break;

        case 116: // setStartState
            process->pendingState = process->cpu.getInt32AtAddr();
            process->cpu.instruction += 4;
            break;

        case 117: // execHandler
            if (*reinterpret_cast<int*>(process->getEventResultAddr()) == 1)
                process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            else
                process->cpu.instruction += 4;
            break;

        case 118: // execUpdateOnly
            if (*reinterpret_cast<int*>(process->getEventResultAddr()) == 1)
                process->cpu.instruction += 4;
            else
                process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            break;

        case 78: // jmp
            process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            break;

        case 74: // call
        case 119: // enterconstructor
            process->callStack.pushAddress(process->cpu.instruction + 4);
            process->cpu.instruction = process->resolveVirtualCodeAddr(process->cpu.getInt32AtAddr());
            break;

        case 120: // endconstructor
            if (!process->callStack.getSize())
            {
                process->cpu.setStatus(Process_t::CPU_State_t::Running);
                if (process->pendingState == -1)
                {
                    process->cpu.requestRecycle();
                    stop = true;
                }
                if (process->pendingState != -1)
                    process->switchContext(process->pendingState);
                else
                {
                    ScriptHostInterface_t::getHostInterface()->printf(
                        "ERROR: No 'setStartState' statement encountered during "
                        "constructor init of '%s' (%s). Due for termination.",
                        process->getHostObjectName(), process->code->ppoImageName());
                    if (process->cpu.supervisorFlag())
                        process->savedCpu.requestRecycle();
                    else
                        process->cpu.requestRecycle();
                    stop = true;
                }
            }
            else
                process->cpu.instruction = reinterpret_cast<char*>(process->callStack.popInteger());
            break;

        case 121: // rethrowevent
            temporary = process->cpu.getInt32AtOffset(4);
            if (temporary > -1)
                *reinterpret_cast<int*>(process->getEventResultAddr()) = temporary;
            process->handleRethrowEventAddr(process->cpu.getInt32AtAddr());
            break;

        case 122: // rethrowev_virt
            temporary = process->cpu.getInt32AtOffset(2);
            if (temporary > -1)
                *reinterpret_cast<int*>(process->getEventResultAddr()) = temporary;
            if (!process->handleRethrowEventAddrVirtual(process->code->getFuncAddr(process->cpu.getUInt16AtOffset(0))))
                stop = true;
            break;

        case 123: // term
            if (process->cpu.supervisorFlag())
                process->savedCpu.requestRecycle();
            else
                process->cpu.requestRecycle();
            stop = true;
            break;

        case 125: // fork
            forkProcessThread(process, process->cpu.getInt32AtAddr());
            process->cpu.instruction += 4;
            break;

        case 126: // calcindexaddr
            process->stack.pop(value);
            temporary = process->cpu.getInt32AtOffset(8);
            temporary = *reinterpret_cast<int*>(process->data.start + temporary);
            if (value.integerValue() >= 0 && value.integerValue() < temporary)
            {
                index = value.integerValue() * process->cpu.getInt32AtAddr();
                index += process->cpu.getInt32AtOffset(4);
                index += process->cpu.getInt32AtOffset(8);
                process->stack.pushInteger(index);
            }
            else
            {
                    ScriptHostInterface_t::getHostInterface()->sprintf(message,
                    "Script Exception: Invalid array index (idx = %i, valid range = [0-%i]. IP : %i",
                    value.integerValue(), temporary, process->getCurrentIP());
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
            process->cpu.instruction += 12;
            break;

        case 127: // stackcurstate
            process->stack.pushInteger(static_cast<unsigned int>(process->state.address));
            break;

        case 150: // opaquecall2
        {
            const char* type = process->code->getCommonString(process->cpu.getUInt16AtOffset(0));
            method = process->code->getCommonString(process->cpu.getUInt16AtOffset(2));
            // Windows still calls stricmp but discards the result.
            stricmp(method, "stackidx");
            methodIndex = process->cpu.getUInt16AtOffset(4);
            int info = process->cpu.getInt32AtOffset(6);
            process->cpu.instruction += 10;
            int create = (info >> 16) & 2;
            OpaqueType_t* object;
            if (create)
                object = process->produceOpaqueObject(type, 0);
            else
            {
                object = process->stack.peek(0).copyOpaqueReference();
                process->stack.pop();
            }
            temporary = process->stack.getSize();
            FixedStack_t args(process->stack, temporary - ((info >> 8) & 255), (info >> 8) & 255);
            process->stack.pushCopies(StackData_t(), info & 255);
            FixedStack_t result(process->stack, process->stack.getSize() - (info & 255), info & 255);
            OpaqueCallParameters_t parameters(method, args, result, process->getFactory(), methodIndex);
            object->opaqueCall(parameters);
            if (create)
            {
                process->consumeOpaqueObject(object);
                temporary = 0;
            }
            else
            {
                object->dispose();
                temporary = 0;
            }
            // Both paths reset the extra slot count before dropping the arguments.
            process->stack.removeRange(args.getStart() - temporary, args.getSize() + temporary);
            if (!process->cpu.supervisorFlag() && process->events.getNumStacked())
            {
                stop = true;
                remaining = 0;
                extra = 0;
            }
            break;
        }

        case 151: // opaquecall2_io
        {
            method = process->code->getCommonString(process->cpu.getUInt16AtOffset(2));
            methodIndex = process->cpu.getUInt16AtOffset(4);
            address = process->cpu.getUInt16AtOffset(0);
            OpaqueType_t* object;
            if (address & Process_t::LocalOrState)
                object = reinterpret_cast<OpaqueType_t*>(process->getLocalOrStateVar(address).integerValue());
            else
                object = *reinterpret_cast<OpaqueType_t**>(process->data.start + address);
            int info = process->cpu.getInt32AtOffset(6);
            process->cpu.instruction += 10;
            temporary = process->stack.getSize();
            FixedStack_t args(process->stack, temporary - ((info >> 8) & 255), (info >> 8) & 255);
            process->stack.pushCopies(StackData_t(), info & 255);
            FixedStack_t result(process->stack, process->stack.getSize() - (info & 255), info & 255);
            OpaqueCallParameters_t parameters(method, args, result, process->getFactory(), methodIndex);
            object->opaqueCall(parameters);
            process->stack.removeRange(args.getStart(), args.getSize());
            if (!process->cpu.supervisorFlag() && process->events.getNumStacked())
            {
                stop = true;
                remaining = 0;
                extra = 0;
            }
            break;
        }

        case 131: // produceopaque
            if (!stricmp(process->cpu.instruction, "int"))
                process->stack.pushInteger(0);
            else if (!stricmp(process->cpu.instruction, "float"))
                process->stack.pushReal(0.0f);
            else
            {
                OpaqueType_t* object = process->produceOpaqueObject(process->cpu.instruction, 0);
                process->stack.pushOpaque(object);
                object->dispose();
            }
            process->cpu.instruction += strlen(process->cpu.instruction) + 1;
            break;

        case 152: // pushconststr2
            process->stack.pushAddress(process->getStringFromIndex(process->cpu.getUInt16AtOffset(0)));
            process->cpu.instruction += 2;
            ++remaining;
            break;

        case 128: // opaque_assign
        {
            process->stack.pop(value);
            address = process->cpu.getUInt16AtOffset(0);
            OpaqueType_t* previous;
            if (address & Process_t::LocalOrState)
            {
                previous = process->getLocalOrStateVar(address).copyOpaqueReference();
                process->getLocalOrStateVar(address).copyOpaque(reinterpret_cast<OpaqueType_t*>(value.integerValue()));
            }
            else
            {
                previous = *reinterpret_cast<OpaqueType_t**>(process->data.start + address);
                *reinterpret_cast<OpaqueType_t**>(process->data.start + address) = value.copyOpaqueReference();
            }
            process->consumeOpaqueObject(previous);
            value.cleanup();
            process->cpu.instruction += 2;
            break;
        }

        case 129: // opaque=stkAddr
        {
            process->stack.pop(value);
            address = static_cast<unsigned short>(process->stack.popInteger());
            OpaqueType_t* previous;
            if (address & Process_t::LocalOrState)
            {
                previous = process->getLocalOrStateVar(address).copyOpaqueReference();
                process->getLocalOrStateVar(address).copyOpaque(value.copyOpaqueReference());
            }
            else
            {
                previous = *reinterpret_cast<OpaqueType_t**>(process->data.start + address);
                *reinterpret_cast<OpaqueType_t**>(process->data.start + address) = value.copyOpaqueReference();
            }
            process->consumeOpaqueObject(previous);
            value.cleanup();
            break;
        }

        case 134: // cnv_opaque
            value = process->stack.peek(0);
            process->cpu.instruction += strlen(text) + 1;
            switch (value.getType())
            {
            case StackData_t::Opaque:
            {
                process->stack.pop(value);
                AppendStack_t result(process->stack);
                reinterpret_cast<OpaqueType_t*>(value.integerValue())->convertTo(text, result);
                value.cleanup();
                break;
            }
            case StackData_t::Integer:
                if (!stricmp(text, "Fuzzy"))
                {
                    process->stack.pushReal(process->stack.popInteger() ? 1.0f : 0.0f);
                    break;
                }
                if (!stricmp(text, "Float"))
                {
                    process->stack.pushReal(static_cast<float>(process->stack.popInteger()));
                    break;
                }
                if (!stricmp(text, "Bool"))
                {
                    process->stack.pushInteger(process->stack.popInteger() != 0);
                    break;
                }
                if (!stricmp(text, "stateref"))
                    break;
                // Fall through.
            case StackData_t::Real:
                if (!stricmp(text, "Int") || !stricmp(text, "Bool"))
                {
                    process->stack.pushInteger(static_cast<int>(process->stack.popReal()));
                    break;
                }
                if (!stricmp(text, "Fuzzy") || !stricmp(text, "SceneRef") || !stricmp(text, "ActorRef") ||
                    !stricmp(text, "SoundRef") || !stricmp(text, "SoundSetRef"))
                    break;
                {
                    FixedStack_t args(process->stack, process->stack.getSize() - 1, 1);
                    process->stack.pushCopies(StackData_t(), 1);
                    FixedStack_t result(process->stack, process->stack.getSize() - 1, 1);
                    OpaqueType_t* object = process->produceOpaqueObject(text, 0);
                    OpaqueCallParameters_t parameters("=Type", args, result, process->getFactory(), 7);
                    object->opaqueCall(parameters);
                    process->stack.removeRange(args.getStart(), args.getSize());
                    process->consumeOpaqueObject(object);
                }
                break;
            default:
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
            break;

        case 135: // clampFuzzy
            number = process->stack.popReal();
            if (number < 1.0f)
            {
                if (!(number > 0.0f))
                    number = 0.0f;
            }
            else
                number = 1.0f;
            process->stack.pushReal(number);
            break;

        case 137: // storei+=refint
        case 138: // storei-=refint
        case 139: // storei*=refint
        case 140: // storei/=refint
        {
            address = process->cpu.getUInt16AtOffset(0);
            unsigned short from = process->cpu.getUInt16AtOffset(2);
            if (from & Process_t::LocalOrState)
                temporary = process->getLocalOrStateVar(from).integerValue();
            else
                temporary = *reinterpret_cast<int*>(process->data.start + from);
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 137:
                    process->getLocalOrStateVar(address).addInteger(temporary);
                    break;
                case 138:
                    process->getLocalOrStateVar(address).addInteger(-temporary);
                    break;
                case 139:
                    process->getLocalOrStateVar(address).multiplyInteger(temporary);
                    break;
                case 140:
                    if (temporary)
                        // Both interpreters also use the divisor as the local index.
                        process->getLocalOrStateVar(static_cast<unsigned short>(temporary)).divideInteger(temporary);
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 137:
                    *reinterpret_cast<int*>(process->data.start + address) += temporary;
                    break;
                case 138:
                    *reinterpret_cast<int*>(process->data.start + address) -= temporary;
                    break;
                case 139:
                    *reinterpret_cast<int*>(process->data.start + address) *= temporary;
                    break;
                case 140:
                    if (temporary)
                        *reinterpret_cast<int*>(process->data.start + address) /= temporary;
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            process->cpu.instruction += 4;
            break;
        }

        case 141: // storei+=reffloat
        case 142: // storei-=reffloat
        case 143: // storei*=reffloat
        case 144: // storei/=reffloat
        {
            address = process->cpu.getUInt16AtOffset(0);
            unsigned short from = process->cpu.getUInt16AtOffset(2);
            if (from & Process_t::LocalOrState)
                number = process->getLocalOrStateVar(from).realValue();
            else
                number = *reinterpret_cast<float*>(process->data.start + from);
            if (address & Process_t::LocalOrState)
            {
                switch (op)
                {
                case 141:
                    process->getLocalOrStateVar(address).addReal(number);
                    break;
                case 142:
                    process->getLocalOrStateVar(address).addReal(-number);
                    break;
                case 143:
                    process->getLocalOrStateVar(address).multiplyReal(number);
                    break;
                case 144:
                    if (number)
                        process->getLocalOrStateVar(address).divideReal(number);
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            else
            {
                switch (op)
                {
                case 141:
                    *reinterpret_cast<float*>(process->data.start + address) += number;
                    break;
                case 142:
                    *reinterpret_cast<float*>(process->data.start + address) -= number;
                    break;
                case 143:
                    *reinterpret_cast<float*>(process->data.start + address) *= number;
                    break;
                case 144:
                    if (number)
                        *reinterpret_cast<float*>(process->data.start + address) /= number;
                    else
                        throwDivideByZero(process);
                    break;
                }
            }
            process->cpu.instruction += 4;
            break;
        }

        case 145: // funcarg_offset
            temporary = process->cpu.getInt32AtAddr();
            if (temporary < 0)
            {
                process->stack.removeRange(process->cpu.frame + temporary, -temporary);
                process->cpu.frame = static_cast<unsigned short>(process->callStack.popInteger());
            }
            else
            {
                process->callStack.pushInteger(static_cast<int>(process->cpu.frame));
                process->cpu.frame = static_cast<unsigned short>(process->stack.getSize());
            }
            process->cpu.instruction += 4;
            break;

        case 146: // dump_vm_status
            process->dumpVMStatus();
            break;

        case 147: // setPriority
            process->stack.pop(value);
            if (value.integerValue() > 0)
                process->setPriority(static_cast<short>(value.integerValue()));
            else
                remaining = 1000000;
            break;

        case 148: // setPriorityimd
            remaining = process->cpu.getInt32AtAddr();
            process->cpu.instruction += 4;
            break;

        case 153: // popaddrpushopq
        {
            address = static_cast<unsigned short>(process->stack.popInteger());
            if (address & Process_t::LocalOrState)
                process->stack.pushOpaque(
                    reinterpret_cast<OpaqueType_t*>(process->getLocalOrStateVar(address).integerValue()));
            else
                process->stack.pushOpaque(*reinterpret_cast<OpaqueType_t**>(process->data.start + address));
            break;
        }

        case 154: // stkcurstatename
            process->stackCurrentStateName();
            break;

        case 155: // stkcureventename
            process->stackCurrentEventName();
            break;

        case 156: // enterAtomic
            if (!process->cpu.supervisorFlag())
                process->cpu.setAtomicFlag(true);
            break;

        case 157: // exitAtomic
            if (process->cpu.atomicFlag())
            {
                process->cpu.setAtomicFlag(false);
                if (process->events.getNumStacked())
                {
                    stop = true;
                    remaining = 0;
                    extra = 0;
                }
            }
            break;

        default:
        {
            ScriptHostInterface_t::getHostInterface()->sprintf(
                message, "Script Exception: Invalid script opcode. IP : %i", process->getCurrentIP() - 1);
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
            break;
        }
        }
    }
    activeProcesses.pop();
    if (!process->cpu.supervisorFlag())
    {
        process->setScheduled(false);
        if (process->events.getNumStacked())
            handleEventsForProcess(process);
    }
}

void ScriptEngine_t::handleEventsForProcess(Process_t* process)
{
    if (!process->isReadyForEventHandling())
        return;

    do
    {
        // Handlers can enqueue more events. Drop only the processed prefix.
        unsigned int count = process->events.getNumStacked();
        for (unsigned int i = 0; i < count; ++i)
        {
            ScriptEvent_t* event = process->events[i];
            unsigned int address = process->getAddressOfEventHandlerForEvent(event->getEventName());
            if (address == -1)
                address = process->getAddressOfEventHandlerForEvent(0);
            if (address != -1)
            {
                *reinterpret_cast<ScriptEvent_t**>(process->getEventDataAddr()) = event;
                process->eventResult() = 0;
                process->enableSupervisorState(address, event->getEventName());
                runProcess(process);
                process->disableSupervisorState();
            }
            if (!event->getRefCount())
                ModuleDebugBreak();
            process->updateNamedEventStatus(event->getEventName());
            event->dispose();
        }
        process->events.reset(count);
    } while (process->events.getNumStacked());
}

void ScriptEngine_t::recycle(Process_t* process)
{
    if (processes.remove(process))
    {
        ScriptHostInterface_t::getHostInterface()->notifyRecycleProcess(process);
        library->removePatchObjects(process);
        delete process;
    }
}

bool ScriptEngine_t::checkValidProcess(Process_t* process)
{
    for (unsigned int i = 0; i < processes.getNumStacked(); ++i)
        if (process == processes[i])
            return true;
    return false;
}

// SLUS scriptengine.cpp owns this four-byte flag. Its Windows declaration
// is inferred from the gap before currentScriptInstance. No live use is known.
int bDebugScriptEvent = 0;
ScriptEngine_t* ScriptEngine_t::currentScriptInstance = 0;

ScriptEngine_t::~ScriptEngine_t()
{
    cleanMrProper();
    currentScriptInstance = 0;
    RunTimeTypeLibrary_t::consume();
    delete library;
}

void ScriptEngine_t::recycleAllProcesses()
{
    while (processes.getNumStacked())
        recycle(processes.peek());
    library->clearLibrary();
}

void ScriptEngine_t::cleanMrProper()
{
    recycleAllProcesses();
}

// PS2 scriptengine.cpp FDR 1541 places both status formats together.
static const char* szFormatMain = " % 8x % 6x %-34.34s %-12.10s %-14.14s %-28.28s";
static const char* szFormatSub = " % 8x % 6x  %-33.33s %-12.10s %-14.14s %-28.28s";

const char* ScriptEngine_t::getStatusString(Process_t*)
{
    return 0;
}

inline const char* ScriptEngine_t::getNextStatusString(bool reset, const char* filter)
{
    if (reset)
        statusIndex = -2;
    else
        ++statusIndex;

    // SLUS starts with 111 spaces and inserts at fixed offsets.
    const char* spaces =
        "                                                       "
        "                                                        ";
    istring line;
    line = spaces;
    if (statusIndex >= 0)
    {
        Process_t* process = 0;
        while ((unsigned int)statusIndex < processes.getNumStacked())
        {
            Process_t* current = processes[statusIndex];
            if (!filter || !stricmp(current->getHostObjectName(), filter))
            {
                process = current;
                break;
            }
            ++statusIndex;
        }
        if (!process)
            return 0;

        char text[1024];
        line = spaces;
        ScriptHostInterface_t::getHostInterface()->sprintf(text, "%8.20s", process->getHostObjectName());
        line.insert(4, text);
        ScriptHostInterface_t::getHostInterface()->sprintf(text, "%6u", process->getCurrentIP() - 1);
        line.insert(25, text);
        ScriptHostInterface_t::getHostInterface()->sprintf(
            text, "%.9s", Process_t::CPU_State_t::modeNameTable[process->cpu.status()]);
        line.insert(32, text);
        if (process->cpu.status() == Process_t::CPU_State_t::WaitForEvent)
        {
            // With no event name, SLUS reuses the mode text in this column.
            if (process->waitEvent)
                ScriptHostInterface_t::getHostInterface()->sprintf(text, "%-9s", process->waitEvent);
            line.insert(44, text);
        }
        ScriptHostInterface_t::getHostInterface()->sprintf(text, "%-12s", process->getCurrentStateName());
        line.insert(65, text);
    }
    else if (statusIndex == -1)
        line = "---------------------------------------------------------------------------------------------";
    else
    {
        line.insert(4, "name");
        line.insert(25, "    ip");
        line.insert(32, "status");
        line.insert(44, "extrainfo");
        line.insert(65, "state");
    }
    lastStatusString = trimEnd(line);
    return lastStatusString.c_str();
}

const char* ScriptEngine_t::getStatusString(unsigned int index, Process_t*& process)
{
    // Provisional capacity from the distance to the next known static.
    static char buffer[1024];
    switch (index)
    {
    case 0:
        process = 0;
        ScriptHostInterface_t::getHostInterface()->sprintf(
            buffer, szFormatMain, 0, 0, "name", "status", "event", "state");
        break;

    case 1:
    {
        process = 0;
        ScriptHostInterface_t::getHostInterface()->sprintf(
            buffer, szFormatMain, 0, 0, "name", "status", "event", "state");
        unsigned int n = strlen(buffer);
        while (n--)
            buffer[n] = '-';
        break;
    }

    default:
        index -= 2;
        if (index < processes.getNumStacked())
        {
            process = processes[index];
            // Both builds format a local sleep label and return the shared buffer unchanged.
            char status[32];
            if (process->cpu.status() == Process_t::CPU_State_t::Sleeping)
            {
                float remaining = process->waitTime;
                remaining -= host.getCurrentTime();
                ScriptHostInterface_t::getHostInterface()->sprintf(status, "%s %.1f", "Sleep", remaining);
            }
        }
        else
            return 0;
        break;
    }
    return buffer;
}

inline const char* ScriptEngine_t::getStatusString()
{
    lastStatusString = "";
    Process_t* process;
    unsigned int index = 0;
    while (const char* line = getStatusString(index++, process))
    {
        lastStatusString += line;
        lastStatusString.push_back('\n');
    }
    return lastStatusString.c_str();
}

inline const char* ScriptEngine_t::getLastStatusString()
{
    return lastStatusString.c_str();
}

unsigned int ScriptEngine_t::getNumProcesses()
{
    return processes.getNumStacked();
}

Process_t* ScriptEngine_t::addScript(const char* name, SdlHostDataExchange_t* exchange,
                                    bool flag, SDL::List<istring>* names)
{
    return library->loadProcess(name, exchange, flag, names);
}

SerialInfo_t* ScriptEngine_t::exportNifLib()
{
    SerialInfo_t* serial = new SerialInfo_t;
    unsigned int bytes = types->serialSize() + 4;
    serial->allocBulk(bytes + 1);
    types->toSerial(*serial);
#ifdef REH2_FULL_NIF
    // The retail size estimate includes unused space. Export only the
    // digest and the two serialized passes, even for direct API callers.
    serial->finishWriting();
#endif
    return serial;
}

void ScriptEngine_t::forkProcessThread(Process_t* parent, int address)
{
    while (parent->parent)
        parent = parent->parent;
    Process_t* thread = new Process_t(parent, address);
    parent->children.push(thread);
    thread->cpu.setStatus(Process_t::CPU_State_t::Running);
    processes.push(thread);
}

void ScriptEngine_t::toSerial(SerialInfo_t& serial)
{
    OpaqueObjectSerialBuffer_t objects(3500);
    serial.savefloat(0.99f);
    for (unsigned int i = 0; i < processes.getNumStacked(); ++i)
    {
        processes[i]->collectOpaqueObjectInfo(objects);
        library->collectOpaqueObjectInfo(processes[i], objects);
        objects.addUniqueName(library->getFilenameOfVMImage(processes[i]->code));
    }
    objects.toSerial(serial);
    unsigned int count = processes.getNumStacked();
    serial.saveuint32(count);
    for (unsigned int j = 0; j < processes.getNumStacked(); ++j)
    {
        unsigned int index = objects.getNameIndex(library->getFilenameOfVMImage(processes[j]->code), false);
        if (index == -1)
            ModuleDebugBreak();
        serial.saveuint32(index);
        serial.saveint32(processes.indexOf(processes[j]->parent));
        if (processes.indexOf(processes[j]->parent) >= 0)
            serial.saveuint32(processes[j]->state.address);
        processes[j]->toSerial(serial, objects);
        library->toSerialPatchData(processes[j], serial, objects);
    }
}

void ScriptEngine_t::fromSerial(SerialInfo_t& serial)
{
    unsigned int index;
    unsigned int address;
    OpaqueObjectSerialBuffer_t objects(3500);
    float version;
    serial.loadfloat(version);
    if (version != 0.99f)
        ModuleDebugBreak();
    objects.fromSerial(serial);
    unsigned int count;
    serial.loaduint32(count);
    for (unsigned int i = 0; i < count; ++i)
    {
        int parent;
        serial.loaduint32(index);
        serial.loadint32(parent);
        Process_t* process;
        if (parent < 0)
            process = addScript(objects.getName(index), 0, false, 0);
        else
        {
            serial.loaduint32(address);
            process = new Process_t(processes[parent], address);
            processes[parent]->children.push(process);
        }
        process->fromSerial(serial, objects);
        library->fromSerialPatchData(process, serial, objects);
        processes.push(process);
        ScriptHostInterface_t::getHostInterface()->printf("***** LOADED script object %s", objects.getName(index));
    }
}

inline int ScriptEngine_t::getProcessNum(Process_t* process)
{
    for (unsigned int i = 0; i < processes.getNumStacked(); ++i)
        if (processes[i] == process)
            return i;
    return -1;
}

inline void ScriptEngine_t::dumpCurrentScriptCallStack(int index)
{
    Process_t* process = processes[index];
    ScriptHostInterface_t::getHostInterface()->printf("Call stack dump %i", process->callStack.getSize());
    // The earlier Windows build passes the entire entry through varargs.
    // The second %i consumes its first word.
    for (unsigned int i = 0; i < process->callStack.getSize(); ++i)
        ScriptHostInterface_t::getHostInterface()->printf(" Entry %i %i", i, process->callStack.entries[i]);
}

void ScriptEngine_t::configureScheduler(ExternalScheduler_t* value)
{
    scheduler = value;
}

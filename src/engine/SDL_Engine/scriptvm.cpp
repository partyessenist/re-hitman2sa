#pragma inline_depth(3)
// Declare the local operators before the stack templates. Their bodies
// follow the CPU accessors so VC6 emits them with the process lifetime code.
static void* __cdecl operator new(unsigned int);
static void __cdecl operator delete(void*);

#include "scriptvm.h"
#include "inevent.h"
#include "runtime_signature.h"
#include "engine/SDL_Shared/hostinterface.h"
#include "engine/system/module_debug.h"
#include "engine/SDL_Shared/serialize.h"

void Process_t::handleRethrowEventAddr(int address)
{
    unsigned int target = code->getRethrowAddrForEvent(address, currentEventName);
    if (target == -1)
        cpu.instruction += 8;
    else
        cpu.instruction = resolveVirtualCodeAddr(target);
}

bool Process_t::handleRethrowEventAddrVirtual(int address)
{
    unsigned int target = code->getRethrowAddrForEvent(address, currentEventName);
    if (target == -1)
        return false;
    cpu.instruction = resolveVirtualCodeAddr(target);
    return true;
}

void Process_t::switchContext(int address)
{
    if (cpu.flags & CPU_State_t::Supervisor)
    {
        pendingState = address;
        return;
    }
    callStack.flushTo(0);
    stack.flushTo(0);
    cpu.frame = 0;
    if (address != state.address)
        code->initNewStateContext(this, address, state, states);
    cpu.instruction = resolveVirtualCodeAddr(address);
}

void Process_t::bootstrap()
{
    unsigned int address = code->entry;
    cpu.instruction = resolveVirtualCodeAddr(address);
}

void Process_t::enqueueScriptEvent(ScriptEvent_t* event)
{
    events.push(event);
}

bool Process_t::isReadyForEventHandling()
{
    if (cpu.flags & CPU_State_t::Scheduled)
        return false;
    if (!(cpu.flags & CPU_State_t::Supervisor) && cpu.status() != CPU_State_t::Constructing)
        return true;
    return false;
}

void Process_t::updateNamedEventStatus(const char* name)
{
    if (cpu.status() == CPU_State_t::WaitForEvent || cpu.status() == CPU_State_t::WaitForEventTO)
    {
        if (waitEvent)
        {
            if (!stricmp(name, waitEvent))
            {
                cpu.setStatus(CPU_State_t::Running);
                waitEvent = 0;
                waitTime = 0;
            }
        }
        else
        {
            cpu.setStatus(CPU_State_t::Running);
            waitTime = 0;
        }
    }
}

void Process_t::enableSupervisorState(int address, const char* event)
{
    currentEventName = event;
    savedCpu = cpu;
    cpu.instruction = resolveVirtualCodeAddr(address);
    pendingState = -1;
    cpu.setSupervisorFlag(true);
}

void Process_t::disableSupervisorState()
{
    cpu = savedCpu;
    currentEventName = "<NoCurrentEventName>";
    if (pendingState != -1)
    {
        switchContext(pendingState);
        cpu.setStatus(CPU_State_t::Running);
        waitTime = 0;
        waitEvent = 0;
    }
}

void Process_t::collectStackedOpaqueInfo(DynamicStackData_t& values, OpaqueObjectSerialBuffer_t& buffer)
{
    for (unsigned int i = 0; i < values.size; ++i)
    {
        switch (values.entries[i].type)
        {
        case StackData_t::CodeAddress:
            buffer.addUniqueName(values.entries[i].address);
            break;
        case StackData_t::Opaque:
            buffer.addUniqueName(values.entries[i].object->getTypeName());
            values.entries[i].object->collectOpaqueInfo(buffer);
            buffer.addUniqueOpaqueObject(values.entries[i].object);
            break;
        }
    }
}

void Process_t::collectOpaqueObjectInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    collectStackedOpaqueInfo(states, buffer);
    collectStackedOpaqueInfo(stack, buffer);
    for (unsigned int i = 0; i < events.getNumStacked(); ++i)
        events[i]->collectOpaqueInfo(buffer);
    code->collectDataSegOpaqueInfo(this, buffer);
}

void Process_t::toSerialDataStack(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer,
                                  DynamicStackData_t& values)
{
    serial.saveuint32(values.size);
    for (unsigned int i = 0; i < values.size; ++i)
        values.entries[i].toSerial(serial, buffer, this);
}

void Process_t::fromSerialDataStack(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer,
                                    DynamicStackData_t& values)
{
    while (values.size > 0)
        values.pop();
    unsigned int count;
    serial.loaduint32(count);
    for (unsigned int i = 0; i < count; ++i)
        values.push().fromSerial(serial, buffer, this);
}

void Process_t::toSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    serial.savefloat(1.9f);
    code->toSerialCreationId(serial);
    serial.saveuint32(state.address);
    cpu.toSerial(serial, this);
    savedCpu.toSerial(serial, this);
    serial.saveint16(priority);
    serial.savefloat(waitTime);
    if (waitEvent)
        serial.saveuint32(getCodeAddrOffset(waitEvent));
    else
        serial.saveuint32(0);
    serial.saveuint32(geomRef);
    toSerialDataStack(serial, buffer, states);
    toSerialDataStack(serial, buffer, stack);
    toSerialDataStack(serial, buffer, callStack);
    serial.saveuint32(events.getNumStacked());
    for (unsigned int i = 0; i < events.getNumStacked(); ++i)
        events[i]->toSerial(serial, buffer);
    if (!parent)
    {
        serial.saveuint32(data.size());
        serial.savevoiddata(data.start, data.end - data.start);
        code->toSerialDataSeg(serial, this, buffer);
    }
}

void Process_t::fromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    float version;
    serial.loadfloat(version);
    if (version != 1.9f)
        ModuleDebugBreak();
    code->fromSerialCompareCreationId(serial);
    unsigned int address;
    serial.loaduint32(address);
    switchContext(address);
    cpu.fromSerial(serial, this);
    savedCpu.fromSerial(serial, this);
    serial.loadint16(priority);
    serial.loadfloat(waitTime);
    unsigned int offset;
    serial.loaduint32(offset);
    if (offset)
        waitEvent = resolveVirtualCodeAddr(offset);
    else
        waitEvent = 0;
    serial.loaduint32(geomRef);
    fromSerialDataStack(serial, buffer, states);
    fromSerialDataStack(serial, buffer, stack);
    fromSerialDataStack(serial, buffer, callStack);
    unsigned int count;
    serial.loaduint32(count);
    for (offset = 0; offset < count; ++offset)
        events.push(createScriptEventFromSerial(serial, buffer));
    if (!parent)
    {
        int bytes;
        serial.loadint32(bytes);
        if (bytes != data.size())
            ModuleDebugBreak();
        serial.loadvoiddata(data.start, data.size());
        code->fromSerialDataSeg(serial, this, buffer);
    }
}

void Process_t::CPU_State_t::toSerial(SerialInfo_t& serial, Process_t* process)
{
    serial.saveuint32(process->getCurrentIP());
    serial.saveuint16(frame);
    serial.saveuint16(flags);
}

void Process_t::CPU_State_t::fromSerial(SerialInfo_t& serial, Process_t* process)
{
    unsigned int address;
    serial.loaduint32(address);
    instruction = process->resolveVirtualCodeAddr(address);
    serial.loaduint16(frame);
    serial.loaduint16(flags);
}

unsigned short Process_t::CPU_State_t::getUInt16AtOffset(int offset)
{
    return *reinterpret_cast<unsigned short*>(instruction + offset);
}

inline int Process_t::CPU_State_t::getInt32AtAbsOffset(int address)
{
    return *reinterpret_cast<int*>(address);
}

int Process_t::CPU_State_t::getInt32AtOffset(int offset)
{
    return *reinterpret_cast<int*>(instruction + offset);
}

int Process_t::CPU_State_t::getInt32AtAddr()
{
    return *reinterpret_cast<int*>(instruction);
}

float Process_t::CPU_State_t::getFloatAtAddr()
{
    return *reinterpret_cast<float*>(instruction);
}

float Process_t::CPU_State_t::getFloatAtOffset(int offset)
{
    return *reinterpret_cast<float*>(instruction + offset);
}

inline char* Process_t::CPU_State_t::getStringAtOffset(int offset)
{
    return instruction + offset;
}

#include "engine/system/module_operators.h"

Process_t::Process_t(VMImageInfo_t& image, SdlHostDataExchange_t* host, bool skip)
    : priority(10), waitTime(0), pendingState(-1), waitEvent(0),
      currentEventName("<NoCurrentEventName>"), parent(0),
      states(20), stack(40), callStack(40), events(10), children(2),
      code(&image), data("data")
{
    if (!skip)
    {
        if (!code->virtualFunctions.instantiateAble())
            ModuleDebugBreak();
        factory.process = this;
        code->constructProcessData(this, host);
    }
}

Process_t::Process_t(Process_t* owner, int address)
    : priority(10), waitTime(0), pendingState(-1), waitEvent(0),
      currentEventName("<NoCurrentEventName>"), parent(owner),
      states(20), stack(40), callStack(40), events(10), children(2),
      code(owner->code), data("data")
{
    factory.process = this;
    data.initSharedSegment(owner->data);
    state = owner->state;
    pendingState = owner->pendingState;
    switchContext(address);
    cpu.instruction = resolveVirtualCodeAddr(address);
    geomRef = owner->geomRef;
}

Process_t::~Process_t()
{
    stack.flush();
    states.flush();
    while (events.getNumStacked())
        events.pop()->dispose();
    if (!parent)
        code->destructProcessData(this);
    else
        data.initSharedSegment(0, 0);
}

OpaqueType_t* Process_t::produceOpaqueObject(const char* type, int value)
{
    return factory.produceOpaqueObject(type, value);
}

void Process_t::consumeOpaqueObject(OpaqueType_t* object)
{
    factory.consumeOpaqueObject(object);
}

OpaqueType_t* Process_t::produceOpaqueUserTypeObject(const char* type)
{
    return factory.produceOpaqueObject(type, 0);
}

void Process_t::consumeOpaqueUserTypeObject(OpaqueType_t* object)
{
    factory.consumeOpaqueObject(object);
}

OpaqueType_t* Process_t::ProcFactory_t::produceOpaqueObject(const char* type, int value)
{
    OpaqueType_t* result = ScriptHostInterface_t::getHostInterface()->produceOpaque(this, type, value);
    if (!result)
    {
        RunTimeSignature_t* signature = process->code->getUserTypeSignature(type);
        if (signature)
        {
            int count = signature->elements.getNumStacked();
            OpaqueUserType_t* user = static_cast<OpaqueUserType_t*>(
                ScriptHostInterface_t::getHostInterface()->produceOpaque(this, "UserType", count));
            if (user)
            {
                user->initialize(signature, process);
                result = user;
            }
            else
                ModuleDebugBreak();
        }
    }
    if (result)
        result->setFactory(this);
    return result;
}

void Process_t::ProcFactory_t::consumeOpaqueObject(OpaqueType_t* object)
{
    object->dispose();
}

unsigned int Process_t::ProcFactory_t::typeInfoSerialSize(const char*)
{
    ModuleDebugBreak();
    return 0;
}

void Process_t::ProcFactory_t::typeInfoToSerial(const char*, SerialInfo_t&)
{
    ModuleDebugBreak();
}

void Process_t::ProcFactory_t::typeInfoFromSerial(const char*, SerialInfo_t&)
{
    ModuleDebugBreak();
}

OpaqueType_t* Process_t::ProcFactory_t::produceOpaqueObjectFromSerial(
    const char*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&)
{
    ModuleDebugBreak();
}

unsigned int Process_t::getAddressOfEventHandlerForEvent(const char* event)
{
    if (event)
        return state.handler.getHandlerForEvent(event);
    return state.defaultHandler;
}

const char* Process_t::getCurrentStateName()
{
    return state.name;
}

unsigned int Process_t::getCodeAddrOffset(const char* address)
{
    for (VMImageInfo_t* image = code; image; image = image->next)
        if (image->contains(address))
            return image->codeOffset(address);
    ModuleDebugBreak();
}

unsigned int Process_t::getCurrentIP()
{
    for (VMImageInfo_t* image = code; image; image = image->next)
        if (image->contains(cpu.instruction))
            return image->codeOffset(cpu.instruction);
    ModuleDebugBreak();
}

inline void Process_t::verifyDataAddrStrict(unsigned int address)
{
    if (address >= data.size())
        ModuleDebugBreak();
}

unsigned int Process_t::getEventDataAddr()
{
    return code->eventDataOffset + reinterpret_cast<unsigned int>(data.start);
}

ScriptEvent_t* Process_t::createScriptEventFromSerial(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
{
    return ScriptHostInterface_t::getHostInterface()->produceScriptEventFromSerial(serial, buffer);
}

ScriptEvent_t* Process_t::createScriptEvent(const char* name)
{
    RunTimeSignature_t* signature = code->getEventSignature(name);
    if (signature)
    {
        int count = signature->elements.getNumStacked();
        ScriptEvent_t* event = ScriptHostInterface_t::getHostInterface()->produceScriptEvent(this, name, count);
        if (event)
            event->initialize(signature, this);
        return event;
    }
    return 0;
}

void Process_t::recycle(ScriptEvent_t* event)
{
    ScriptHostInterface_t::getHostInterface()->consumeScriptEvent(event);
}

OpaqueType_t* Process_t::produceOpaqueObjectFromSerial(const char*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&)
{
    ModuleDebugBreak();
    return 0;
}

const char* Process_t::CPU_State_t::modeNameTable[] = {
    "Constructing", "Running", "Sleeping", "DelayedSleep", "WaitForEvent", "WaitForEventTO"
};

void Process_t::dumpVMStatus()
{
    ScriptHostInterface_t::getHostInterface()->printf("Dumping VM Status\n~~~~~~~~~~~~~~~~~\n");
    ScriptHostInterface_t::getHostInterface()->printf("Virtual CPU:\n");
    if (cpu.flags & CPU_State_t::Supervisor)
        ScriptHostInterface_t::getHostInterface()->printf("    Exec mode           : supervisor\n");
    else
        ScriptHostInterface_t::getHostInterface()->printf("    Exec mode           : user\n");
    ScriptHostInterface_t::getHostInterface()->printf("    Local offset        : %i\n", cpu.frame);
    if (cpu.flags & CPU_State_t::Terminate)
        ScriptHostInterface_t::getHostInterface()->printf("    *** Terminate flag raised ***\n");
    const char* mode = CPU_State_t::modeNameTable[cpu.status()];
    ScriptHostInterface_t::getHostInterface()->printf("    Mode                : %s\n", mode);
    ScriptHostInterface_t::getHostInterface()->printf(
        "    Next schedule       : %7.3f (current schedule = %7.3f)\n", waitTime,
        ScriptHostInterface_t::getHostInterface()->getCurrentTime());
    ScriptHostInterface_t::getHostInterface()->printf("Random VM info:\n");
    ScriptHostInterface_t::getHostInterface()->printf("    PPO image name      : %s\n", code->ppoImageName());
    ScriptHostInterface_t::getHostInterface()->printf("    Process name        : %s\n", getHostObjectName());
    ScriptHostInterface_t::getHostInterface()->printf("    Process type        : %s\n", parent ? "Thread" : "Top-level process");
    if (parent)
        ScriptHostInterface_t::getHostInterface()->printf("    Parent              : %p\n", parent);
    ScriptHostInterface_t::getHostInterface()->printf("    Priority            : %i\n", priority);
    ScriptHostInterface_t::getHostInterface()->printf("VM memory:\n");
    ScriptHostInterface_t::getHostInterface()->printf("    Allocated VM image  : %i\n", sizeof(Process_t));
    ScriptHostInterface_t::getHostInterface()->printf("    Allocated dsegment  : %i\n", data.size());
    ScriptHostInterface_t::getHostInterface()->printf("Stacks:\n");
    unsigned int stackCapacity = stack.capacity;
    unsigned int stackSize = stack.getSize();
    ScriptHostInterface_t::getHostInterface()->printf("    Data stack          : %i (max = %i)\n", stackSize, stackCapacity);
    unsigned int callStackCapacity = callStack.capacity;
    unsigned int callStackSize = callStack.getSize();
    ScriptHostInterface_t::getHostInterface()->printf("    Call stack          : %i (max = %i)\n", callStackSize, callStackCapacity);
    unsigned int childrenCapacity = children.capacity;
    unsigned int childrenSize = children.getNumStacked();
    ScriptHostInterface_t::getHostInterface()->printf("    Thread stack        : %i (max = %i)\n\n", childrenSize, childrenCapacity);
}

char* Process_t::resolveVirtualCodeAddr(unsigned int address)
{
    for (VMImageInfo_t* image = code; image; image = image->next)
        if (image->base <= address && image->base + image->segment.size() > address)
            return image->segment.start + (address - image->base);
    ModuleDebugBreak();
}

const char* Process_t::getStringFromIndex(unsigned short index)
{
    return code->getCommonString(index);
}

void Process_t::stackCurrentStateName()
{
    OpaqueType_t* object = factory.produceOpaqueObject("String", 0);
    object->setStringValue(state.name);
    stack.push().copyOpaque(object);
    object->dispose();
}

void Process_t::stackCurrentEventName()
{
    OpaqueType_t* object = factory.produceOpaqueObject("String", 0);
    object->setStringValue(currentEventName);
    stack.push().copyOpaque(object);
    object->dispose();
}

const char* Process_t::getHostObjectName()
{
    return ScriptHostInterface_t::getHostInterface()->getNameForHostObject(geomRef);
}

StackData_t& Process_t::getLocalOrStateVar(unsigned short index)
{
    if (index & FrameRelative)
        return stack.entries[cpu.frame + (short)index];
    return states.entries[(unsigned short)~(index | FrameRelative)];
}

#include "engine/SDL_Shared/vm_image_info.inl"

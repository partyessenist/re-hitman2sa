#pragma inline_depth(4)
#include "engine/system/module_operators.h"
#include "vm_image_info.h"
#include "engine/SDL_Engine/scriptvm.h"
#include "engine/SDL_Engine/hostdeif.h"
#include "engine/SDL_Shared/serialize.h"
#include "engine/SDL_Engine/runtime_signature.h"
#include "engine/SDL_Shared/hostinterface.h"
#include "engine/system/module_debug.h"
#include <string.h>
#include <stdio.h>

void VMImageInfo_t::RunTimeSegment_t::initSharedSegment(char* data, unsigned int bytes)
{
    start = data;
    end = data + bytes;
}

void VMImageInfo_t::RunTimeSegment_t::initSharedSegment(RunTimeSegment_t& other)
{
    start = other.start;
    end = other.end;
    name = other.name;
}

inline void VMImageInfo_t::RunTimeSegment_t::load(char* data, int bytes)
{
    if (data)
    {
        start = new char[bytes];
        memcpy(start, data, bytes);
        end = start + bytes;
    }
    else
        start = end = 0;
}

unsigned int VMImageInfo_t::RunTimeSegment_t::size()
{
    return end - start;
}

inline int VMImageInfo_t::RunTimeSegment_t::save(char* data, int capacity)
{
    int bytes = end - start;
    if (capacity < bytes)
        ModuleDebugBreak();
    memcpy(data, start, bytes);
    return bytes;
}

void VMImageInfo_t::RunTimeSegment_t::allocSegment(unsigned int bytes)
{
    ++bytes;
    start = new char[bytes];
    end = start + bytes;
}

void VMImageInfo_t::RunTimeSegment_t::fillSubSegment(char* data, unsigned int offset, unsigned int bytes)
{
    if (start + offset + bytes < end)
        memcpy(start + offset, data, bytes);
    else
        ModuleDebugBreak();
}

void VMImageInfo_t::MasterStateRecord_t::initializeFromBlock(char* block)
{
    unsigned int* header = reinterpret_cast<unsigned int*>(block);
    base = header[1];
    count = header[2];
    handlerBase = header[3];
    handlerCount = header[4];
    unsigned int size = header[6];
    // The parallel arrays take 14 bytes per state plus four per handler.
    const unsigned int pos = 7 * sizeof(unsigned int);
    addresses = reinterpret_cast<int*>(block + pos);
    handlers = reinterpret_cast<unsigned int*>(block + pos + 4 * count);
    handlerOffsets = reinterpret_cast<unsigned int*>(block + pos + 8 * count);
    names = reinterpret_cast<unsigned short*>(block + pos + 8 * count + 4 * handlerCount);
    offsets = reinterpret_cast<unsigned short*>(block + pos + 10 * count + 4 * handlerCount);
    parents = reinterpret_cast<unsigned short*>(block + pos + 12 * count + 4 * handlerCount);
    records = block + pos + 14 * count + 4 * handlerCount;
    handlerBlocks = block + pos + 14 * count + 4 * handlerCount + size;
}

void VMImageInfo_t::MasterStateRecord_t::createStateVars(
    Process_t* process, VMImageInfo_t* image, StateInitTable_t& table, DynamicStackData_t& stack)
{
    for (unsigned int i = 0; i < table.count; ++i)
    {
        const char* name = image->getCommonString(table.names[i]);
        RunTimeTypeLibrary_t::RunTimeTypeEntry_t* type = RunTimeTypeLibrary_t::getInstance()->lookupType(name);
        if (type)
        {
            if (type->factory)
            {
                OpaqueType_t* object = process->produceOpaqueObject(name, 0);
                stack.push().copyOpaque(object);
                object->dispose();
            }
            else if (type->importTypeName() && !stricmp(type->importTypeName(), "float"))
            {
                StackData_t& value = stack.push();
                value.number = 0.0f;
                value.type = StackData_t::Real;
            }
            else
                stack.push().setInt(0);
        }
        else
        {
            OpaqueType_t* object = process->produceOpaqueUserTypeObject(name);
            stack.push().copyOpaque(object);
            object->dispose();
        }
    }
}

bool VMImageInfo_t::MasterStateRecord_t::findInitAndBackupStateInits(
    DynamicStack_t<unsigned short>& backup, DynamicStack_t<unsigned short>& init, VMImageInfo_t* image,
    int address, int previous, unsigned short index, unsigned short prior)
{
    MasterStateRecord_t& table = image->states;
    unsigned short cur = prior;
    while (cur != 0xffff)
    {
        if (table.addresses[cur] == address)
            return true;
        backup.push(cur);
        cur = table.parents[cur];
    }
    cur = index;
    while (cur != 0xffff)
    {
        if (table.addresses[cur] == previous)
        {
            backup.reset(0);
            return true;
        }
        unsigned int common = backup.indexOf(cur);
        if (common != (unsigned int)-1)
        {
            backup.removeRange(common, backup.getNumStacked() - common);
            return true;
        }
        init.push(cur);
        cur = table.parents[cur];
    }
    return false;
}

void VMImageInfo_t::MasterStateRecord_t::updateStateVars(
    Process_t* process, int address, int previous, DynamicStackData_t& stack, VMImageInfo_t* image,
    VMImageInfo_t* owner, unsigned short index, unsigned short prior)
{
    StateInitTable_t table;
    DynamicStack_t<unsigned short> init(10);
    if (owner == image)
    {
        // For a transition within one image, keep variables belonging
        // to the nearest common ancestor and its parents.
        const MasterStateRecord_t& states = owner->states;
        DynamicStack_t<unsigned short> backup(10);
        if (findInitAndBackupStateInits(backup, init, owner, address, previous, index, prior))
        {
            table.count = 0;
            while (backup.getNumStacked())
                table.count += reinterpret_cast<VariableInfo*>(
                    states.records + states.offsets[backup.pop()])->count;
            if (table.count)
                stack.removeRange(stack.getSize() - table.count, table.count);
        }
        else
            stack.flush();

        while (init.getNumStacked())
        {
            table.count = reinterpret_cast<VariableInfo*>(states.records + states.offsets[init.peek()])->count;
            if (table.count)
            {
                table.names = reinterpret_cast<VariableInfo*>(states.records + states.offsets[init.peek()])->names;
                createStateVars(process, owner, table, stack);
            }
            init.pop();
        }
    }
    else
    {
        // Crossing image boundaries rebuilds the destination path from its root.
        const MasterStateRecord_t& states = image->states;
        stack.flush();
        while (index != 0xffff)
        {
            init.push(index);
            index = states.parents[index];
        }

        while (init.getNumStacked())
        {
            table.count = reinterpret_cast<VariableInfo*>(states.records + states.offsets[init.peek()])->count;
            if (table.count)
            {
                table.names = reinterpret_cast<VariableInfo*>(states.records + states.offsets[init.peek()])->names;
                createStateVars(process, image, table, stack);
            }
            init.pop();
        }
    }
}

bool VMImageInfo_t::MasterStateRecord_t::initStateContext(
    Process_t* process, int address, StateContext_t& state, VMImageInfo_t* image, DynamicStackData_t& stack)
{
    for (; image; image = image->next)
    {
        MasterStateRecord_t& table = image->states;
        if ((unsigned int)address >= table.base)
        {
            for (unsigned int i = 0; i < table.count; ++i)
            {
                if (table.addresses[i] == address)
                {
                    updateStateVars(process, address, state.address, stack, image, state.image, i, state.index);
                    state.index = i;
                    state.address = address;
                    state.name = image->getCommonString(table.names[i]);
                    unsigned short offset = table.offsets[i];
                    state.count = *reinterpret_cast<unsigned short*>(table.records + offset);
                    if (state.count)
                        state.entries = table.records + offset + 2;
                    else
                        state.entries = 0;
                    image->configureEventHandler(state.handler, table.handlers[i], image);
                    state.defaultHandler = state.handler.getHandlerForEvent("UnknownEvent");
                    state.image = image;
                    return true;
                }
            }
        }
    }
    return false;
}

void VMImageInfo_t::configureEventHandler(EventHandler_t& handler, unsigned int id, VMImageInfo_t* image)
{
    // A lower handler ID triggers a diagnostic without advancing the chain.
    while (image)
    {
        MasterStateRecord_t& table = image->states;
        if (id >= table.handlerBase)
        {
            if (id - table.handlerBase < table.handlerCount)
            {
                handler.initializeFromBlock(table.handlerBlock(id - table.handlerBase), image);
                return;
            }
            image = image->next;
        }
        else
            ModuleDebugBreak();
    }
    ModuleDebugBreak();
}

void VMImageInfo_t::VirtualFunctionTable_t::initializeFromBlock(char* block)
{
    count = *reinterpret_cast<unsigned int*>(block);
    addresses = reinterpret_cast<int*>(block + 4);
}

unsigned int VMImageInfo_t::EventHandler_t::getHandlerForEvent(const char* name)
{
    for (int i = 0; i < count; ++i)
        if (!stricmp(image->getEventName(names[i]), name))
            return addresses[i];
    return -1;
}

void VMImageInfo_t::EventHandler_t::initializeFromBlock(char* block, VMImageInfo_t* owner)
{
    image = owner;
    rethrowAddress = *reinterpret_cast<unsigned int*>(block);
    count = *reinterpret_cast<unsigned short*>(block + 4);
    names = reinterpret_cast<unsigned short*>(block + 6);
    addresses = reinterpret_cast<unsigned int*>(block + 6 + 2 * (count + (count % 2 == 0)));
}

#include "vm_image_info.inl"

VMImageInfo_t::~VMImageInfo_t()
{
    if (block)
    {
        delete[] block;
        block = 0;
    }
}

void VMImageInfo_t::constructProcessData(Process_t* process, SdlHostDataExchange_t* host)
{
    process->data.allocSegment(getDataSegSize());
    unsigned int offset = 0;
    copyAndInitDataSegment(process, offset, host);
    ++processCount;
}

unsigned int VMImageInfo_t::getDataSegSize()
{
    unsigned int result = data.size();
    if (next)
        result += next->getDataSegSize();
    return result;
}

void VMImageInfo_t::destructProcessData(Process_t* process)
{
    cleanupAndFreeDataSegment(process);
    if (!--processCount)
        cleanup();
}

void VMImageInfo_t::initNewStateContext(Process_t* process, int address, StateContext_t& state,
                                        DynamicStackData_t& stack)
{
    if (!states.initStateContext(process, address, state, this, stack))
        ModuleDebugBreak();
}

void VMImageInfo_t::cleanup() {}

// SLUS 0x3635e0..0x3636c8. The record is already packed in the image.
inline unsigned int VMImageInfo_t::OpaqueHandleOffset_t::serialSize()
{
    return sizeof(offset) + sizeof(name);
}

inline void VMImageInfo_t::OpaqueHandleOffset_t::toSerial(SerialInfo_t& output)
{
    output.saveuint32(offset);
    output.saveuint16(name);
}

inline void VMImageInfo_t::OpaqueHandleOffset_t::fromSerial(SerialInfo_t& input)
{
    input.loaduint32(offset);
    input.loaduint16(name);
}

inline OpaqueType_t*& VMImageInfo_t::OpaqueHandleOffset_t::object(Process_t* process) const
{
    return *reinterpret_cast<OpaqueType_t**>(process->data.start + offset);
}

void VMImageInfo_t::cleanupAndFreeDataSegment(Process_t* process)
{
    unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(userHandles));
    OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(userHandles) + 4);
    for (unsigned int i = 0; i < count; ++i)
    {
        OpaqueHandleOffset_t& item = entry[i];
        process->consumeOpaqueUserTypeObject(item.object(process));
    }

    count = *reinterpret_cast<unsigned int*>(getBlockData(opaqueHandles));
    entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(opaqueHandles) + 4);
    for (unsigned int n = 0; n < count; ++n)
    {
        OpaqueHandleOffset_t& item = entry[n];
        process->consumeOpaqueObject(item.object(process));
    }
    delete[] process->data.start;
}

void VMImageInfo_t::copyAndInitDataSegment(Process_t* process, unsigned int& offset, SdlHostDataExchange_t* host)
{
    if (next)
        next->copyAndInitDataSegment(process, offset, host);
    process->data.fillSubSegment(data.start, offset, data.size());
    offset += data.size();
    if (!host)
        return;

    {
        unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(userHandles));
        OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(userHandles) + 4);
        for (unsigned int i = 0; i < count; ++i)
        {
            if (verifyDataAddr(entry[i].offset))
            {
                const char* name = getCommonString(entry[i].name);
                if (!process->code->getUserTypeSignature(name))
                {
                    char message[100];
                    ScriptHostInterface_t::getHostInterface()->sprintf(
                        message, "Unable to produce required user type '%s'\n", name);
                    ScriptHostInterface_t::getHostInterface()->printf(message);
                }
                *reinterpret_cast<OpaqueType_t**>(process->data.start + entry[i].offset) =
                    process->produceOpaqueUserTypeObject(name);
            }
            else
                ModuleDebugBreak();
        }
    }

    {
        unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(opaqueHandles));
        OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(opaqueHandles) + 4);
        for (unsigned int i = 0; i < count; ++i)
        {
            if (verifyDataAddr(entry[i].offset))
            {
                const char* name = getCommonString(entry[i].name);
                istring type(name);
                *reinterpret_cast<OpaqueType_t**>(process->data.start + entry[i].offset) =
                    static_cast<OpaqueType_t*>(host->getExportSymbolOpaqueNif(name, type, &process->factory));
            }
            else
                ModuleDebugBreak();
        }
    }
}

void VMImageInfo_t::collectDataSegOpaqueInfo(Process_t* process, OpaqueObjectSerialBuffer_t& buffer)
{
    if (next)
        next->collectDataSegOpaqueInfo(process, buffer);
    {
        unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(userHandles));
        OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(userHandles) + 4);
        for (unsigned int i = 0; i < count; ++i)
        {
            buffer.addUniqueName(getCommonString(entry[i].name));
            entry[i].object(process)->collectOpaqueInfo(buffer);
            buffer.addUniqueOpaqueObject(entry[i].object(process));
        }
    }

    {
        unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(opaqueHandles));
        OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(opaqueHandles) + 4);
        for (unsigned int i = 0; i < count; ++i)
        {
            buffer.addUniqueName(getCommonString(entry[i].name));
            entry[i].object(process)->collectOpaqueInfo(buffer);
            buffer.addUniqueOpaqueObject(entry[i].object(process));
        }
    }
}

void VMImageInfo_t::toSerialDataSeg(SerialInfo_t& serial, Process_t* process, OpaqueObjectSerialBuffer_t& buffer)
{
    if (next)
        next->toSerialDataSeg(serial, process, buffer);
    unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(userHandles));
    OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(userHandles) + 4);
    for (unsigned int i = 0; i < count; ++i)
    {
        OpaqueHandleOffset_t& item = entry[i];
        serial.saveuint32(buffer.getOpaqueObjectIndex(item.object(process)));
    }

    count = *reinterpret_cast<unsigned int*>(getBlockData(opaqueHandles));
    entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(opaqueHandles) + 4);
    for (unsigned int n = 0; n < count; ++n)
    {
        OpaqueHandleOffset_t& item = entry[n];
        serial.saveuint32(buffer.getOpaqueObjectIndex(item.object(process)));
    }
}

void VMImageInfo_t::fromSerialDataSeg(SerialInfo_t& serial, Process_t* process, OpaqueObjectSerialBuffer_t& buffer)
{
    if (next)
        next->fromSerialDataSeg(serial, process, buffer);
    {
        unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(userHandles));
        OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(userHandles) + 4);
        for (unsigned int i = 0; i < count; ++i)
        {
            unsigned int index;
            serial.loaduint32(index);
            *reinterpret_cast<OpaqueType_t**>(process->data.start + entry[i].offset) = buffer.getOpaqueObject(index);
        }
    }

    {
        unsigned int count = *reinterpret_cast<unsigned int*>(getBlockData(opaqueHandles));
        OpaqueHandleOffset_t* entry = reinterpret_cast<OpaqueHandleOffset_t*>(getBlockData(opaqueHandles) + 4);
        for (unsigned int i = 0; i < count; ++i)
        {
            unsigned int index;
            serial.loaduint32(index);
            *reinterpret_cast<OpaqueType_t**>(process->data.start + entry[i].offset) = buffer.getOpaqueObject(index);
        }
    }
}

bool VMImageInfo_t::verifyDataAddr(unsigned int address)
{
    VMImageInfo_t* image = this;
    do
    {
        if (image->dataBase <= address && image->dataBase + image->data.size() > address)
            return true;
        image = image->next;
    } while (image);
    return false;
}

char* VMImageInfo_t::ppoImageName()
{
    return block;
}

inline char* VMImageInfo_t::ppoInheritedImageName()
{
    return block + inheritedNameOffset;
}

char* VMImageInfo_t::getBlockData(unsigned int offset)
{
    return block + offset;
}

void VMImageInfo_t::fromDisk(SerialInfo_t& serial)
{
    unsigned int typeName;
    unsigned int count;
    serial.rewind(0);
    unsigned int imageSize;
    float version;
    serial.loaduint32(imageSize);
    serial.loadfloat(version);
    if (version != 1.0f)
    {
        char message[128];
        ScriptHostInterface_t::getHostInterface()->sprintf(
            message, "Stop! Invalid .ppo version loaded (v.%f) -- expects v.%f", version, 1.0);
        ModuleDebugBreak();
    }

    serial.loaduint32(creation.packedDate);
    serial.loaduint32(creation.packedTime);
    serial.loaduint16(unknown_000c);
    serial.loaduint16(unknown_000e);
    serial.loaduint16(unknown_0010);
    serial.loaduint16(unknown_0012);
    serial.loadvoiddata((char*)&creationDigest, sizeof(creationDigest));
    serial.loadvoiddata((char*)&unknown_0024, sizeof(unknown_0024));
    serial.loaduint32(entry);
    serial.loaduint32(eventDataOffset);
    serial.loaduint32(eventResultOffset);
    serial.loaduint32(unknown_0040);
    serial.loaduint32(base);
    serial.loaduint32(dataBase);
    serial.loaduint32(inheritedNameOffset);
    serial.loaduint32(virtualOffset);
    serial.loaduint32(statesOffset);
    serial.loaduint32(eventsOffset);
    serial.loaduint32(userTypesOffset);
    serial.loaduint32(namesOffset);
    serial.loaduint32(opaqueHandles);
    serial.loaduint32(userHandles);
    serial.loaduint32(unknown_0084);
    serial.loaduint32(dataOffset);
    serial.loaduint32(codeBlockOffset);
    serial.loaduint32(blockSize);
    block = new char[blockSize];
    serial.loadvoiddata(block, blockSize);

    events.initializeFromBlock(getBlockData(eventsOffset));
    userTypes.initializeFromBlock(getBlockData(userTypesOffset));
    names.initializeFromBlock(getBlockData(namesOffset));

    segment.initSharedSegment(getBlockData(codeBlockOffset) + 4, *(unsigned int*)getBlockData(codeBlockOffset));
    unsigned int dataSize = *(unsigned int*)getBlockData(dataOffset);
    data.initSharedSegment(getBlockData(dataOffset) + 4, dataSize);
    states.initializeFromBlock(getBlockData(statesOffset));
    virtualFunctions.initializeFromBlock(getBlockData(virtualOffset));

    serial.loaduint32(signatureCount);
    serial.loaduint32(signatureBase);
    if (signatureCount)
    {
        signatures = new RunTimeSignature_t[signatureCount];
        for (unsigned int i = 0; i < signatureCount; ++i)
        {
            serial.loaduint32(signatures[i].argumentBytes);
            serial.loaduint32(count);
            for (unsigned int j = 0; j < count; ++j)
            {
                serial.loaduint32(typeName);
                // Both platforms resolve the index twice before the registry lookup.
                getEventName(typeName);
                RunTimeSignature_t::RTSignatureElm_t element;
                element.type = RunTimeTypeLibrary_t::getInstance()->lookupType(getEventName(typeName));
                if (!element.type)
                    ModuleDebugBreak();
                signatures[i].elements.push(element);
            }
        }
    }
    checkSanity();
}

// VC6 drops the call if it has already seen the empty definition.
void VMImageInfo_t::checkSanity() {}

unsigned int VMImageInfo_t::getRethrowAddrForEvent(unsigned int address, const char* name)
{
    for (VMImageInfo_t* image = this; image; image = image->next)
    {
        MasterStateRecord_t& table = image->states;
        for (unsigned int i = 0; i < table.handlerCount; ++i)
        {
            if (*reinterpret_cast<unsigned int*>(table.handlerBlock(i)) == address)
            {
                EventHandler_t handler;
                handler.initializeFromBlock(table.handlerBlock(i), image);
                unsigned int result = handler.getHandlerForEvent(name);
                if (result == -1)
                    result = handler.getHandlerForEvent("UnknownEvent");
                return result;
            }
        }
    }
    ModuleDebugBreak();
}

RunTimeSignature_t* VMImageInfo_t::getSignature(unsigned int index)
{
    if (signatureCount && index >= signatureBase && index < signatureBase + signatureCount)
        return &signatures[index - signatureBase];
    if (next)
        return next->getSignature(index);
    return 0;
}

RunTimeSignature_t* VMImageInfo_t::getEventSignature(const char* name)
{
    for (unsigned int i = 0; i < events.count; ++i)
    {
        getCommonString(events.records[i].name);
        if (!stricmp(getCommonString(events.records[i].name), name))
            return getSignature(events.records[i].signature);
    }
    if (next)
        return next->getEventSignature(name);
    return 0;
}

RunTimeSignature_t* VMImageInfo_t::getUserTypeSignature(const char* name)
{
    static bool bDump;
    if (bDump)
        dumpUserTypes();
    RunTimeSignature_t* result = 0;
    for (unsigned int i = 0; i < userTypes.count; ++i)
    {
        if (!stricmp(getCommonString(userTypes.records[i].name), name))
        {
            result = getSignature(userTypes.records[i].signature);
            break;
        }
    }
    if (i >= userTypes.count && next)
        result = next->getUserTypeSignature(name);
    return result;
}

const char* VMImageInfo_t::getCommonString(unsigned short index)
{
    if (names.count && names.base <= index)
        return names.getNameFromIndex(index);
    if (next)
        return next->getCommonString(index);
    ModuleDebugBreak();
}

// SLUS also emits this spelling. The Windows event and type lookups
// share the getEventName entry, including both calls in fromDisk.
inline const char* VMImageInfo_t::getDataTypeName(unsigned short index)
{
    return getCommonString(index);
}

const char* VMImageInfo_t::getEventName(unsigned short index)
{
    return getCommonString(index);
}

inline void VMImageInfo_t::dumpEvents()
{
    printf("Offset = %u\n", events.base);
    printf("Num    = %u\n", events.count);
    for (unsigned int i = 0; i < events.count; ++i)
    {
        const char* name = getCommonString(events.records[i].name);
        RunTimeSignature_t* signature = getEventSignature(name);
        printf("%-30s - %02i (%i symbols)\n", name, events.records[i].signature,
               signature->elements.getNumStacked());
    }
}

void VMImageInfo_t::dumpUserTypes()
{
    char line[512];
    ScriptHostInterface_t::getHostInterface()->sprintf(line, "Offset = %u\n", userTypes.base);
    ScriptHostInterface_t::getHostInterface()->printf(line);
    ScriptHostInterface_t::getHostInterface()->sprintf(line, "Num    = %u\n", userTypes.count);
    ScriptHostInterface_t::getHostInterface()->printf(line);
    for (unsigned int i = 0; i < userTypes.count; ++i)
    {
        unsigned int index = userTypes.records[i].signature;
        ScriptHostInterface_t::getHostInterface()->sprintf(
            line, "%-30s - %02i (%i symbols)\n", "ib", index, 1234);
        ScriptHostInterface_t::getHostInterface()->printf(line);
    }
}

inline void VMImageInfo_t::dumpNames()
{
    char line[1024];
    ScriptHostInterface_t::getHostInterface()->printf("commonStringNameIndex Names:\n");
    ScriptHostInterface_t::getHostInterface()->sprintf(line, "Offset = %u\n", names.base);
    ScriptHostInterface_t::getHostInterface()->printf(line);
    ScriptHostInterface_t::getHostInterface()->sprintf(line, "Num    = %u\n", names.count);
    ScriptHostInterface_t::getHostInterface()->printf(line);
    for (unsigned int i = 0; i < names.count; ++i)
    {
        const char* name = names.strings + names.offsets[i];
        ScriptHostInterface_t::getHostInterface()->sprintf(line, "  %i - '%s'\n", names.base + i, name);
        ScriptHostInterface_t::getHostInterface()->printf(line);
    }
}

void VMImageInfo_t::toSerialCreationId(SerialInfo_t& serial)
{
    serial.savevoiddata((const char*)&creationDigest, sizeof(creationDigest));
    serial.saveuint32(creation.packedDate);
    serial.saveuint32(creation.packedTime);
}

void VMImageInfo_t::fromSerialCompareCreationId(SerialInfo_t& serial)
{
    unsigned char digest[sizeof(creationDigest)];
    serial.loadvoiddata((char*)digest, sizeof(digest));
    if (memcmp(digest, &creationDigest, sizeof(digest)))
        ModuleDebugBreak();
    unsigned int word;
    serial.loaduint32(word);
    if (word != creation.packedDate)
        ModuleDebugBreak();
    serial.loaduint32(word);
    if (word != creation.packedTime)
        ModuleDebugBreak();
}

static const char* sn_noStateName = "<Unable to determine state name>";
static const char* sn_constructName = "<Constructing>";

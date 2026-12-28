#ifndef REH2_VM_IMAGE_INFO_H
#define REH2_VM_IMAGE_INFO_H

#include "engine/system/module_debug.h"
#include "tools/crypto/md5/md5.h"

class RunTimeSignature_t;
class SdlHostDataExchange_t;
struct Process_t;
class OpaqueType_t;
class SerialInfo_t;
class OpaqueObjectSerialBuffer_t;
struct DynamicStackData_t;
template<class T> class DynamicStack_t;

// Partial Windows layout through the signature table.
struct VMImageInfo_t
{
#pragma pack(push, 1)
    struct EventHandler_t
    {
        unsigned int getHandlerForEvent(const char* name);
        void initializeFromBlock(char* block, VMImageInfo_t* owner);

        unsigned int rethrowAddress;
        unsigned short count;
        unsigned short* names;
        unsigned int* addresses;
        VMImageInfo_t* image;
    };

    struct StateContext_t
    {
        StateContext_t()
        {
            address = -1;
            name = "<NoStateAssigned>";
            defaultHandler = -1;
            count = 0;
            entries = 0;
            image = 0;
            index = -1;
        }

        int address;
        EventHandler_t handler;
        const char* name;
        unsigned short count;
        char* entries;
        unsigned int defaultHandler;
        VMImageInfo_t* image;
        unsigned short index;
    };

    struct StateInitTable_t
    {
        unsigned short count;
        unsigned short* names;
    };

    struct OpaqueHandleOffset_t
    {
        unsigned int offset;
        unsigned short name;

        unsigned int serialSize();
        void toSerial(SerialInfo_t&);
        void fromSerial(SerialInfo_t&);
        OpaqueType_t*& object(Process_t*) const;
    };
#pragma pack(pop)

    struct MasterStateRecord_t
    {
        char* handlerBlock(unsigned int i) const { return handlerBlocks + handlerOffsets[i]; }
        void initializeFromBlock(char*);
        bool initStateContext(Process_t*, int, StateContext_t&, VMImageInfo_t*, DynamicStackData_t&);
        void createStateVars(Process_t*, VMImageInfo_t*, StateInitTable_t&, DynamicStackData_t&);
        bool findInitAndBackupStateInits(DynamicStack_t<unsigned short>&, DynamicStack_t<unsigned short>&,
                                         VMImageInfo_t*, int, int, unsigned short, unsigned short);
        // The variable-length record has a count followed by that many
        // common string indices. The name of this packed view is provisional.
        struct VariableInfo
        {
            unsigned short count;
            unsigned short names[1];
        };

        void updateStateVars(Process_t*, int, int, DynamicStackData_t&, VMImageInfo_t*, VMImageInfo_t*,
                             unsigned short, unsigned short);

        unsigned int base;
        unsigned int count;
        unsigned int handlerBase;
        unsigned int handlerCount;
        unsigned int unknown_0010;
        int* addresses;
        unsigned int* handlers;
        unsigned int* handlerOffsets;
        unsigned short* names;
        unsigned short* offsets;
        unsigned short* parents;
        char* records;
        char* handlerBlocks;
    };

    unsigned int getRethrowAddrForEvent(unsigned int address, const char* name);
    void toSerialCreationId(SerialInfo_t&);
    void fromSerialCompareCreationId(SerialInfo_t&);
    void configureEventHandler(EventHandler_t&, unsigned int, VMImageInfo_t*);

    struct VirtualFunctionTable_t
    {
        void initializeFromBlock(char*);
        int getFuncAddr(unsigned short index)
        {
            if (index < count)
                return addresses[index];
            // Windows leaves the result undefined if the break handler returns.
            ModuleDebugBreak();
        }
        bool instantiateAble()
        {
            for (unsigned int i = 0; i < count; ++i)
                if (addresses[i] == -1)
                    return false;
            return true;
        }

        unsigned int count;
        int* addresses;
    };

    int getFuncAddr(unsigned short index);
    VMImageInfo_t()
        : processCount(0), entry(0), eventDataOffset(0), eventResultOffset(0),
          segment("code"), data("data"), blockSize(0), block(0), next(0),
          signatureBase(0), signatureCount(0), signatures(0)
    {
    }
    ~VMImageInfo_t();
    void checkSanity();
    void fromDisk(SerialInfo_t& serial);
    void cleanup();
    unsigned int getDataSegSize();
    char* getBlockData(unsigned int);
    char* ppoImageName();
    char* ppoInheritedImageName();
    bool verifyDataAddr(unsigned int);
    void cleanupAndFreeDataSegment(Process_t*);
    void copyAndInitDataSegment(Process_t*, unsigned int&, SdlHostDataExchange_t*);
    void collectDataSegOpaqueInfo(Process_t*, OpaqueObjectSerialBuffer_t&);
    void toSerialDataSeg(SerialInfo_t&, Process_t*, OpaqueObjectSerialBuffer_t&);
    void fromSerialDataSeg(SerialInfo_t&, Process_t*, OpaqueObjectSerialBuffer_t&);
    void constructProcessData(Process_t*, SdlHostDataExchange_t*);
    void destructProcessData(Process_t*);
    void initNewStateContext(Process_t*, int, StateContext_t&, DynamicStackData_t&);

    struct NameIndex_t
    {
        NameIndex_t() : base(0), unknown_0004(0), count(0), offsets(0), strings(0) {}
        void initializeFromBlock(char* block)
        {
            unsigned int* words = (unsigned int*)block;
            base = words[0];
            count = words[1];
            offsets = words + 2;
            strings = block + 8 + count * sizeof(unsigned int);
        }

        const char* getNameFromIndex(unsigned short index)
        {
            index -= base;
            if (index < count)
                return strings + offsets[index];
            ModuleDebugBreak();
        }

        unsigned int base;
        unsigned int unknown_0004;
        unsigned int count;
        unsigned int* offsets;
        char* strings;
    };

    struct SignatureIndex
    {
        unsigned short name;
        unsigned short signature;
    };

    // Provisional name for the two packed tables with a shared decoding routine.
    struct SignatureTable
    {
        SignatureTable() : base(0), count(0), records(0) {}
        void initializeFromBlock(char* block)
        {
            unsigned int* words = (unsigned int*)block;
            base = words[0];
            count = words[1];
            records = (SignatureIndex*)(words + 2);
        }

        unsigned int base;
        unsigned int count;
        SignatureIndex* records;
    };

    RunTimeSignature_t* getSignature(unsigned int);
    RunTimeSignature_t* getUserTypeSignature(const char*);
    RunTimeSignature_t* getEventSignature(const char*);
    const char* getCommonString(unsigned short);
    const char* getDataTypeName(unsigned short);
    const char* getEventName(unsigned short);
    void dumpEvents();
    void dumpUserTypes();
    void dumpNames();
    bool contains(const char* address) const
    {
        return segment.start <= address && segment.end > address;
    }
    unsigned int codeOffset(const char* address) const
    {
        return base + (address - segment.start);
    }

    unsigned int processCount;
    // Consecutive on disk and in the creation ID stream. Retail PPO dates
    // are 2002-09-17 on Windows and 2002-08-26 on PS2. The grouping and
    // field names are provisional. Keep both word-sized transfers.
    struct CreationWords
    {
        CreationWords() : packedDate(0), packedTime(0) {}
        unsigned int packedDate; // year (16 bits), month, day in memory order
        unsigned int packedTime; // second, minute, hour, zero
    } creation;
    unsigned short unknown_000c;
    unsigned short unknown_000e;
    unsigned short unknown_0010;
    unsigned short unknown_0012;
    MD5_t creationDigest;
    MD5_t unknown_0024;
    struct RunTimeSegment_t
    {
        explicit RunTimeSegment_t(const char* type = 0)
        {
            name = type;
            start = 0;
            end = 0;
        }
        ~RunTimeSegment_t();
        void initSharedSegment(char* data, unsigned int bytes);
        void initSharedSegment(RunTimeSegment_t& other);
        void load(char* data, int bytes);
        unsigned int size();
        int save(char* data, int capacity);
        void allocSegment(unsigned int bytes);
        void fillSubSegment(char* data, unsigned int offset, unsigned int bytes);

        const char* name;
        char* start;
        char* end;
    };

    unsigned int entry;
    unsigned int eventDataOffset;
    unsigned int eventResultOffset;
    unsigned int unknown_0040;
    unsigned int base;
    unsigned int dataBase;
    RunTimeSegment_t segment;
    RunTimeSegment_t data;
    unsigned int inheritedNameOffset;
    unsigned int virtualOffset;
    unsigned int statesOffset;
    unsigned int eventsOffset;
    unsigned int userTypesOffset;
    unsigned int namesOffset;
    unsigned int opaqueHandles;
    unsigned int userHandles;
    unsigned int unknown_0084;
    unsigned int dataOffset;
    unsigned int codeBlockOffset;
    unsigned int blockSize;
    char* block;
    VMImageInfo_t* next;
    NameIndex_t names;  // dumpNames calls this commonStringNameIndex.
    SignatureTable events;
    SignatureTable userTypes;
    MasterStateRecord_t states;
    VirtualFunctionTable_t virtualFunctions;
    unsigned int signatureBase;
    unsigned int signatureCount;
    RunTimeSignature_t* signatures;
};

#ifndef REH2_STACK_EXTERNAL
// Only the nested table method has a standalone SLUS name.
inline int VMImageInfo_t::getFuncAddr(unsigned short index)
{
    return virtualFunctions.getFuncAddr(index);
}
#endif

#endif

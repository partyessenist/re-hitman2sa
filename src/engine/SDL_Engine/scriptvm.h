#ifndef REH2_SCRIPTVM_H
#define REH2_SCRIPTVM_H

#include "engine/SDL_Shared/vm_image_info.h"
#include "scriptevents.h"
#include "engine/SDL_Shared/dynamicarray.h"

// Partial packed Windows views. The PS2 geometry reference and flags
// occur at +0x1c and +0xa2 respectively.
#pragma pack(push, 1)
struct Process_t : ScriptEventFactory_t
{
    struct ProcFactory_t : OpaqueFactory_t
    {
        virtual OpaqueType_t* produceOpaqueObject(const char* type, int value);
        virtual void consumeOpaqueObject(OpaqueType_t*);
        virtual unsigned int typeInfoSerialSize(const char*);
        virtual void typeInfoToSerial(const char*, SerialInfo_t&);
        virtual void typeInfoFromSerial(const char*, SerialInfo_t&);
        virtual OpaqueType_t* produceOpaqueObjectFromSerial(const char*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&);

        ProcFactory_t() : process(0) {}
        Process_t* process;
    };

    struct CPU_State_t
    {
        // Ordinals follow modeNameTable. Mask names are inferred from the
        // accessors, event readiness tests and dumpVMStatus diagnostics.
        enum Mode { Constructing, Running, Sleeping, DelayedSleep, WaitForEvent, WaitForEventTO };
        enum Flag
        {
            ModeMask = 15, Atomic = 0x1000, Scheduled = 0x2000, Terminate = 0x4000, Supervisor = 0x8000
        };

        CPU_State_t() : instruction(0), frame(0), flags(0) {}
        void toSerial(SerialInfo_t&, Process_t*);
        void fromSerial(SerialInfo_t&, Process_t*);
        unsigned short getUInt16AtOffset(int offset);
        int getInt32AtAbsOffset(int address);
        int getInt32AtOffset(int offset);
        int getInt32AtAddr();
        float getFloatAtAddr();
        float getFloatAtOffset(int offset);
        char* getStringAtOffset(int offset);

        unsigned int supervisorFlag() const;
        unsigned int atomicFlag() const;
        void requestRecycle();
        void setAtomicFlag(bool enabled);
        static const char* modeNameTable[];
        unsigned char status() const;
        void setStatus(unsigned char value);
        void setSupervisorFlag(bool enabled)
        {
            if (enabled)
                flags |= Supervisor;
            else
                flags &= ~Supervisor;
        }

        char* instruction;
        unsigned short frame;
        unsigned short flags;
    };

    Process_t(VMImageInfo_t&, SdlHostDataExchange_t*, bool);
    Process_t(Process_t*, int);
    ~Process_t();
    void handleRethrowEventAddr(int address);
    bool handleRethrowEventAddrVirtual(int address);
    void enqueueScriptEvent(ScriptEvent_t*);
    bool isReadyForEventHandling();
    void updateNamedEventStatus(const char*);
    void enableSupervisorState(int address, const char* event);
    void disableSupervisorState();
    void collectStackedOpaqueInfo(DynamicStackData_t&, OpaqueObjectSerialBuffer_t&);
    void collectOpaqueObjectInfo(OpaqueObjectSerialBuffer_t&);
    void toSerialDataStack(SerialInfo_t&, OpaqueObjectSerialBuffer_t&, DynamicStackData_t&);
    void fromSerialDataStack(SerialInfo_t&, OpaqueObjectSerialBuffer_t&, DynamicStackData_t&);
    void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);

    unsigned int& eventResult()
    {
        return *reinterpret_cast<unsigned int*>(data.start + code->eventResultOffset);
    }
    unsigned int getEventResultAddr();
    ProcFactory_t& getFactory() { return factory; }
    void setPriority(short value);
    void setWaitTime(float time);
    void setScheduled(bool enabled);
    char* resolveVirtualFunction(unsigned short index);
    void switchContext(int address);
    void bootstrap();
    void dumpVMStatus();
    void dumpOOUsage() {}
    const char* getStringFromIndex(unsigned short);
    void stackCurrentStateName();
    void stackCurrentEventName();
    const char* getHostObjectName();
    // Inferred operand tags. The high bit selects a stack address.
    // Bit 14 distinguishes a negative frame displacement from a state index.
    enum VariableAddress { LocalOrState = 0x8000, FrameRelative = 0x4000 };
    StackData_t& getLocalOrStateVar(unsigned short);
    unsigned int getCodeAddrOffset(const char* address);
    char* resolveVirtualCodeAddr(unsigned int address);

    unsigned int getAddressOfEventHandlerForEvent(const char* event);
    void verifyDataAddrStrict(unsigned int address);
    unsigned int getEventDataAddr();

    virtual OpaqueType_t* produceOpaqueObject(const char*, int);
    virtual void consumeOpaqueObject(OpaqueType_t*);
    virtual OpaqueType_t* produceOpaqueObjectFromSerial(const char*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ScriptEvent_t* createScriptEvent(const char*);
    virtual void recycle(ScriptEvent_t*);
    virtual const char* getCurrentStateName();
    virtual unsigned int getCurrentIP();

    virtual ScriptEvent_t* createScriptEventFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual OpaqueType_t* produceOpaqueUserTypeObject(const char*);
    virtual void consumeOpaqueUserTypeObject(OpaqueType_t*);

    short priority;
    float waitTime;
    int pendingState;
    const char* waitEvent;
    const char* currentEventName;
    Process_t* parent;
    unsigned int geomRef;
    DynamicStackData_t states;
    DynamicStackData_t stack;
    DynamicStackData_t callStack;
    DynamicStack_t<ScriptEvent_t*> events;
    DynamicStack_t<Process_t*> children;
    VMImageInfo_t::StateContext_t state;
    VMImageInfo_t* code;
    VMImageInfo_t::RunTimeSegment_t data;
    CPU_State_t cpu;
    CPU_State_t savedCpu;
    unsigned char unknown_00a4[8];
    ProcFactory_t factory;
};
#pragma pack(pop)

#ifndef REH2_STACK_EXTERNAL
// The query names and event result field are provisional. Tests consume the masked bits.
inline unsigned int Process_t::CPU_State_t::supervisorFlag() const { return flags & Supervisor; }
inline unsigned int Process_t::CPU_State_t::atomicFlag() const { return flags & Atomic; }
inline void Process_t::CPU_State_t::requestRecycle() { flags |= Terminate; }

inline void Process_t::CPU_State_t::setAtomicFlag(bool enabled)
{
    if (enabled)
        flags |= Supervisor | Atomic;
    else
        flags &= ~(Supervisor | Atomic);
}

inline unsigned char Process_t::CPU_State_t::status() const { return flags & ModeMask; }

inline void Process_t::CPU_State_t::setStatus(unsigned char value)
{
    flags = (flags & static_cast<unsigned short>(~ModeMask)) | (value & ModeMask);
}

inline void Process_t::setWaitTime(float time)
{
    waitTime = time;
}

inline void Process_t::setScheduled(bool enabled)
{
    if (enabled)
        cpu.flags |= CPU_State_t::Scheduled;
    else
        cpu.flags &= ~CPU_State_t::Scheduled;
}

inline unsigned int Process_t::getEventResultAddr()
{
    return reinterpret_cast<unsigned int>(&eventResult());
}

inline char* Process_t::resolveVirtualFunction(unsigned short index)
{
    return resolveVirtualCodeAddr(code->getFuncAddr(index));
}

inline void Process_t::setPriority(short value) { priority = value; }
#endif

#endif

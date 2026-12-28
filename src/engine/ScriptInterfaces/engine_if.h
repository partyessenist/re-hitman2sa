#ifndef REH2_ENGINE_IF_H
#define REH2_ENGINE_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZScriptEngineInterface_t : public OpaqueType_t
{
public:
    typedef void (ZScriptEngineInterface_t::*CallMethod)(OpaqueCallParameters_t&);
    explicit ZScriptEngineInterface_t(int);
    ZScriptEngineInterface_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~ZScriptEngineInterface_t();
    static OpaqueType_t* __fastcall produce(int);
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    static void clean();
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "Engine_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    void buildCMM();
    void cleanCMM();
    void registerCallMethod(CallMethod method);
    void Print(OpaqueCallParameters_t&);
    void GetTime(OpaqueCallParameters_t&);
    void Random(OpaqueCallParameters_t&);
    void Random11(OpaqueCallParameters_t&);
    void GetGlobalInt(OpaqueCallParameters_t&);
    void GetGlobalFloat(OpaqueCallParameters_t&);
    void GetGlobalString(OpaqueCallParameters_t&);
    void SetGlobalInt(OpaqueCallParameters_t&);
    void SetGlobalString(OpaqueCallParameters_t&);
    void SetGlobalFloat(OpaqueCallParameters_t&);
    void GetRegisterZMsg(OpaqueCallParameters_t&);
    void debug1(OpaqueCallParameters_t&);
    void debugDumpCallStack(OpaqueCallParameters_t&);
    void debugGetProcNum(OpaqueCallParameters_t&);
    void int3(OpaqueCallParameters_t&);
    void setBgColor(OpaqueCallParameters_t&);
};

#endif

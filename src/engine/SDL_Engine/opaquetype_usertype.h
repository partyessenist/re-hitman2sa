#ifndef REH2_OPAQUETYPE_USERTYPE_H
#define REH2_OPAQUETYPE_USERTYPE_H

#include "engine/SDL_Shared/opaque_type.h"
#include "engine/SDL_Shared/opaque_factory.h"
#include "engine/system/module_debug.h"
#include "engine/SDL_Shared/dynamicarray.h"

struct Process_t;
class RunTimeSignature_t;

class OpaqueUserType_t : public OpaqueType_t
{
public:
    typedef void (OpaqueUserType_t::*CallMethod)(OpaqueCallParameters_t&);
    explicit OpaqueUserType_t(int value);
    OpaqueUserType_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~OpaqueUserType_t();
    virtual void consume(OpaqueType_t* object) { delete object; }
    virtual unsigned int serialSize()
    {
        ModuleDebugBreak();
        return 0;
    }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);
    virtual OpaqueType_t* copy()
    {
        ModuleDebugBreak();
        return 0;
    }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "Opaque UserType"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void initialize(RunTimeSignature_t*, Process_t*);
    static OpaqueUserType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);

    static void clean();

private:
    void cleanStack();
    void buildCMM();
    static void cleanCMM();
    void registerCallMethod(CallMethod);
    void stackIdx(OpaqueCallParameters_t&);
    void assignIdxConst(OpaqueCallParameters_t&);
    void explodedAssign(OpaqueCallParameters_t&);

protected:
    DynamicStackData_t data;
};

DECLARE_OPAQUE_FACTORY(OpaqueUserTypeFactory_t);

// Provisional Windows helper also called by OpaqueUserTypeFactory_t.
inline OpaqueUserType_t* __fastcall NewUserType(unsigned int count)
{
    return new OpaqueUserType_t(count);
}

inline OpaqueType_t* OpaqueUserTypeFactory_t::produceOpaqueObject(const char*, int value)
{
    return NewUserType(value);
}

inline DEFINE_FACTORY_CONSUME(OpaqueUserTypeFactory_t)

#endif

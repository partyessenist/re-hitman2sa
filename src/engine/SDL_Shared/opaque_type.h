#ifndef REH2_OPAQUETYPE_H
#define REH2_OPAQUETYPE_H

#include "engine/zstl/string"

class SerialInfo_t;
class OpaqueType_t;
struct OpaqueObjectOSerialBufferData_t;

class OpaqueObjectSerialBuffer_t
{
public:
    explicit OpaqueObjectSerialBuffer_t(unsigned int count);
    ~OpaqueObjectSerialBuffer_t();
    virtual unsigned int addUniqueName(const char* name);
    unsigned int getNameIndex(const char* name, bool required);
    const char* getName(unsigned int index);
    unsigned int getNameSize();
    unsigned int addUniqueOpaqueObject(OpaqueType_t* object);
    int getOpaqueObjectIndex(OpaqueType_t* object);
    OpaqueType_t* getOpaqueObject(unsigned int index);
    unsigned int getOpaqueTypeSize();
    unsigned int serialSize();
    void toSerial(SerialInfo_t& serial);
    void fromSerial(SerialInfo_t& serial);

private:
    OpaqueType_t* produceOpaqueFromSerial(const char* name, SerialInfo_t& serial);
    OpaqueObjectOSerialBufferData_t* data;
};

class OpaqueFactory_t;
class FixedStack_t;

class OpaqueCallParameters_t
{
public:
    OpaqueCallParameters_t(const char* function, FixedStack_t& args, FixedStack_t& result,
                           OpaqueFactory_t& owner, unsigned short index);

    explicit OpaqueCallParameters_t(FixedStack_t& args)
        : name(0), input(&args), output(&args), factory(0), method(0xffff) {}

    const char* name;
    FixedStack_t* input;
    FixedStack_t* output;
    OpaqueFactory_t* factory;
    unsigned short method;
};

#ifndef REH2_STACK_EXTERNAL
inline OpaqueCallParameters_t::OpaqueCallParameters_t(const char* function, FixedStack_t& args, FixedStack_t& result,
    OpaqueFactory_t& owner, unsigned short index)
    : name(function), input(&args), output(&result), factory(&owner), method(index) {}
#endif

class AppendStack_t;
class OpaqueMethodList_t;

// The interfaces follow the PS2 tables. Result types without Windows
// callers and the layout beyond the observed fields remain provisional.
class OpaqueType_t
{
public:
    typedef void (OpaqueType_t::*CallMethod)(OpaqueCallParameters_t&);

    OpaqueType_t() : refCount(1), factory(0) {}
    OpaqueType_t(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    void setFactory(OpaqueFactory_t* owner) { factory = owner; }
    virtual ~OpaqueType_t() {}
    virtual void consume(OpaqueType_t*) = 0;
    virtual unsigned int serialSize() = 0;
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void convertTo(const char*, AppendStack_t&) = 0;
    virtual void addMethodDefinitions(OpaqueMethodList_t&);
    virtual OpaqueType_t* copy() = 0;
    virtual OpaqueType_t* referenceCopy() { ++refCount; return this; }
    virtual void dispose();
    virtual bool getStringValue(istring&) = 0;
    virtual bool setStringValue(const char*) = 0;
    virtual const char* getConstStringValue();
    virtual const char* getTypeName() = 0;
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual int getRefCount() { return refCount; }
    virtual void reportRoofError(const char*);

private:
    void registerCallMethod(CallMethod method);
    unsigned int refCount;
    // ProcFactory_t supplies this pointer when creating a user object.
    OpaqueFactory_t* factory;
};

#endif

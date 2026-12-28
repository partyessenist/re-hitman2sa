#ifndef REH2_OPAQUE_FACTORY_H
#define REH2_OPAQUE_FACTORY_H

class OpaqueType_t;
class SerialInfo_t;
class OpaqueObjectSerialBuffer_t;

class OpaqueFactory_t
{
public:
    virtual OpaqueType_t* produceOpaqueObject(const char* type, int value) = 0;
    virtual void consumeOpaqueObject(OpaqueType_t*) = 0;
    virtual unsigned int typeInfoSerialSize(const char*) = 0;
    virtual void typeInfoToSerial(const char*, SerialInfo_t&) = 0;
    virtual void typeInfoFromSerial(const char*, SerialInfo_t&) = 0;
    virtual OpaqueType_t* produceOpaqueObjectFromSerial(const char*, SerialInfo_t&, OpaqueObjectSerialBuffer_t&) = 0;
};

#define DECLARE_OPAQUE_FACTORY(Owner)                                             \
    class Owner : public OpaqueFactory_t                                          \
    {                                                                             \
    public:                                                                       \
        virtual OpaqueType_t* produceOpaqueObject(const char* type, int value);   \
        virtual void consumeOpaqueObject(OpaqueType_t* object);                   \
        virtual unsigned int typeInfoSerialSize(const char* type);                \
        virtual void typeInfoToSerial(const char* type, SerialInfo_t& serial);    \
        virtual void typeInfoFromSerial(const char* type, SerialInfo_t& serial);  \
        virtual OpaqueType_t* produceOpaqueObjectFromSerial(const char* type,     \
            SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer);            \
    }

#define DEFINE_FACTORY_CONSUME(Owner)                                     \
    void Owner::consumeOpaqueObject(OpaqueType_t* object)                 \
    {                                                                     \
        object->dispose();                                                \
    }

#endif

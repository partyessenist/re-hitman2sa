#ifndef REH2_RUNTIME_TYPELIB_H
#define REH2_RUNTIME_TYPELIB_H

#include "opaque_factory.h"
#include "engine/zstl/string"
#include "engine/zstl/map"
#include "tools/crypto/md5/md5.h"

namespace SDL
{
    template<class Key, class T, int Mode> class Map : public zstd::map<Key, T> {};

    template<class T>
    inline void clearOwnedMap(T& entries)
    {
        for (typename T::iterator i = entries.begin(); i != entries.end(); i++)
            delete i->second;
        entries.clear();
    }
}

class OpaqueType_t;
class SerialInfo_t;
class OpaqueObjectSerialBuffer_t;

class StackData_t;

// SLUS typeUsageString labels all six TypeUsage_t values. Enumerator
// spellings and the TypeContext_t names remain inferred.
enum TypeUsage_t
{
    UsageObject = 0,
    UsageContainer = 1,
    UsageHandle = 2,
    UsageValue = 3,
    UsageOpaque = 4,
    UsageOpaqueNif = 5
};
enum TypeContext_t { ContextHandle = 0, ContextSingleton = 1, ContextValue = 2 };

#pragma pack(push, 1)
class RunTimeTypeLibrary_t
{
public:
    struct HandleInfo_t
    {
        HandleInfo_t(const char* type, const char* imported, const char* a, const char* b)
        {
            if (type)
                field3 = type;
            if (imported)
                importName = imported;
            if (a)
            {
                field1 = ",";
                field1 += a;
                field1 += ",";
            }
            if (b)
            {
                field2 = ",";
                field2 += b;
                field2 += ",";
            }
        }

        unsigned int serialSize();
        void toSerial(SerialInfo_t& serial);
        void fromSerial(SerialInfo_t& serial);

        // Stream order is known. The first two strings hold comma-delimited lists.
        istring field1;
        istring field2;
        istring field3;
        istring importName;
    };

    struct RunTimeTypeEntry_t
    {
        RunTimeTypeEntry_t() : handle(0) {}

        RunTimeTypeEntry_t(istring& key, HandleInfo_t* info, TypeUsage_t kind,
                           unsigned int bytes, unsigned int mask, OpaqueFactory_t* source, TypeContext_t where)
            : name(key), usage(kind), context(where), valueBytes(bytes),
              factory(source), typeMask(mask), handle(info) {}
        RunTimeTypeEntry_t(istring& key, HandleInfo_t* info)
            : name(key), usage(UsageHandle), context(ContextHandle), valueBytes(4),
              factory(0), typeMask(1), handle(info) {}
        ~RunTimeTypeEntry_t()
        {
            if (handle)
                delete handle;
        }
        virtual void initStackData(StackData_t&, OpaqueFactory_t*);
        const char* importTypeName();
        unsigned int serialSize();
        void toSerial(SerialInfo_t& serial);
        unsigned int signaturesSerialSize();
        void signaturesToSerial(SerialInfo_t& serial);
        void signaturesFromSerial(const istring& type, OpaqueFactory_t* source, SerialInfo_t& serial);
        void fromSerial(SerialInfo_t& serial);
        int memUsage(bool includeSelf);

        istring name;
        TypeUsage_t usage;
        TypeContext_t context;
        unsigned int valueBytes;
        OpaqueFactory_t* factory;
        unsigned int typeMask;
        HandleInfo_t* handle;
    };

    RunTimeTypeLibrary_t();
    ~RunTimeTypeLibrary_t();
    static RunTimeTypeLibrary_t* produce();
    static void consume();
    static RunTimeTypeLibrary_t* __cdecl getInstance();
    RunTimeTypeEntry_t* lookupType(const char* name);
    void addNewType(istring name, const char*, const char*, const char*, TypeUsage_t,
                    unsigned int, unsigned int, OpaqueFactory_t*);
    void addNifType(istring name, const char*, unsigned int, unsigned int,
                    OpaqueFactory_t*, TypeContext_t);
    void addNewHandle(istring name, const char*, const char*, const char*, const char*);
    unsigned int serialSize();
    void toSerial(SerialInfo_t& serial);
    int indexOf(RunTimeTypeEntry_t* type, unsigned int mask);

    RunTimeTypeEntry_t* lookupTypeByIndex(int index)
    {
        for (TypeMap::iterator i = types.begin(); i != types.end() && index >= 0; i++)
        {
            if (!index)
                return i->second;
            --index;
        }
        return 0;
    }

    const char* typeUsageString(TypeUsage_t usage);
    void dump();
    unsigned int getNumTypes() { return types.size(); }

    const char* getTypeNameFromIndex(unsigned int index)
    {
        if (index >= types.size())
            return 0;
        TypeMap::iterator i = types.begin();
        while (index--)
            i++;
        return i->first.c_str();
    }

private:
    friend class ZScriptDll;
    static RunTimeTypeLibrary_t* m_pCurrentInstance;
    typedef SDL::Map<istring, RunTimeTypeEntry_t*, 0> TypeMap;
    bool digestValid;
    TypeMap types;
    MD5_t digest;
};
#pragma pack(pop)

#endif

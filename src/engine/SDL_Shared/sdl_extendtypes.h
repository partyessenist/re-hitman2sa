#ifndef REH2_SDL_EXTENDTYPES_H
#define REH2_SDL_EXTENDTYPES_H

#include "opaque_type.h"
#include "engine/target.h"
#include "engine/system/debugbreak.h"

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

struct Process_t;

class StackData_t
{
public:
    enum { Empty, Integer, Real, CodeAddress, Opaque };
#ifndef REH2_STACK_EXTERNAL
    StackData_t() : value(0), type(Empty) {}
#else
    StackData_t();
#endif

    StackData_t& operator=(StackData_t& other)
    {
        if (&other != this)
        {
            if (type == Opaque)
                object->dispose();
            if (other.type != Opaque)
                value = other.value;
            else
                object = other.object->referenceCopy();
            type = other.type;
        }
        return *this;
    }

    void cleanup(bool release = true)
    {
        if (release && type == Opaque)
            object->dispose();
        type = Empty;
    }

    void copyOpaqueFlat(OpaqueType_t* source)
    {
        if (type != Empty)
        {
            if (type != Opaque)
                return;
            object->dispose();
        }
        object = source;
        type = Opaque;
    }

    void copyOpaque(OpaqueType_t* source)
    {
        if (type != Empty)
        {
            if (type != Opaque)
                return;
            object->dispose();
        }
        object = source->referenceCopy();
        type = Opaque;
    }

    void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&, Process_t*);
    void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&, Process_t*);

    const char* getConstStringValue()
    {
        switch (type)
        {
        case CodeAddress:
            return address;
        case Opaque:
            return object->getConstStringValue();
        default:
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }
    }

    unsigned int getType() const;
    OpaqueType_t* copyOpaqueReference() const;
    const int& integerValue() const;
    const float& realValue() const;
    void addInteger(const int&);
    void addReal(const float&);
    void multiplyInteger(const int&);
    void divideInteger(const int&);
    void multiplyReal(const float&);
    void divideReal(const float&);
    void copyInteger(const int&);
    void copyReal(const float&);

    // The explicit getter skips the tag check used by numeric conversions.
    float getFloat() const { return number; }

    void setFloat(const float& n)
    {
        number = n;
        type = Real;
    }

    void checkType(unsigned int expected)
    {
        if (type != Empty && type != expected)
        {
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
        }
    }

    operator float()
    {
        checkType(Real);
        return number;
    }

    operator int();

    StackData_t& operator=(int n)
    {
        checkType(Integer);
        type = Integer;
        value = n;
        return *this;
    }

    StackData_t& operator=(float n)
    {
        checkType(Real);
        type = Real;
        number = n;
        return *this;
    }

    void setInt(int n)
    {
        value = n;
        type = Integer;
    }

    union
    {
        int value;
        float number;
        const char* address;
        OpaqueType_t* object;
    };
    unsigned char type;
};

#ifndef REH2_STACK_EXTERNAL
inline StackData_t::operator int()
{
    checkType(Integer);
    return value;
}
#endif

#ifndef REH2_STACK_EXTERNAL
// Accessor names are provisional. The two raw numeric references fold together.
inline unsigned int StackData_t::getType() const { return type; }
inline OpaqueType_t* StackData_t::copyOpaqueReference() const { return object->referenceCopy(); }
inline const int& StackData_t::integerValue() const { return value; }
inline const float& StackData_t::realValue() const { return number; }

inline void StackData_t::addInteger(const int& n)
{
    switch (type)
    {
    case Empty:
        value = n;
        type = Integer;
        break;
    case Integer:
        value += n;
        break;
    default:
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
}

inline void StackData_t::addReal(const float& n)
{
    switch (type)
    {
    case Empty:
        setFloat(n);
        break;
    case Real:
        number += n;
        break;
    default:
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
}

// The other arithmetic and copy names remain provisional.
inline void StackData_t::multiplyInteger(const int& n) { value *= n; }
inline void StackData_t::divideInteger(const int& n) { value /= n; }
inline void StackData_t::multiplyReal(const float& n) { number *= n; }
inline void StackData_t::divideReal(const float& n) { number /= n; }
inline void StackData_t::copyInteger(const int& n) { setInt(n); }
inline void StackData_t::copyReal(const float& n) { setFloat(n); }
#endif

#endif

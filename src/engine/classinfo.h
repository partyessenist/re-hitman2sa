#ifndef REH2_CLASS_INFO_H
#define REH2_CLASS_INFO_H

#include "engine/system/sysmemnew.h"

class ZBaseConRout;

enum eClassInfoType
{
    CIT_GeomClass, CIT_RoutClass, CIT_GlobalResourceClass,
    CIT_GeomResourceClass, CIT_RoutResourceClass, CIT_ScriptResourceClass
};

// Partial declarations. PS2 classinfo.h identifies the two common bases.
// Windows packs the registration number at +0x1d instead of PS2 +0x20.
#pragma pack(push, 1)
class ZCLASSINFO
{
public:
    ZCLASSINFO(const char* name, int kind)
        : m_szClassInfoName(name), m_iClassInfoType(kind), Parent(0), Prev(0), Next(0)
    {
    }

    int ClassInfoType() const { return m_iClassInfoType; }
    const char* ClassInfoName() const { return m_szClassInfoName; }

    const char* m_szClassInfoName;
    int m_iClassInfoType;
    int m_lSceneInstanceCount;
    ZCLASSINFO* Parent;
    ZCLASSINFO* Prev;
    ZCLASSINFO* Next;
};

class ZGEOM;
class ZBaseGeom;
extern ZCLASSINFO* g_pClassFirst;
extern ZCLASSINFO* g_pClassLast;

class ZNonResourceClassInfo : public ZCLASSINFO
{
public:
    ZNonResourceClassInfo(const char* name, int kind, unsigned int size, const char*)
        : ZCLASSINFO(name, kind), m_lSize(size), m_bResourceLinked(false)
    {
        if (g_pClassLast)
            m_iClassInfoNr = static_cast<ZNonResourceClassInfo*>(g_pClassLast)->m_iClassInfoNr + 1;
        else
            m_iClassInfoNr = 0;
        Prev = g_pClassLast;
        Next = 0;
        if (g_pClassLast)
            g_pClassLast->Next = this;
        else
            g_pClassFirst = this;
        g_pClassLast = this;
    }

    ~ZNonResourceClassInfo()
    {
        if (Prev)
            Prev->Next = Next;
        else
            g_pClassFirst = Next;
        if (Next)
            Next->Prev = Prev;
        else
            g_pClassLast = Prev;
        Next = 0;
        Prev = 0;
    }

    unsigned int Size() const { return m_lSize; }

    unsigned int m_lSize;
    bool m_bResourceLinked;
    unsigned short m_iClassInfoNr;
};

class ZEventBase;
class ZGEOMCLASSINFO;
class EVENTDAT;

// FDR 1752 types 1578, 1604 and 1619. The incomplete ZEventBase gives
// VC6 its 16-byte member pointer representation.
typedef int (ZEventBase::*EVENT)(EVENTDAT*);
typedef ZGEOM* (__fastcall* pAllocOneGeom)(const char*, ZBaseGeom*, ZGEOMCLASSINFO*, ZGEOM*);
typedef ZBaseConRout* (__fastcall* pAllocOneRout)(unsigned int);

class ZROUTCLASSINFO : public ZNonResourceClassInfo
{
public:
    ZROUTCLASSINFO(const char* name, unsigned int size, const char*, const char* routName,
                   const char* geomName, int prio, unsigned int cases, EVENT method,
                   const char* resource, pAllocOneRout alloc);

    const char* RoutName() const { return m_szRoutName; }
    int Prio() const { return m_lPrio; }
    unsigned int RoutCases() const { return m_lRoutCases; }
    void SetOneInstance(ZBaseConRout* event) { m_pOneInstance = event; }
    ZBaseConRout* GetOneInstance() { return m_pOneInstance; }
    void SetInstanceCount(unsigned int count) { m_lInstanceCount = count; }
    unsigned int GetInstanceCount() const { return m_lInstanceCount; }
    ZBaseConRout* AllocOne() { return m_pAllocOne(Size()); }

protected:
    const char* m_szRoutName;
    const char* m_szGeomName;
    int m_lPrio;
    unsigned int m_lRoutCases;
    EVENT m_pDoEvent;
    ZBaseConRout* m_pOneInstance;
    unsigned int m_lInstanceCount;
    pAllocOneRout m_pAllocOne;
};

class ZGEOMCLASSINFO : public ZNonResourceClassInfo
{
public:
    ZGEOMCLASSINFO(const char* name, unsigned int size, const char* parent, unsigned int type,
                   unsigned int cases, const char* resource, pAllocOneGeom alloc);

    unsigned int Type() const { return m_lType; }
    const char* ParentClass() const { return m_szParentClass; }
    ZGEOM* AllocOne(const char* name, ZBaseGeom* base, ZGEOM* extra)
    {
        return m_pAllocOne(name, base, this, extra);
    }

protected:
    pAllocOneGeom m_pAllocOne;
    unsigned int m_lType;
    unsigned int m_lGeomCases;
    const char* m_szParentClass;

public:
    static __forceinline bool IsDerivedFrom(const ZGEOMCLASSINFO* info, unsigned int type)
    {
        while (info)
        {
            // Naming the current type keeps the parent comparison immediate
            // in both ZBaseGeom room assignment paths on VC6.
            const unsigned int current = info->m_lType;
            if (current == type)
                return true;
            info = static_cast<ZGEOMCLASSINFO*>(info->Parent);
        }
        return false;
    }
};

// The game owns the registration list. Imported views need only the declaration.
#if !defined(REH2_RENDER_D3D) && !defined(REH2_GAME_IMPORT_VIEW)
inline ZGEOMCLASSINFO::ZGEOMCLASSINFO(const char* name, unsigned int size, const char* parent,
                                     unsigned int type, unsigned int cases, const char* resource, pAllocOneGeom alloc)
    : ZNonResourceClassInfo(name, CIT_GeomClass, size, resource), m_pAllocOne(alloc), m_lType(type),
      m_lGeomCases(cases), m_szParentClass(parent)
{
}
#endif

#pragma pack(pop)

template<class T>
class ZRoutAllocator
{
public:
    static ZBaseConRout* __fastcall AllocOne(unsigned int size)
    {
        T* event = static_cast<T*>(T::AllocEventRam(size));
        ConstructorCall(event);
        return event;
    }
};

template<class T>
class ZGEOMAllocator
{
public:
    static ZGEOM* __fastcall AllocOne(const char* name, ZBaseGeom* base, ZGEOMCLASSINFO* info, ZGEOM* extra)
    {
        if (extra)
            return ConstructorCall3(static_cast<T*>(extra), info, name, base);
        return new T(info, name, base);
    }
};

#endif

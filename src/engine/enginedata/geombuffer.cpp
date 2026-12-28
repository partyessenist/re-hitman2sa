#include "geombuffer.h"
#include "packedgeomref.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/zstdlib/offsetalloc.h"
#include "engine/zstdlib/align16.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/AllocRef.h"
#include "engine/enginedata/geomlist_inline.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysmemnew.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savetables.h"
#include "engine/zstdlib/zbasegeom_inline.h"
#include <string.h>
#include <stdio.h>

// ConstructorCall uses the storage already reserved in the packed buffer.
inline void* ZBaseGeom::operator new(unsigned int, void* memory)
{
    return memory;
}

ZGeomBuffer::ZGeomBuffer(unsigned int baseSize, unsigned int extraSize, unsigned int listSize, unsigned int eventSize)
{
    m_referenceTable = 0;
    m_eventData = 0;
    InitRoomListBuffer();
    m_creationLocked = false;
    baseSize = (baseSize + sizeof(ZBaseGeom) - 1) / sizeof(ZBaseGeom) * sizeof(ZBaseGeom);
    m_baseCapacity = baseSize / sizeof(ZBaseGeom);
    extraSize = Align16(extraSize);
    listSize = Align16(listSize);
    unsigned int color = g_pSysMem->SetMemColor(0x4f004f);
    m_refs = new ALLOCREF(12, 4096);
    m_entries = new ZBaseGeom*[m_refs->m_lRefAnd + 1];
    memset(m_entries, 0, (m_refs->m_lRefAnd + 1) * sizeof(*m_entries));

    g_pSysMem->SetMemColor(0x7f007f);
    m_packed = new ZQElemsBuffer(baseSize, 0);
    for (unsigned int offset = 0; offset != baseSize; offset += sizeof(ZBaseGeom))
    {
        ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr() + offset);
        geom->SetControlDirect(BaseGeomControl::FreeSlot, 0);
    }
    g_pSysMem->SetMemColor(0x7f0000);
    m_extra = new ZQElemsBuffer(extraSize, 0);
    g_pSysMem->SetMemColor(0x4f0000);
    m_lists = new ZBaseGeomLists(listSize, 0);
    m_baseUsed = 0;
    m_limit = 0;
    m_dynamic = 0;
    m_eventBuffer = 0;
    m_eventAlloc = 0;
    m_eventSize = 0;
    m_eventCount = 0;
    m_eventBytes = 0;
    InitEventBuffer(Align16(eventSize));
    m_resources = 0;
    m_usage = 0;
    g_pSysMem->SetMemColor(color);
}

ZGeomBuffer::~ZGeomBuffer()
{
    FreeAll();
}

void ZGeomBuffer::LockGeomCreation()
{
    m_creationLocked = true;
}

void ZGeomBuffer::UnlockGeomCreation()
{
    m_creationLocked = false;
}

bool ZGeomBuffer::GeomCreationLocked()
{
    return m_creationLocked;
}

ZBaseGeom* ZGeomBuffer::BaseGeomBufferPtr()
{
    return reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
}

void ZGeomBuffer::FreeAll()
{
    if (m_packed)
    {
        delete m_packed;
        m_packed = 0;
    }
    if (m_lists)
    {
        delete m_lists;
        m_lists = 0;
    }
    if (m_refs)
    {
        delete m_refs;
        m_refs = 0;
    }
    if (m_entries)
    {
        delete[] m_entries;
        m_entries = 0;
    }
    if (m_extra)
    {
        delete m_extra;
        m_extra = 0;
    }
    if (m_resources)
    {
        delete[] m_resources;
        m_resources = 0;
    }
    if (m_usage)
    {
        delete[] m_usage;
        m_usage = 0;
    }
    if (m_rooms)
    {
        delete[] m_rooms;
        m_rooms = 0;
    }
    if (m_roomIndices)
    {
        delete[] m_roomIndices;
        m_roomIndices = 0;
    }
    if (m_referenceTable)
    {
        delete[] m_referenceTable;
        m_referenceTable = 0;
    }
    m_roomCount = 0;
    FreeEventBuffer();
}

void ZGeomBuffer::CheckAndInitRefs()
{
    CheckAndRemoveRefs();
}

// PS2 has a separate method. The Windows call folds into the shared
// empty thiscall body also used by CheckAndMakeStaticContainer.
void ZGeomBuffer::CheckAndRemoveRefs()
{
}

// The last three lists have PS2 names and account for the unused tail of the Windows frame.
struct SWorkSaveVars
{
    SWorkSaveVars();
    ~SWorkSaveVars();

    ZSaveGame* m_pSaveGame;
    unsigned char* m_pUsedBitBuffer;
    unsigned char* m_pWorkBitBuffer;
    unsigned int m_lBitBufferSize;
    PRIOREFTAB* m_UsedBaseGeomList;
    PRIOREFTAB* m_UsedExtraGeomList;
    PRIOREFTAB* m_UsedGeomListsList;
};

SWorkSaveVars::SWorkSaveVars()
{
}

SWorkSaveVars::~SWorkSaveVars()
{
}

static inline void MaskLastByte(unsigned char* bits, unsigned int size, unsigned int records)
{
    unsigned char count = records & 7;
    if (count)
        bits[size - 1] = (1 << count) - 1;
}

// Save and both class counts allocate and clear this pair of bitmaps.
static inline void AllocateSaveBits(SWorkSaveVars& work, unsigned int count)
{
    work.m_lBitBufferSize = (count + 7) >> 3;
    work.m_pWorkBitBuffer = new unsigned char[work.m_lBitBufferSize];
    work.m_pUsedBitBuffer = new unsigned char[work.m_lBitBufferSize];
    memset(work.m_pWorkBitBuffer, 0xff, work.m_lBitBufferSize);
    memset(work.m_pUsedBitBuffer, 0, work.m_lBitBufferSize);
}

static inline void FreeSaveBits(SWorkSaveVars& work)
{
    delete[] work.m_pWorkBitBuffer;
    delete[] work.m_pUsedBitBuffer;
}

void ZGeomBuffer::Save(ZSaveGame* save)
{
    save->SetBufferNr(ST_RESOURCEINFO);
    SaveResourceUsage(save);
    save->SetBufferNr(ST_EVENTSINFO);
    save->Add(&g_pSysInterface->m_engine->m_lEventCount, 4);
    SaveDeletedEvents(save);
    save->SetBufferNr(ST_GEOMREFS);
    unsigned int bits = 12;
    unsigned int count = 4096;
    save->Add(&bits, 4);
    save->Add(&count, 4);
    save->SetBufferNr(ST_BASEGEOMS);
    save->Add(&m_baseUsed, 4);
    save->Add(&m_limit, 4);
    save->Add(&m_dynamic, 4);
    save->Add(&m_creationLocked, 1);
    save->Add(&m_baseCapacity, 4);
    unsigned int baseSize = m_packed->GetBufferSize();
    save->Add(&baseSize, 4);
    save->SetBufferNr(ST_EXTRAGEOMS);
    unsigned int extraSize = m_extra->GetBufferSize();
    save->Add(&extraSize, 4);

    SWorkSaveVars work;
    work.m_pSaveGame = save;
    AllocateSaveBits(work, baseSize / sizeof(ZBaseGeom));
    MaskLastByte(work.m_pWorkBitBuffer, work.m_lBitBufferSize, baseSize / sizeof(ZBaseGeom));
    ClearFreeBaseGeoms(work.m_pWorkBitBuffer);
    SaveAllGeoms(&work);
    memset(work.m_pWorkBitBuffer, 0xff, work.m_lBitBufferSize);
    MaskLastByte(work.m_pWorkBitBuffer, work.m_lBitBufferSize, baseSize / sizeof(ZBaseGeom));
    SaveAllEvents(&work);
    SaveGeomRefs(save);
    FreeSaveBits(work);
}

void ZGeomBuffer::SaveDeletedEvents(ZSaveGame* save)
{
    save->SetBufferNr(ST_DELETEDNONRUNTIMEEVENTS);
    REFTAB* deleted = g_pSysInterface->m_engine->m_pDeletedNonRuntimeEvents;
    if (deleted)
    {
        RefRun it;
        deleted->RunInitNxtRef(&it);
        unsigned int value = g_pSysInterface->m_engine->m_pDeletedNonRuntimeEvents->RunNxtRef(&it);
        while (it._RunPtr)
        {
            save->Add(&value, 4);
            value = g_pSysInterface->m_engine->m_pDeletedNonRuntimeEvents->RunNxtRef(&it);
        }
    }
    unsigned int end = ~0u;
    save->Add(&end, 4);
}

inline void ZGeomBuffer::RestoreGeomRefs(ZBaseGeom* base)
{
    for (unsigned int i = 0; i != m_refs->m_lRefAnd + 1; ++i)
    {
        if (m_entries[i] != reinterpret_cast<ZBaseGeom*>(-1))
            m_entries[i] = base + reinterpret_cast<unsigned int>(m_entries[i]);
        else
            m_entries[i] = 0;
    }
}

void ZGeomBuffer::SaveGeomRefs(ZSaveGame* save)
{
    save->SetBufferNr(ST_GEOMREFS);
    save->Add(&m_refs->m_lActRefNr, 4);
    save->Add(&m_refs->m_lRefAnd, 4);
    save->Add(&m_refs->m_lRefShift, 4);
    REFTAB* stack = m_refs->GetRefStack();
    unsigned int* used = m_refs->GetUsedRefs();
    unsigned int count = stack->Count();
    save->Add(&count, 4);
    RefRun it;
    stack->RunInitNxtRef(&it);
    unsigned int value = stack->RunNxtRef(&it);
    while (it._RunPtr)
    {
        save->Add(&value, 4);
        value = stack->RunNxtRef(&it);
    }
    unsigned int capacity = 4096;
    save->Add(&capacity, 4);
    save->Add(used, capacity * sizeof(unsigned int));
    save->SetMark('LOR3');
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    for (unsigned int i = 0; i != m_refs->m_lRefAnd + 1; ++i)
    {
        if (m_entries[i])
            m_entries[i] = reinterpret_cast<ZBaseGeom*>(m_entries[i] - base);
        else
            m_entries[i] = reinterpret_cast<ZBaseGeom*>(-1);
    }
    save->Add(m_entries, (m_refs->m_lRefAnd + 1) * sizeof(*m_entries));
    RestoreGeomRefs(base);
}

void ZGeomBuffer::ClearFreeBaseGeoms(unsigned char* bits)
{
    m_packed->GetBufferPtr();
    REFTAB32 freeList;
    m_packed->GetFreeList(&freeList);
    RefRun it;
    freeList.RunInitNxtRef(&it);
    unsigned int* entry;
    while ((entry = freeList.RunNxtRefPtr(&it)) != 0)
    {
        unsigned int offset = *entry;
        unsigned int length = *freeList.RunNxtRefPtr(&it);
        unsigned int start = offset / sizeof(ZBaseGeom);
        unsigned int end = (offset + length) / sizeof(ZBaseGeom);
        for (unsigned int i = start; i != end; ++i)
            bits[i >> 3] &= ~(1 << (i & 7));
    }
}

inline void ZGeomBuffer::SaveRemaining(SWorkSaveVars* work, ZBaseGeom* base, bool events)
{
    for (unsigned int i = 0; i != work->m_lBitBufferSize; ++i)
    {
        if (work->m_pWorkBitBuffer[i])
        {
            unsigned int bits = work->m_pWorkBitBuffer[i];
            unsigned int bit = 1;
            ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr()) + i * 8;
            for (; bit <= 128; bit <<= 1, ++geom)
            {
                if (bits & bit)
                {
                    if (geom->Control() & BaseGeomControl::FreeSlot)
                    {
                        if (events)
                            continue;
                        // Windows shifts the byte index again on this path.
                        work->m_pWorkBitBuffer[i >> 3] &= ~bit;
                        work->m_pSaveGame->SetBufferNr(ST_DELETEDNONRUNTIMEGENGEOMS);
                        unsigned int index = geom - base;
                        work->m_pSaveGame->Add(&index, 4);
                    }
                    else
                    {
                        ZBaseGeom* parent = geom;
                        while (parent->Parent())
                            parent = parent->Parent();
                        if (events)
                            SaveEvents(work, parent);
                        else
                            SaveGeoms(work, parent);
                        bits = work->m_pWorkBitBuffer[i];
                    }
                }
            }
        }
    }
}

void ZGeomBuffer::SaveAllGeoms(SWorkSaveVars* work)
{
    SaveGeoms(work, g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    SaveRemaining(work, base, false);
    work->m_pSaveGame->SetBufferNr(ST_DELETEDNONRUNTIMEGENGEOMS);
    unsigned int end = ~0u;
    unsigned short endShort = 0xffff;
    work->m_pSaveGame->Add(&end, 4);
    work->m_pSaveGame->SetBufferNr(ST_NEWGEOMS);
    work->m_pSaveGame->Add(&end, 4);
    work->m_pSaveGame->SetBufferNr(ST_ATTACHTABLE);
    work->m_pSaveGame->Add(&endShort, 2);
    work->m_pSaveGame->SetBufferNr(ST_GEOMSDATAINFO);
    work->m_pSaveGame->Add(&end, 4);
}

void ZGeomBuffer::SaveGeoms(SWorkSaveVars* work, ZBaseGeom* geom)
{
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    unsigned int nr = (reinterpret_cast<char*>(geom) - reinterpret_cast<char*>(base)) / sizeof(ZBaseGeom);
    unsigned char bit = 1 << (nr & 7);
    work->m_pWorkBitBuffer[nr >> 3] &= ~bit;
    work->m_pSaveGame->SetBufferNr(ST_GEOMSDATA);
    work->m_pSaveGame->SetMark('GEOM');
    geom->Save(work->m_pSaveGame);
    base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    work->m_pSaveGame->SetBufferNr(ST_GEOMSDATAINFO);
    unsigned int index = geom - base;
    work->m_pSaveGame->Add(&index, 4);
    work->m_pSaveGame->SetBufferNr(ST_NEWGEOMS);
    work->m_pUsedBitBuffer[nr >> 3] |= bit;
    ZGEOM* extra = geom->m_pExtraGeom;
    if (!(geom->Control() & BaseGeomControl::StaticStorage))
    {
        work->m_pSaveGame->Add(&index, 4);
        unsigned int ref = GetGeomRef(geom);
        work->m_pSaveGame->Add(&ref, 4);
        if (g_pSysInterface->m_engine->CheckInPackBuffer(geom->Name()))
        {
            unsigned int offset = geom->Name() - g_pSysInterface->m_engine->GetStaticBuffer();
            work->m_pSaveGame->Add(&offset, 4);
        }
        else
        {
            unsigned int none = ~0u;
            work->m_pSaveGame->Add(&none, 4);
            if (!stricmp(geom->Name(), "<NONAME>"))
            {
                unsigned short size = 1;
                char empty = 0;
                work->m_pSaveGame->Add(&size, 2);
                work->m_pSaveGame->Add(&empty, 1);
            }
            else
            {
                unsigned short size = strlen(geom->Name()) + 1;
                work->m_pSaveGame->Add(&size, 2);
                work->m_pSaveGame->Add(geom->Name(), strlen(geom->Name()) + 1);
            }
        }
        unsigned int type = 0;
        if (extra)
            type = extra->m_classInfo->Type();
        work->m_pSaveGame->Add(&type, 4);
        if (extra && extra->m_events && extra->m_events->chunk)
        {
            CHUNKFILE* chunk = extra->m_events->chunk;
            if (g_pSysInterface->m_engine->CheckInPackBuffer(chunk))
            {
                unsigned int offset = reinterpret_cast<char*>(chunk) -
                                      g_pSysInterface->m_engine->m_pStaticBuffer;
                work->m_pSaveGame->Add(&offset, 4);
            }
            else
                ModuleDebugBreak();
        }
        else
        {
            unsigned int none = ~0u;
            work->m_pSaveGame->Add(&none, 4);
        }
    }
    if (geom->GetType() & GeomType::Group)
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
        SaveRelativeGeomList(work, group);
        for (ZBaseGeom* child = group->m_first; child; child = child->Next)
            SaveGeoms(work, child);
    }
}

void ZGeomBuffer::SaveAllEvents(SWorkSaveVars* work)
{
    SaveEvents(work, g_pSysInterface->m_engine->m_pRoot->m_pBaseGeom);
    SaveRemaining(work, reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr()), true);
    work->m_pSaveGame->SetBufferNr(ST_EVENTSINFO);
    unsigned int end = ~0u;
    work->m_pSaveGame->Add(&end, 4);
}

void ZGeomBuffer::SaveEvents(SWorkSaveVars* work, ZBaseGeom* geom)
{
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    unsigned int nr = (reinterpret_cast<char*>(geom) - m_packed->GetBufferPtr()) / sizeof(ZBaseGeom);
    work->m_pWorkBitBuffer[nr >> 3] &= ~(1 << (nr & 7));
    ZGEOM* extra = geom->m_pExtraGeom;
    ZSaveGame* save = work->m_pSaveGame;
    if (extra && extra->m_events && extra->m_events->m_events &&
        extra->m_events->m_events->Count())
    {
        bool written = false;
        REFTAB* events = extra->m_events->m_events;
        if (events)
        {
            RefRun it;
            events->RunInitNxtRef(&it);
            unsigned int ref = extra->m_events->m_events->RunNxtRef(&it);
            while (it._RunPtr)
            {
                written = true;
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                save->SetBufferNr(ST_EVENTSDATA);
                save->SetMark('EVNT');
                event->SaveBase(save);
                if (!(event->m_flags & EventFlag::InitCalled) && (event->m_mask & EventType::Init))
                {
                    int flag = 0;
                    save->Add(&flag, 4);
                }
                else
                {
                    int flag = 1;
                    save->Add(&flag, 4);
                    event->m_flags |= EventFlag::SaveLoadPending;
                    event->Save(save);
                    if (event->m_flags & EventFlag::SaveLoadPending)
                        ModuleDebugBreak();
                }
                save->SetBufferNr(ST_NEWRUNTIMEEVENTS);
                // Stream 16 uses the high bit alone to introduce a new event.
                if (event->m_flags & EventFlag::CreatedAtRunTime)
                {
                    unsigned int marker = 0x80000000;
                    save->Add(&marker, 4);
                    if (event->m_classCall)
                    {
                        int flag = 1;
                        save->Add(&flag, 4);
                        save->Add(&event->m_mask, 4);
                        save->Add(&event->m_order, 4);
                    }
                    else
                    {
                        int flag = 0;
                        save->Add(&flag, 4);
                        unsigned int flags = event->m_flags;
                        save->Add(&flags, 4);
                        save->Add(&event->m_order, 4);
                        *save << static_cast<ZBaseConRout*>(event)->m_routInfo->ClassInfoName();
                    }
                }
                else
                {
                    unsigned int order = event->m_order;
                    save->Add(&order, 4);
                }
                ref = extra->m_events->m_events->RunNxtRef(&it);
            }
        }
        save->SetBufferNr(ST_NEWRUNTIMEEVENTS);
        unsigned int end = ~0u;
        save->Add(&end, 4);
        if (written)
        {
            save->SetBufferNr(ST_EVENTSINFO);
            unsigned int index = geom - base;
            save->Add(&index, 4);
        }
    }
    if (geom->GetType() & GeomType::Group)
    {
        ZGROUP* group = static_cast<ZGROUP*>(geom->m_pExtraGeom);
        for (ZBaseGeom* child = group->m_first; child; child = child->Next)
            SaveEvents(work, child);
    }
}

void ZGeomBuffer::SaveRelativeGeomList(SWorkSaveVars* work, ZGROUP* group)
{
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    ZBaseGeom* current = group->m_first;
    ZBaseGeom* first = current;
    ZBaseGeom* last = current;
    PRIOREFTAB ranges(128, 0);
    while (current)
    {
        if (last + 1 == current->Next)
        {
            current = current->Next;
            last = current;
        }
        else if (first - 1 == current->Next)
        {
            current = current->Next;
            first = current;
        }
        else
        {
            unsigned int lo = first - base;
            int hi = last - base;
            ranges.AddPrio(lo, hi);
            current = current->Next;
            first = last = current;
        }
    }
    ranges.Sort();
    if (ranges.Count())
    {
        work->m_pSaveGame->SetBufferNr(ST_ATTACHTABLE);
        ZBaseGeom* owner = group->m_pBaseGeom;
        unsigned short index = owner - base;
        work->m_pSaveGame->Add(&index, 2);
        RefRun it;
        ranges.RunInitNxtRef(&it);
        unsigned int* pair;
        while ((pair = ranges.RunNxtRefPtr(&it)) != 0)
        {
            unsigned short lo = pair[0];
            unsigned short hi = pair[1];
            work->m_pSaveGame->Add(&lo, 2);
            work->m_pSaveGame->Add(&hi, 2);
        }
        unsigned short end = 0xffff;
        work->m_pSaveGame->Add(&end, 2);
    }
}

static inline void FinishGeomLoad(ZBaseGeom* geom, int pass)
{
    if (pass)
        geom->Load3();
    else
        geom->Load2();
}

static inline void FinishEventRun(const ZBaseGeom* const& geom, int pass, RefRun& run)
{
    for (unsigned int ref = geom->GetGeom()->m_events->m_events->RunNxtRef(&run);
         run._RunPtr; ref = geom->GetGeom()->m_events->m_events->RunNxtRef(&run))
    {
        ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
        if (!event)
        {
            geom->GetGeom()->m_events->m_events->RunDelRef(&run);
            continue;
        }
        if (event->m_flags & EventFlag::PostLoadPending)
        {
            if (pass)
            {
                event->Load3();
                event->m_flags &= ~EventFlag::PostLoadPending;
            }
            else
                event->Load2();
        }
    }
}

void ZGeomBuffer::Load(ZLoadGame* load)
{
    load->SetBufferNr(ST_RESOURCEINFO);
    LoadResourceUsage(load);
    load->SetBufferNr(ST_EVENTSINFO);
    unsigned int eventCount;
    load->Get(&eventCount, 4);
    DeleteEvents(load);
    load->SetBufferNr(ST_GEOMREFS);
    unsigned int bits, count;
    load->Get(&bits, 4);
    load->Get(&count, 4);
    if (bits != 12 || count != 4096)
        return;

    load->SetBufferNr(ST_BASEGEOMS);
    load->Get(&m_baseUsed, 4);
    load->Get(&m_limit, 4);
    load->Get(&m_dynamic, 4);
    load->Get(&m_creationLocked, 1);
    load->Get(&m_baseCapacity, 4);
    unsigned int baseSize, extraSize;
    load->Get(&baseSize, 4);
    load->SetBufferNr(ST_EXTRAGEOMS);
    load->Get(&extraSize, 4);

    REFTAB32 top;
    GetAllTopGeoms(&top);
    {
        RefRun run;
        top.RunInitNxtRef(&run);
        for (ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(top.RunNxtRef(&run)); run._RunPtr;
             geom = reinterpret_cast<ZBaseGeom*>(top.RunNxtRef(&run)))
        {
            if (geom->GetType() & GeomType::Group)
                DetachAllGeoms(static_cast<ZGROUP*>(geom->m_pExtraGeom));
        }
    }

    DeleteStaticGeoms(load);
    DeleteDynamicGeoms();
    unsigned int color = g_pSysMem->SetMemColor(0x4f004f);
    LoadGeomRefs(load);
    g_pSysMem->SetMemColor(color);
    g_pSysInterface->LockRefs();
    LoadGeoms(load);
    g_pSysInterface->UnlockRefs();
    g_pSysInterface->m_engine->m_pGeomBuffer->LockGeomCreation();
    g_pSysInterface->m_engine->LockEventCreation();
    LoadGeomsData(load);
    AttachGeoms(load);
    g_pSysInterface->m_engine->UnlockEventCreation();
    LoadEvents(load);
    g_pSysInterface->m_engine->LockEventCreation();
    g_pSysInterface->m_engine->m_lEventCount = eventCount;

    top.Clear();
    GetAllTopGeoms(&top);
    // Each pass finishes geometry before its events, first Load2 and then Load3.
    for (int pass = 0; pass <= 1; ++pass)
    {
        RefRun geomRun;
        top.RunInitNxtRef(&geomRun);
        for (ZBaseGeom* node = reinterpret_cast<ZBaseGeom*>(top.RunNxtRef(&geomRun)); geomRun._RunPtr;
             node = reinterpret_cast<ZBaseGeom*>(top.RunNxtRef(&geomRun)))
        {
            if (node->GetType() & GeomType::Group)
            {
                const ZBaseGeom* child = node->m_pExtraGeom->m_pBaseGeom;
                while (child)
                {
                    FinishGeomLoad(const_cast<ZBaseGeom*>(child), pass);
                    node->m_pExtraGeom->RecurGetNext(&child);
                }
            }
            else
                FinishGeomLoad(node, pass);
        }

        // The list pointer is tested again at the start of each run.
        RefRun eventRun;
        top.RunInitNxtRef(&eventRun);
        for (ZBaseGeom* owner = reinterpret_cast<ZBaseGeom*>(top.RunNxtRef(&eventRun)); eventRun._RunPtr;
             owner = reinterpret_cast<ZBaseGeom*>(top.RunNxtRef(&eventRun)))
        {
            if (owner->GetType() & GeomType::Group)
            {
                const ZBaseGeom* child = owner->m_pExtraGeom->m_pBaseGeom;
                while (child)
                {
                    if (HasEventList(child))
                    {
                        ZGEOM* const& entry = child->m_pExtraGeom;
                        if (entry->m_events->m_events)
                        {
                            RefRun run;
                            entry->m_events->m_events->RunInitNxtRef(&run);
                            FinishEventRun(child, pass, run);
                        }
                    }
                    owner->m_pExtraGeom->RecurGetNext(&child);
                }
            }
            else if (HasEventList(owner))
            {
                if (owner->GetGeom()->m_events->m_events)
                {
                    RefRun run;
                    owner->GetGeom()->m_events->m_events->RunInitNxtRef(&run);
                    FinishEventRun(owner, pass, run);
                }
            }
        }
        g_pSysInterface->m_engine->m_bLoading = false;
    }

    g_pSysInterface->m_engine->m_bLoading = true;
    g_pSysInterface->m_engine->m_pGeomBuffer->UnlockGeomCreation();
    g_pSysInterface->m_engine->UnlockEventCreation();
}

void ZGeomBuffer::DeleteEvents(ZLoadGame* load)
{
    load->SetBufferNr(ST_DELETEDNONRUNTIMEEVENTS);
    unsigned int order;
    load->Get(&order, 4);
    while (order != ~0u)
    {
        ZEventBase* event = g_pSysInterface->m_engine->m_pFirstEvent;
        while (event)
        {
            if (event->m_order == order)
            {
                event->Delete(0);
                break;
            }
            event = event->m_prev;
        }
        load->Get(&order, 4);
    }
}

void ZGeomBuffer::DetachAllGeoms(ZGROUP* group)
{
    for (ZBaseGeom* node = group->m_first; ForGroupsCheck(node); node = node->Next)
        DetachAllGeoms(static_cast<ZGROUP*>(node->m_pExtraGeom));
    while (group->m_first)
        group->DetachGeom(group->m_first, false);
}

void ZGeomBuffer::DeleteStaticGeoms(ZLoadGame* load)
{
    load->SetBufferNr(ST_DELETEDNONRUNTIMEGENGEOMS);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    unsigned int index;
    load->Get(&index, 4);
    while (index != ~0u)
    {
        ZBaseGeom* geom = base + index;
        if (!(geom->Control() & BaseGeomControl::FreeSlot))
            delete geom;
        load->Get(&index, 4);
    }
}

void ZGeomBuffer::LoadGeoms(ZLoadGame* load)
{
    load->SetBufferNr(ST_NEWGEOMS);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    unsigned int index;
    load->Get(&index, 4);
    while (index != ~0u)
    {
        ZBaseGeom* geom = base + index;
        m_packed->AddAbsolute(reinterpret_cast<char*>(geom) - reinterpret_cast<char*>(base), sizeof(ZBaseGeom));
        ConstructorCall(geom);
        g_pSysMem->OverrideMemColors(geom, sizeof(ZBaseGeom), 0xaf00af);
        unsigned int ref;
        load->Get(&ref, 4);
        SetGeomRef(geom, ref);
        const char* name = 0;
        unsigned int offset;
        load->Get(&offset, 4);
        if (offset != ~0u)
            name = g_pSysInterface->m_engine->GetStaticBuffer() + offset;
        else
        {
            unsigned short length;
            load->Get(&length, 2);
            void* text;
            load->GetPtrAndSkip(&text, length);
            // Both readers test the first four bytes, even for a short name.
            if (*static_cast<unsigned int*>(text))
                name = static_cast<const char*>(text);
        }
        int type;
        load->Get(&type, 4);
        AllocGeom(name, type, geom);
        unsigned int data;
        load->Get(&data, 4);
        if (data != ~0u)
        {
            char* pointer = g_pSysInterface->m_engine->m_pStaticBuffer + data;
            geom->m_pExtraGeom->CreateExData();
            geom->m_pExtraGeom->m_events->chunk = reinterpret_cast<CHUNKFILE*>(pointer);
        }
        load->Get(&index, 4);
    }
}

void ZGeomBuffer::AttachGeoms(ZLoadGame* load)
{
    REFTAB dynamic(32, 1);
    load->SetBufferNr(ST_ATTACHTABLE);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    unsigned short owner;
    load->Get(&owner, 2);
    while (owner != 0xffff)
    {
        ZBaseGeom* parent = base + owner;
        ZGROUP* group = static_cast<ZGROUP*>(parent->m_pExtraGeom);
        unsigned short first;
        load->Get(&first, 2);
        while (first != 0xffff)
        {
            unsigned short last;
            load->Get(&last, 2);
            ZBaseGeom* geom = base + first;
            ZBaseGeom* end = base + last;
            for (; geom <= end; ++geom)
            {
                if (geom->Control() & BaseGeomControl::FreeSlot)
                    continue;
                if (geom->Control() & BaseGeomControl::Dynamic)
                {
                    unsigned int* stored = dynamic.Add(reinterpret_cast<unsigned int>(geom));
                    unsigned int control = geom->Control();
                    *stored = control;
                    geom->SetControlDirect(0, 0x44000);
                }
                bool hidden = (geom->Control() & BaseGeomControl::Hidden) != 0;
                group->AttachGeom(geom, false, true);
                geom->Hide(hidden);
            }
            load->Get(&first, 2);
        }
        load->Get(&owner, 2);
    }

    RefRun run;
    dynamic.RunInitNxtRef(&run);
    while (unsigned int* entry = dynamic.RunNxtRefPtr(&run))
    {
        ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(entry[0]);
        geom->MakeDynamic(true);
        unsigned int flags = entry[1];
        if (flags & 0x4000)
            geom->SetAutoRoomAssign(true);
    }
}

void ZGeomBuffer::LoadGeomRefs(ZLoadGame* load)
{
    load->SetBufferNr(ST_GEOMREFS);
    load->Get(&m_refs->m_lActRefNr, 4);
    load->Get(&m_refs->m_lRefAnd, 4);
    load->Get(&m_refs->m_lRefShift, 4);
    REFTAB32 stack;
    unsigned int count;
    load->Get(&count, 4);
    for (unsigned int i = 0; i != count; ++i)
    {
        unsigned int value;
        load->Get(&value, 4);
        stack.Add(value);
    }
    m_refs->SetRefStack(&stack);
    unsigned int capacity;
    load->Get(&capacity, 4);
    void* used;
    load->GetPtrAndSkip(&used, capacity * sizeof(unsigned int));
    m_refs->SetUsedRefs(static_cast<unsigned int*>(used), capacity);
    load->CheckMark('LOR3');
    load->Get(m_entries, (m_refs->m_lRefAnd + 1) * sizeof(*m_entries));
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    RestoreGeomRefs(base);
}

void ZGeomBuffer::LoadEvents(ZLoadGame* load)
{
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    load->SetBufferNr(ST_EVENTSINFO);
    unsigned int index;
    load->Get(&index, 4);
    while (index != ~0u)
    {
        ZGEOM* extra = base[index].m_pExtraGeom;
        load->SetBufferNr(ST_NEWRUNTIMEEVENTS);
        unsigned int order;
        load->Get(&order, 4);
        while (order != ~0u)
        {
            ZEventBase* event = 0;
            if (order == 0x80000000)
            {
                unsigned int kind;
                load->Get(&kind, 4);
                switch (kind)
                {
                case 1:
                {
                    unsigned int mask, count;
                    load->Get(&mask, 4);
                    load->Get(&count, 4);
                    g_pSysInterface->m_engine->m_lEventCount = count;
                    event = extra->EnableClassCall(mask, 0);
                    break;
                }
                case 0:
                {
                    unsigned int flags, count;
                    load->Get(&flags, 4);
                    load->Get(&count, 4);
                    g_pSysInterface->m_engine->m_lEventCount = count;
                    char* name;
                    *load >> &name;
                    if (flags & 2)
                        event = extra->AddEventRunTime(name, -1);
                    else
                        event = extra->AddEvent(name, -1);
                    break;
                }
                default:
                    ModuleDebugBreak();
                }
            }
            else
            {
                for (ZEventBase* p = g_pSysInterface->m_engine->m_pFirstEvent; p; p = p->m_prev)
                    if (p->m_order == order)
                    {
                        event = p;
                        break;
                    }
            }
            load->SetBufferNr(ST_EVENTSDATA);
            event->m_event.m_reader = event->m_event.m_start;
            load->CheckMark('EVNT');
            g_pSysInterface->m_engine->LockEventCreation();
            if (!event->LoadBase(load))
                ModuleDebugBreak();
            unsigned int flag;
            load->Get(&flag, 4);
            if (flag)
            {
                // Save and Load must acknowledge the 0x40 flag by clearing it.
                if (!event->m_classCall)
                    event->m_flags |= EventFlag::SaveLoadPending;
                if (!event->Load(load))
                    ModuleDebugBreak();
                if (event->m_flags & EventFlag::SaveLoadPending)
                    ModuleDebugBreak();
                event->m_flags |= EventFlag::PostLoadPending;
            }
            g_pSysInterface->m_engine->UnlockEventCreation();
            load->SetBufferNr(ST_NEWRUNTIMEEVENTS);
            load->Get(&order, 4);
        }
        load->SetBufferNr(ST_EVENTSINFO);
        load->Get(&index, 4);
    }
}

void ZGeomBuffer::LoadGeomsData(ZLoadGame* load)
{
    load->SetBufferNr(ST_GEOMSDATAINFO);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    unsigned int index;
    load->Get(&index, 4);
    while (index != ~0u)
    {
        ZBaseGeom* geom = base + index;
        load->SetBufferNr(ST_GEOMSDATA);
        load->CheckMark('GEOM');
        if (!geom->Load(load))
            ModuleDebugBreak();
        load->SetBufferNr(ST_GEOMSDATAINFO);
        load->Get(&index, 4);
    }
}

// Neither Windows caller releases this temporary array.
inline unsigned char* ZGeomBuffer::BaseGeomBits(unsigned int& size)
{
    unsigned int count = m_packed->GetBufferSize() / sizeof(ZBaseGeom);
    size = (count + 7) >> 3;
    unsigned char* bits = new unsigned char[size];
    memset(bits, 0xff, size);
    MaskLastByte(bits, size, count);
    ClearFreeBaseGeoms(bits);
    return bits;
}

void ZGeomBuffer::GetAllTopGeoms(REFTAB* output)
{
    unsigned int size;
    unsigned char* mask = BaseGeomBits(size);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
    for (unsigned int i = 0; i != size; ++i)
    {
        if (mask[i])
        {
            unsigned int bits = mask[i];
            unsigned int bit = 1;
            ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr()) + i * 8;
            for (; bit <= 128; bit <<= 1, ++geom)
            {
                if (bits & bit)
                {
                    mask[i >> 3] &= ~bit;
                    if (!(geom->Control() & BaseGeomControl::FreeSlot))
                    {
                        ZBaseGeom* parent = geom;
                        while (parent->Parent())
                            parent = parent->Parent();
                        output->Add(reinterpret_cast<unsigned int>(parent));
                        if (parent->GetType() & GeomType::Group)
                        {
                            const ZBaseGeom* child = parent->m_pExtraGeom->m_pBaseGeom;
                            while (child)
                            {
                                unsigned int index = child - base;
                                mask[index >> 3] &= ~(1 << (index & 7));
                                parent->m_pExtraGeom->RecurGetNext(&child);
                            }
                        }
                        bits = mask[i];
                    }
                }
            }
        }
    }
}

void ZGeomBuffer::DeleteDynamicGeoms()
{
    unsigned int size;
    unsigned char* mask = BaseGeomBits(size);
    m_packed->GetBufferPtr();
    for (unsigned int i = 0; i != size; ++i)
    {
        unsigned int bits = mask[i];
        if (bits)
        {
            unsigned int bit = 1;
            ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr()) + i * 8;
            for (; bit <= 128; bit <<= 1, ++geom)
            {
                if (bits & bit)
                {
                    mask[i >> 3] &= ~bit;
                    if (!(geom->Control() & BaseGeomControl::FreeSlot) &&
                        !(geom->Control() & BaseGeomControl::StaticStorage))
                        delete geom;
                }
            }
        }
    }
}

void ZGeomBuffer::MarkNonRunTime()
{
    m_dynamic = 0;
}

void ZGeomBuffer::MarkRunTime()
{
    m_dynamic = 1;
    m_limit = m_baseUsed;
    m_referenceTable = new SBaseGeomExtraData[m_baseCapacity - m_limit / sizeof(ZBaseGeom)];
}

ZBaseGeom* ZGeomBuffer::AllocBaseGeom()
{
    unsigned int offset = m_packed->Add(sizeof(ZBaseGeom), m_dynamic != 0);
    if (offset == ~0u)
        DumpGeomMem();
    ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(m_packed->GetPtr(offset));
    if (m_baseUsed < offset + sizeof(ZBaseGeom))
        m_baseUsed = offset + sizeof(ZBaseGeom);
    ConstructorCall(geom);
    if (m_dynamic)
        geom->SetControlDirect(BaseGeomControl::SaveGeometry, 0);
    else
        geom->SetControl(BaseGeomControl::StaticStorage, 0);
    g_pSysMem->OverrideMemColors(geom, sizeof(ZBaseGeom), 0xaf00af);
    return geom;
}

ZBaseGeom* ZGeomBuffer::AllocBaseGeomsSpace(unsigned int count)
{
    unsigned int size = count * sizeof(ZBaseGeom);
    unsigned int offset = m_packed->Add(size, m_dynamic != 0);
    g_pSysMem->OverrideMemColors(m_packed->GetPtr(offset), size, 0xaf00af);
    ZBaseGeom* base = reinterpret_cast<ZBaseGeom*>(m_packed->GetPtr(offset));
    for (unsigned int i = count; i; --i)
    {
        ZBaseGeom* geom = base + (count - i);
        ConstructorCall(geom);
        if (!m_dynamic)
            geom->SetControl(BaseGeomControl::StaticStorage, 0);
    }
    if (m_baseUsed < offset + size)
        m_baseUsed = offset + size;
    return base;
}

inline ZGEOM* ZGeomBuffer::AllocExtraGeomsSpace(unsigned int size)
{
    unsigned int offset = m_extra->Add(size, true);
    g_pSysMem->OverrideMemColors(m_extra->GetPtr(offset), size, 0xaf0000);
    return reinterpret_cast<ZGEOM*>(m_extra->GetPtr(offset));
}

ZGEOM* ZGeomBuffer::AllocExtraGeom(unsigned int size, ZGEOM* extra)
{
    if (size)
    {
        size = Align16(size);
        if (!extra)
            extra = AllocExtraGeomsSpace(size);
        memset(extra, 0, size);
        extra->m_pBaseGeom = 0;
    }
    return extra;
}

void ZGeomBuffer::FreeGeom(ZBaseGeom* base)
{
    FreeGeomRef(base);
    if (base->Control() & BaseGeomControl::StaticStorage)
        base->SetControl(BaseGeomControl::FreeSlot, 0);
    else
    {
        m_packed->Remove(base, sizeof(ZBaseGeom));
        g_pSysMem->OverrideMemColors(base, sizeof(ZBaseGeom), 0x7f007f);
    }
}

void ZGeomBuffer::FreeGeom(ZGEOM* extra)
{
    unsigned int size = Align16(extra->m_classInfo->Size());
    m_extra->Remove(extra, size);
    g_pSysMem->OverrideMemColors(extra, size, 0x7f0000);
}

unsigned int ZGeomBuffer::AddGeoms(unsigned int head, ZBaseGeom* key, ZBaseGeom* value)
{
    unsigned int type = GetBaseGeomListType(key->GetType(), key->Control());
    return m_lists->AddBaseGeoms(head, key, value, type, 8);
}

unsigned int ZGeomBuffer::RemoveGeoms(unsigned int head, ZBaseGeom* key, ZBaseGeom* value)
{
    const unsigned int geomType = key->GetType();
    unsigned int type = GetBaseGeomListType(geomType, key->Control());
    return m_lists->RemoveBaseGeoms(head, key, value, type);
}

bool ZGeomBuffer::Exists(unsigned int head, ZBaseGeom* key)
{
    unsigned int type = GetBaseGeomListType(key->GetType(), key->Control());
    return m_lists->Exists(head, key, type);
}

SBaseGeomExtraData* ZGeomBuffer::InitBaseGeomExtraData(ZBaseGeom* address)
{
    if (m_dynamic && m_packed->GetBufferPtr() + m_limit <= reinterpret_cast<char*>(address))
    {
        SBaseGeomExtraData* data = GetBaseGeomExtraData(address);
        memset(data, 0, sizeof(*data));
        return data;
    }
    return 0;
}

SBaseGeomExtraData* ZGeomBuffer::GetBaseGeomExtraData(ZBaseGeom* address)
{
    if ((address->Control() & 0x08000000) == 0)
    {
        int index = address - reinterpret_cast<ZBaseGeom*>(m_packed->GetBufferPtr());
        index -= m_limit / sizeof(ZBaseGeom);
        return m_referenceTable + index;
    }
    return 0;
}

REF ZGeomBuffer::GetGeomRef(ZBaseGeom* address)
{
    return GetBaseGeomExtraData(address)->m_lGeomRef;
}

void ZGeomBuffer::SetGeomRef(ZBaseGeom* address, REF reference)
{
    GetBaseGeomExtraData(address)->m_lGeomRef = reference;
}

REF ZGeomBuffer::CreateGeomRef(ZBaseGeom* address)
{
    REF reference = m_refs->NewRef();
    m_entries[m_refs->m_lRefAnd & reference] = address;
    return reference;
}

bool ZGeomBuffer::FreeGeomRef(ZBaseGeom* address)
{
    if ((address->Control() & 0x08000000) == 0)
    {
        REF reference = GetGeomRef(address);
        if (reference != 0 && m_refs->FreeRef(reference))
        {
            m_entries[m_refs->m_lRefAnd & reference] = 0;
            return true;
        }
    }
    return false;
}

unsigned int ZGeomBuffer::GeomPtrToRef(ZBaseGeom* address)
{
    if (address == 0)
    {
        return 0;
    }

    unsigned int reference;
    if (m_dynamic == 0 || reinterpret_cast<char*>(address) < m_packed->GetBufferPtr() + m_limit)
    {
        reference = PackedGeomRef::FromOffset(
            reinterpret_cast<char*>(address) - m_packed->GetBufferPtr());
    }
    else
    {
        reference = GetGeomRef(address);
        if (reference == 0)
        {
            reference = CreateGeomRef(address);
            SetGeomRef(address, reference);
        }
    }
    return reference;
}

unsigned int ZGeomBuffer::GeomPtrToRef(ZGEOM* geometry)
{
    if (geometry == 0)
    {
        return 0;
    }
    return GeomPtrToRef(geometry->m_pBaseGeom);
}

ZBaseGeom* ZGeomBuffer::GeomRefToBasePtr(REF id)
{
    if (id == 0)
        return 0;

    ZBaseGeom* entry;
    if ((id & PackedGeomRef::Flag) != 0)
    {
        char* table = m_packed->GetBufferPtr();
        unsigned int index = id & PackedGeomRef::OffsetMask;
        entry = reinterpret_cast<ZBaseGeom*>(table + index);
        if ((entry->Control() & BaseGeomControl::FreeSlot) != 0)
            return 0;
    }
    else
    {
        if (!m_refs->CheckRefActive(id))
            return 0;
        entry = m_entries[m_refs->m_lRefAnd & id];
    }
    return entry;
}

ZGEOM* ZGeomBuffer::GeomRefToPtr(REF id)
{
    ZBaseGeom* entry = GeomRefToBasePtr(id);
    if (entry == 0)
    {
        return 0;
    }
    return entry->m_pExtraGeom;
}

bool ZGeomBuffer::CheckGRefActive(unsigned int id)
{
    if (id == 0)
        return false;
    if ((id & PackedGeomRef::Flag) != 0)
        return true;
    return m_refs->CheckRefActive(id);
}

bool ZGeomBuffer::CheckBaseGeomPtr(void* address)
{
    return m_packed->GetOffset(address) < m_packed->GetBufferSize() ? true : false;
}

ZQStaticMemBlock::ZQStaticMemBlock(unsigned int size, unsigned int* offsets)
{
    m_pStack = 0;
    m_pStart = 0;
    m_pOffsetAlloc = 0;
    m_lDynamicStart = 0;
    m_lBufferSize = size;
    if (size)
    {
        m_pStart = new char[size];
        if (!offsets)
            m_pOffsetAlloc = new ZOffsetAlloc(m_lDynamicStart, m_lBufferSize, 1024);
        else
            ModuleDebugBreak();
    }
}

ZQStaticMemBlock::~ZQStaticMemBlock()
{
    if (m_pStart)
        delete[] m_pStart;
    if (m_pOffsetAlloc)
        delete m_pOffsetAlloc;
    if (m_pStack)
        delete m_pStack;
}

unsigned int ZQStaticMemBlock::GetBufferSize()
{
    return m_lBufferSize;
}

inline unsigned int ZQStaticMemBlock::GetBufferFreeSize()
{
    return m_pOffsetAlloc->GetFreeTotal();
}

void ZQStaticMemBlock::GetFreeList(REFTAB* output)
{
    m_pOffsetAlloc->GetFreeList(output);
}

char* ZQStaticMemBlock::GetBufferPtr()
{
    return m_pStart;
}

char* ZQStaticMemBlock::GetPtr(unsigned int offset)
{
    return m_pStart + offset;
}

unsigned int ZQStaticMemBlock::GetOffset(void* address)
{
    return static_cast<char*>(address) - m_pStart;
}

char* ZQStaticMemBlock::GetDynamicStart()
{
    return m_pStart + m_lDynamicStart;
}

unsigned int ZQElemsBuffer::Add(unsigned int size, bool high)
{
    unsigned int offset = m_pOffsetAlloc->Alloc(Align16(size), high);
    if (offset == ~0u)
    {
        printf("ZQElemsBuffer::Add: Out of memory\n");
        ModuleDebugBreak();
    }
    return offset;
}

void ZQElemsBuffer::AddAbsolute(unsigned int offset, unsigned int size)
{
    m_pOffsetAlloc->AllocAbsolute(offset, size);
}

void ZQElemsBuffer::Remove(unsigned int offset, unsigned int size)
{
    m_pOffsetAlloc->Free(offset, Align16(size));
}

void ZQElemsBuffer::Remove(void* address, unsigned int size)
{
    Remove(static_cast<char*>(address) - m_pStart, size);
}

ZQElemsBuffer::ZQElemsBuffer(unsigned int size, unsigned int* offsets)
    : ZQStaticMemBlock(size, offsets)
{
}

ZBaseGeomLists::ZBaseGeomLists(unsigned int size, unsigned int* offsets)
    : ZQStaticMemBlock(size, offsets)
{
}

typedef ZBaseGeomListHeader GeomList;

static inline unsigned int* GeomEntries(GeomList* list)
{
    return reinterpret_cast<unsigned int*>(list + 1);
}

static inline unsigned int GeomListBytes(unsigned int capacity)
{
    return sizeof(GeomList) + capacity * sizeof(unsigned int);
}

static inline void BeginGeomList(GeomList* current, GeomList*& next, unsigned int*& p, unsigned int*& end)
{
    p = GeomEntries(current);
    end = GeomEntries(current) + current->m_cUsedLen;
    next = 0;
    if (current->m_cUsedLen & 1)
        next = reinterpret_cast<GeomList*>(*p++);
}

unsigned int ZBaseGeomLists::AddBaseGeoms(unsigned int head, ZBaseGeom* first, ZBaseGeom* last,
                                         unsigned int type, unsigned int capacity)
{
    capacity = (capacity + 7) & ~7u;
    ZBaseGeom* parent = first->Parent();
    unsigned int lo = reinterpret_cast<unsigned int>(first) | type;
    unsigned int hi = reinterpret_cast<unsigned int>(last) | type;
    GeomList* list = reinterpret_cast<GeomList*>(head);
    if (list && list->m_cUsedLen > 1)
    {
        GeomList* next = list;
        do
        {
            GeomList* current = next;
            unsigned int *p, *end;
            BeginGeomList(current, next, p, end);
            while (p != end)
            {
                unsigned int start = *p++;
                unsigned int stop = *p++;
                if (GeomListTag(start) == type && UntagGeom(start)->Parent() == parent)
                {
                    if (hi + sizeof(ZBaseGeom) == start)
                    {
                        p[-2] = lo;
                        return head;
                    }
                    if (lo - sizeof(ZBaseGeom) == stop)
                    {
                        p[-1] = hi;
                        return head;
                    }
                }
            }
        } while (next);
    }

    GeomList* result = reinterpret_cast<GeomList*>(head);
    if (result && result->m_cPoolLen - result->m_cUsedLen < 2)
    {
        GeomList* current = result;
        while (current && current->m_cPoolLen - current->m_cUsedLen < 2)
            current = (current->m_cUsedLen & 1) ? reinterpret_cast<GeomList*>(*GeomEntries(current)) : 0;
        if (current)
            list = current;
    }
    if (!list || list->m_cPoolLen - list->m_cUsedLen < 2)
    {
        // The allocator rounds in words here and in bytes on release.
        unsigned int offset = m_pOffsetAlloc->Alloc(GeomListBytes(capacity + 3) & ~15u, true);
        result = reinterpret_cast<GeomList*>(m_pStart + offset);
        result->m_cPoolLen = capacity;
        memset(result->m_cTypeLens, 0, sizeof(result->m_cTypeLens));
        if (list)
        {
            result->m_cUsedLen = 1;
            *GeomEntries(result) = head;
        }
        else
            result->m_cUsedLen = 0;
        list = result;
    }
    unsigned int* p = GeomEntries(list) + list->m_cUsedLen;
    *p++ = lo;
    *p = hi;
    list->m_cUsedLen += 2;
    ++list->m_cTypeLens[lo & 7];
    return reinterpret_cast<unsigned int>(result);
}

unsigned int ZBaseGeomLists::RemoveBaseGeoms(unsigned int head, ZBaseGeom* first, ZBaseGeom* last, unsigned int type)
{
    if (!head)
        return 0;
    unsigned int lo = reinterpret_cast<unsigned int>(first) | type;
    unsigned int hi = reinterpret_cast<unsigned int>(last) | type;
    GeomList* prev = 0;
    GeomList* next = reinterpret_cast<GeomList*>(head);
    do
    {
        GeomList* current = next;
        unsigned int *p, *end;
        BeginGeomList(current, next, p, end);
        while (p != end)
        {
            unsigned int start = *p++;
            unsigned int stop = *p++;
            if (GeomListTag(start) != type || start > lo || hi > stop)
                continue;
            if (start == lo)
            {
                if (hi == stop)
                {
                    --current->m_cTypeLens[type];
                    current->m_cUsedLen -= 2;
                    if (p != end)
                        memmove(p - 2, p, reinterpret_cast<char*>(end) - reinterpret_cast<char*>(p));
                    else if (current->m_cUsedLen < 2)
                    {
                        if (prev)
                        {
                            if (current->m_cUsedLen == 1)
                                *GeomEntries(prev) = *GeomEntries(current);
                            else
                                *GeomEntries(prev) = 0;
                        }
                        else if (current->m_cUsedLen == 1)
                            head = *GeomEntries(current);
                        else
                            head = 0;
                        unsigned int bytes = Align16(GeomListBytes(current->m_cPoolLen));
                        m_pOffsetAlloc->Free(reinterpret_cast<char*>(current) - m_pStart, bytes);
                    }
                    return head;
                }
                if (hi < stop)
                {
                    p[-2] = hi + sizeof(ZBaseGeom);
                    return head;
                }
            }
            if (start < lo)
            {
                if (hi == stop)
                {
                    p[-1] = lo - sizeof(ZBaseGeom);
                    return head;
                }
                if (hi < stop)
                {
                    p[-1] = lo - sizeof(ZBaseGeom);
                    return AddBaseGeoms(head, UntagGeom(hi) + 1, UntagGeom(stop), type, 8);
                }
            }
            ModuleDebugBreak();
        }
        prev = current;
    } while (next);
    ModuleDebugBreak();
    return head;
}

bool ZBaseGeomLists::Exists(unsigned int head, ZBaseGeom* node, unsigned int)
{
    SGeomPairRecursion pair;
    for (pair.InitPair(head); pair.pCur; pair.NextPair())
    {
        ZBaseGeom* const& first = pair.ReadGeom();
        ZBaseGeom* last = pair.ReadGeom();
        if (first <= node && node <= last)
            return true;
    }
    return false;
}

REF __fastcall ConvEventPtrToRef(void* address);

static inline REF* EventRef(ZEventBase* event)
{
    // The final word holds a lazily created reference.
    return reinterpret_cast<REF*>(reinterpret_cast<char*>(event) + event->m_allocSize - sizeof(REF));
}

void ZGeomBuffer::InitEventBuffer(unsigned int size)
{
    unsigned int color = g_pSysMem->SetMemColor(0x20a0ff);
    if (m_eventBuffer || m_eventAlloc)
        FreeEventBuffer();
    m_eventSize = size;
    m_eventBuffer = new char[size];
    m_eventAlloc = new ZOffsetAlloc(0, m_eventSize, 256);
    g_pSysMem->AddRefController(m_eventBuffer, m_eventBuffer + m_eventSize, ConvEventPtrToRef);
    g_pSysMem->SetMemColor(color);
}

void ZGeomBuffer::FreeEventBuffer()
{
    g_pSysMem->RemoveRefController();
    if (m_eventBuffer)
    {
        delete[] m_eventBuffer;
        m_eventBuffer = 0;
    }
    if (m_eventAlloc)
    {
        delete m_eventAlloc;
        m_eventAlloc = 0;
    }
    m_eventSize = 0;
    m_eventBytes = 0;
}

void* ZGeomBuffer::AllocEventRam(unsigned int size)
{
    ++m_eventCount;
    size = Align16(size + sizeof(REF));
    m_eventBytes += size;
    unsigned int allocSize = Align16(size);
    unsigned int offset = m_eventAlloc->Alloc(allocSize, true);
    ZEventBase* event = reinterpret_cast<ZEventBase*>(m_eventBuffer + offset);
    g_pSysMem->OverrideMemColors(event, allocSize, 0x40c0ff);
    event->m_allocSize = size;
    *EventRef(event) = 0;
    return event;
}

void ZGeomBuffer::FreeEventRam(ZEventBase* event)
{
    --m_eventCount;
    REF* ref = EventRef(event);
    if (*ref)
    {
        g_pSysMem->FreeRef(*ref);
        *ref = 0;
    }
    unsigned int size = event->m_allocSize;
    unsigned int allocSize = Align16(size);
    m_eventAlloc->Free(reinterpret_cast<char*>(event) - m_eventBuffer, allocSize);
    g_pSysMem->OverrideMemColors(event, allocSize, 0x20a0ff);
    m_eventBytes -= size;
}

REF __fastcall ConvEventPtrToRef(void* address)
{
    REF* ref = EventRef(static_cast<ZEventBase*>(address));
    if (!*ref)
        *ref = g_pSysMem->NewRef(address);
    return *ref;
}

#include "packedgeoms.h"

void ZGeomBuffer::InitResourceGeoms(SPackedGeomsHeader* header)
{
    m_resourceCount = 0;
    m_usageCount = 0;
    unsigned int ranges = header->m_lGeomResourcesHeadersOffset;
    unsigned int usage = header->m_lGeomResourcesOffset;
    if (ranges)
    {
        const PackedGeomArray<SGeomResourcesHeader>* table =
            PackedGeomArray<SGeomResourcesHeader>::At(header, ranges);
        unsigned int count = table->count;
        m_resources = new SGeomResourcesHeader[count];
        m_resourceCount = count;
        memcpy(m_resources, table->Entries(), count * sizeof(*m_resources));
    }
    if (usage)
    {
        const PackedGeomArray<SGeomResources>* table =
            PackedGeomArray<SGeomResources>::At(header, usage);
        unsigned int count = table->count;
        m_usage = new SGeomResources[count];
        m_usageCount = count;
        memcpy(m_usage, table->Entries(), count * sizeof(*m_usage));
    }
}

void ZGeomBuffer::SaveResourceUsage(ZSaveGame* save)
{
    for (unsigned int i = 0; i != m_usageCount; ++i)
        save->Add(m_usage[i].m_lNrUnusedGeoms);
}

void ZGeomBuffer::LoadResourceUsage(ZLoadGame* load)
{
    for (unsigned int i = 0; i != m_usageCount; ++i)
        load->Get(&m_usage[i].m_lNrUnusedGeoms);
}

static inline SGeomResources* FindUsage(SGeomResources* usage, SGeomResourcesHeader* range, const unsigned int& key)
{
    SGeomResources* current = usage + range->m_lGeomResourcesStart;
    unsigned int count = range->m_lNrGeomResources;
    unsigned int type = key;
    unsigned int i;
    for (i = 0; i != count; ++current, ++i)
        if (current->m_lGeomType == type)
            break;
    if (i == count)
        return 0;
    return current;
}

ZBaseGeom* ZGeomBuffer::AllocResourceGeom(const char* name, unsigned int id, unsigned int type)
{
    unsigned char index;
    SGeomResourcesHeader* range = 0;
    for (index = 0; index != m_resourceCount; ++index)
        if (m_resources[index].m_lId == id)
        {
            range = m_resources + index;
            break;
        }
    if (!range)
        return 0;
    SGeomResources* current = FindUsage(m_usage, range, type);
    if (!current || !current->m_lNrUnusedGeoms)
        return 0;
    --current->m_lNrUnusedGeoms;
    ZBaseGeom* base = AllocBaseGeom();
    AllocGeom(name, type, base);
    base->m_bGeomResourceNr = index + 1;
    return base;
}

unsigned int g_lDeleteGeomType;

void ZGeomBuffer::SetDeleteGeomType(unsigned int type)
{
    g_lDeleteGeomType = type;
}

void ZGeomBuffer::FreeResourceGeom(ZBaseGeom* base)
{
    if (base->m_bGeomResourceNr)
    {
        SGeomResourcesHeader* range = m_resources + base->m_bGeomResourceNr - 1;
        if (range)
        {
            SGeomResources* current = FindUsage(m_usage, range, g_lDeleteGeomType);
            if (current)
            {
                ++current->m_lNrUnusedGeoms;
                base->m_bGeomResourceNr = 0;
                FreeGeom(base);
            }
        }
    }
}

ZBaseGeom* ZGeomBuffer::AllocGeom(const char* name, int type, ZBaseGeom* base)
{
    ZGEOMCLASSINFO* info = g_pSysInterface->m_engine->GetClassInfo(type);
    return AllocGeom(name, info, base, 0);
}

ZBaseGeom* ZGeomBuffer::AllocGeom(const char* name, const char* type, ZBaseGeom* base, ZGEOM* extra)
{
    ZCLASSINFO* info = g_pSysInterface->m_engine->GetClassInfo(type, CIT_GeomClass);
    return AllocGeom(name, static_cast<ZGEOMCLASSINFO*>(info), base, extra);
}

ZBaseGeom* ZGeomBuffer::AllocGeom(const char* name, ZGEOMCLASSINFO* info, ZBaseGeom* base, ZGEOM* extra)
{
    // Earlier geombuffer.cpp line 2530 warns when this returns true.
    // Retail and SLUS retain the call and discard its result.
    GeomCreationLocked();
    static bool bAllocGeomLock = false;
    if (bAllocGeomLock)
        ModuleDebugBreak();
    bAllocGeomLock = true;
    if (!info)
    {
        bAllocGeomLock = false;
        return 0;
    }
    if (!base)
        base = AllocBaseGeom();
    info->AllocOne(name, base, extra);
    bAllocGeomLock = false;
    return base;
}

// A REFTAB key and the one extra word returned by Add.
struct ClassCount
{
    ZNonResourceClassInfo* info;
    unsigned int count;
};

static inline void CountClass(REFTAB& classes, ZNonResourceClassInfo* info)
{
    unsigned int key = reinterpret_cast<unsigned int>(info);
    ClassCount* entry = reinterpret_cast<ClassCount*>(classes.REFTAB::Find(key));
    if (entry)
        ++entry->count;
    else
        *classes.REFTAB::Add(key) = 1;
}

// The release builds retain the descending traversal even without printing.
static inline void DrainClassCounts(REFTAB& classes)
{
    while (classes.REFTAB::Count())
    {
        RefRun it;
        unsigned int largest = 0;
        ClassCount* best = 0;
        classes.REFTAB::RunInitNxtRef(&it);
        while (ClassCount* entry = reinterpret_cast<ClassCount*>(classes.REFTAB::RunNxtRefPtr(&it)))
        {
            ZNonResourceClassInfo* info = entry->info;
            unsigned int bytes = (info->Size() + sizeof(ZBaseGeom)) * entry->count;
            if (largest < bytes)
            {
                largest = bytes;
                best = entry;
            }
        }
        ZNonResourceClassInfo* info = best->info;
        classes.REFTAB::Remove(reinterpret_cast<unsigned int>(info));
    }
}

static __forceinline void CountEventClasses(REFTAB& classes, ZGEOM* extra)
{
    if (!extra || !extra->m_events || !extra->m_events->m_events)
        return;

    // VC6 folds the second test, but deleting either test changes register use.
    REFTAB* const& events = extra->m_events->m_events;
    if (events)
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        unsigned int ref = extra->m_events->m_events->RunNxtRef(&it);
        while (it._RunPtr)
        {
            ZBaseConRout* event = static_cast<ZBaseConRout*>(ResolveReference(ref));
            if (!event->m_classCall && event->m_routInfo)
                CountClass(classes, event->m_routInfo);
            ref = extra->m_events->m_events->RunNxtRef(&it);
        }
    }
}

static __forceinline void CountGeomClass(REFTAB& classes, ZBaseGeom* geom)
{
    ZGEOM* extra = geom->m_pExtraGeom;
    if (!extra || !extra->m_classInfo)
        return;
    CountClass(classes, extra->m_classInfo);
    if (!(geom->Control() & BaseGeomControl::StaticStorage))
    {
        if (geom->IsDerivedFrom(ZGROUP::TypeID))
            geom->m_pExtraGeom->ZGEOM::PrintStatus(0, 0);
        else
            geom->m_pExtraGeom->PrintStatus(0, 0);
    }
}

// Reload the packed buffer for each nonempty byte, including after callbacks.
static inline void CountClasses(const SWorkSaveVars& work, ZQElemsBuffer* const& packed,
    REFTAB& classes, bool countEvents)
{
    for (unsigned int i = 0; i != work.m_lBitBufferSize; ++i)
    {
        if (!work.m_pWorkBitBuffer[i])
            continue;

        unsigned int bits = work.m_pWorkBitBuffer[i];
        unsigned int bit = 1;
        ZBaseGeom* geom = reinterpret_cast<ZBaseGeom*>(packed->GetBufferPtr()) + i * 8;
        for (; bit <= 128; bit <<= 1, ++geom)
        {
            if (!(bits & bit) || (geom->Control() & BaseGeomControl::FreeSlot))
                continue;
            if (countEvents)
                CountEventClasses(classes, geom->m_pExtraGeom);
            else
                CountGeomClass(classes, geom);
        }
    }
}

void ZGeomBuffer::DumpGeomMem()
{
    unsigned int baseSize = m_packed->GetBufferSize();
    SWorkSaveVars work;
    unsigned int count = baseSize / sizeof(ZBaseGeom);
    AllocateSaveBits(work, count);
    // Recomputing the byte count lets VC6 move the shift count before the branch.
    MaskLastByte(work.m_pWorkBitBuffer, (count + 7) >> 3, count);
    ClearFreeBaseGeoms(work.m_pWorkBitBuffer);

    REFTAB classes(64, 1);
    CountClasses(work, m_packed, classes, false);
    DrainClassCounts(classes);
    FreeSaveBits(work);
}

void ZGeomBuffer::DumpEventMem()
{
    SWorkSaveVars work;
    unsigned int count = m_packed->GetBufferSize() / sizeof(ZBaseGeom);
    AllocateSaveBits(work, count);
    MaskLastByte(work.m_pWorkBitBuffer, work.m_lBitBufferSize, count);
    ClearFreeBaseGeoms(work.m_pWorkBitBuffer);

    REFTAB classes(64, 1);
    CountClasses(work, m_packed, classes, true);
    DrainClassCounts(classes);
    FreeSaveBits(work);
}

void ZGeomBuffer::InitRoomListBuffer()
{
    m_roomCount = 0;
    m_rooms = new SBaseGeomRoomList[510];
    m_roomIndices = new unsigned short[510];
    for (unsigned short i = 0; i != 510; ++i)
        m_roomIndices[i] = i;
}

#include "engine/zstdlib/zbasegeom_roomlist.h"

SBaseGeomRoomList* ZGeomBuffer::AllocRoomList()
{
    if (m_roomCount >= 510)
        return 0;
    SBaseGeomRoomList* list = m_rooms + m_roomIndices[m_roomCount++];
    list->Init();
    return list;
}

unsigned short ZGeomBuffer::GetRoomListNr(SBaseGeomRoomList* list)
{
    if (list)
        return (list - m_rooms) + 1;
    return 0;
}

SBaseGeomRoomList* ZGeomBuffer::GetRoomList(unsigned short index)
{
    return index ? m_rooms + index - 1 : 0;
}

void ZGeomBuffer::FreeRoomList(SBaseGeomRoomList* list)
{
    if (list)
        m_roomIndices[--m_roomCount] = list - m_rooms;
}

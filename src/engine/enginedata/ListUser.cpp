#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zenvironment.h"
#include "ListUser.h"
#include "packedgeomref.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/quicksort.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/system/sysinterface.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/zstdlib/zmath.h"
#include <string.h>
#include "engine/geomsbase/geomcenter.h"

enum
{
    LastMember = 1,
    RangeStart = 2,
    MemberTags = 7,
    CatchCapacity = 512
};

static inline unsigned int* Block(unsigned int value)
{
    return reinterpret_cast<unsigned int*>(value);
}

static inline unsigned int TotalMembers(unsigned int counts)
{
    return (counts & 0xffff) + (counts >> 16);
}

static inline void ClearBlock(unsigned int* block)
{
    block[0] = 0;
    block[1] = 0;
    block[2] = 0;
    block[3] = 0;
}

void __fastcall Merge(unsigned int* out, unsigned int* first, unsigned int nFirst,
                      unsigned int* second, unsigned int nSecond);

void CListUser::AnalyzeCatch(unsigned int count, void* node)
{
    if (count > 1)
        QuickSort(m_catch, 0, count - 1);
    ZBaseGeom* geom = static_cast<ZBaseGeom*>(node);
    unsigned int id = geom->ListId();
    unsigned int sizes = PriUnfoldList(m_unfold, id);
    unsigned int nDynamic = sizes >> 16;
    unsigned int nStatic = sizes & 0xffff;
    if (nDynamic > 1)
        QuickSort(m_unfold, nStatic, nStatic + nDynamic - 1);
    Merge(m_merged, m_unfold, nStatic, m_unfold + nStatic, nDynamic);

    unsigned int total = nStatic + nDynamic;
    // Cancel unchanged pairs before connecting any new members.
    unsigned int* old = m_merged;
    unsigned int* current = m_catch;
    while (old < m_merged + total)
    {
        Member(*old)->SetUpdateLight(true);
        if (m_catch + count != current && *old >= *current)
        {
            if (*old == *current)
            {
                *current = 0;
                ++old;
            }
            ++current;
        }
        else
        {
            DisconnectFromList(Member(*old)->ListId(), node);
            DisconnectFromList(id, Member(*old));
            ++old;
        }
    }

    unsigned int added = 0;
    for (unsigned int i = 0; i < count; ++i)
    {
        if (m_catch[i])
        {
            if (i != added)
                m_catch[added] = m_catch[i];
            ++added;
        }
    }
    unsigned int newCount = added;
    if (newCount > 0)
    {
        unsigned int connected = ConnectBatchToList(id, m_catch, newCount);
        if (connected < newCount)
        {
            for (unsigned int j = 0; j < connected; ++j)
            {
                ZBaseGeom* other = Member(m_catch[j]);
                other->SetUpdateLight(true);
                DisconnectFromList(id, other);
            }
            newCount = 0;
        }
    }
    for (unsigned int j = 0; j < newCount; ++j)
    {
        ZBaseGeom* other = Member(m_catch[j]);
        unsigned int otherId = other->ListId();
        bool success = ConnectToList(otherId, node);
        other->SetUpdateLight(true);
        if (!success)
        {
            DisconnectFromList(otherId, node);
            DisconnectFromList(id, other);
        }
    }
    geom->SetUpdateLight(true);
}

void __fastcall Merge(unsigned int* out, unsigned int* first, unsigned int nFirst,
                      unsigned int* second, unsigned int nSecond)
{
    unsigned int* firstEnd = first + nFirst;
    unsigned int* secondEnd = second + nSecond;
    bool haveFirst = firstEnd != first;
    bool haveSecond = secondEnd != second;
    while (haveFirst && haveSecond)
    {
        if (*first <= *second)
        {
            *out++ = *first++;
            haveFirst = firstEnd != first;
        }
        else
        {
            *out++ = *second++;
            haveSecond = secondEnd != second;
        }
    }
    while (firstEnd != first)
        *out++ = *first++;
    while (secondEnd != second)
        *out++ = *second++;
}

bool CListUser::IsNodeInList(unsigned int id, void* node)
{
    bool found = false;
    if (IsNodeInDynamicList(id, node))
        found = true;
    else if (IsNodeInStaticList(id, node))
        found = true;
    return found;
}

unsigned int* CListUser::UnfoldList(unsigned int* count, unsigned int id)
{
    *count = TotalMembers(PriUnfoldList(m_unfold, id));
    return m_unfold;
}

unsigned int* CListUser::GetCatchBuffer(unsigned int* capacity)
{
    *capacity = m_capacity;
    return m_catch;
}

void CListUser::DisconnectFromAllMembers(void* node)
{
    ZBaseGeom* geom = static_cast<ZBaseGeom*>(node);
    unsigned int id = geom->ListId();
    unsigned int count = TotalMembers(PriUnfoldList(m_unfold, id));
    for (unsigned int i = 0; i < count; ++i)
    {
        ZBaseGeom* other = Member(m_unfold[i]);
        other->SetUpdateLight(true);
        DisconnectFromList(other->ListId(), node);
    }
    unsigned int* list = m_buffer + id;
    unsigned int* block = Block(*list);
    list[1] = LastMember;
    while (block)
    {
        unsigned int* old = block;
        block = Block(block[3]);
        DeAlloc(old);
    }
    *list = 0;
    geom->SetUpdateLight(true);
}

void CListUser::NotifyAllMembers(void* node)
{
    ZBaseGeom* geom = static_cast<ZBaseGeom*>(node);
    unsigned int id = geom->ListId();
    unsigned int count = TotalMembers(PriUnfoldList(m_unfold, id));
    for (unsigned int i = 0; i < count; ++i)
        Member(m_unfold[i])->SetUpdateLight(true);
    geom->SetUpdateLight(true);
}

bool CListUser::DisconnectFromList(unsigned int id, void* node)
{
    bool removed = false;
    if (!(DisconnectFromDynamicList(id, node) & 1))
        removed = true;
    else if (!(DisconnectFromStaticList(id, node) & 1))
        removed = true;
    return removed;
}

unsigned int CListUser::PriUnfoldList(unsigned int* out, unsigned int id)
{
    unsigned int count = 0;
    unsigned int* base = m_buffer + id;
    unsigned int* block = Block(*base);
    unsigned int* list = base + 1;
    unsigned int value;
    // Bit zero terminates the list. Bit one starts a contiguous range.
    unsigned char last;
    do
    {
        value = *list++;
        last = (unsigned char)value;
        unsigned int member = value & ~MemberTags;
        out[count++] = member;
        if (value & RangeStart)
        {
            member += sizeof(ZBaseGeom);
            while (member < (*list & ~MemberTags))
            {
                out[count++] = member;
                member += sizeof(ZBaseGeom);
            }
        }
    } while ((last ^ LastMember) & LastMember);
    if (!out[0])
        count = 0;
    // Each dynamic block holds three members followed by a link.
    unsigned int nStatic = count;
    if (block)
    {
        unsigned int* next = out + count;
        unsigned int* current = block;
        do
        {
            *next++ = *current++;
            *next++ = *current++;
            *next++ = *current++;
            count += 3;
            current = Block(*current);
        } while (current);
        if (!next[-1])
        {
            --count;
            if (!next[-2])
                --count;
        }
    }
    return ((count - nStatic) << 16) | nStatic;
}

bool CListUser::ConnectToList(unsigned int id, void* node)
{
    unsigned int entry = MemberWord(node);
    return ConnectBatchToList(id, &entry, 1) == 1;
}

unsigned int CListUser::ConnectBatchToList(unsigned int id, unsigned int* nodes, int count)
{
    unsigned int* list = m_buffer + id;
    unsigned int* block = Block(*list);
    if (!block)
    {
        block = static_cast<unsigned int*>(Alloc());
        if (!block)
            return 0;
        *list = reinterpret_cast<unsigned int>(block);
        ClearBlock(block);
    }
    else
    {
        while (block[3])
            block = Block(block[3]);
        if (block[2])
        {
            block[3] = reinterpret_cast<unsigned int>(Alloc());
            if (!block[3])
                return 0;
            block = Block(block[3]);
            ClearBlock(block);
        }
    }
    int index = 2;
    if (!block[1])
    {
        index = 1;
        if (!block[0])
            index = 0;
    }
    unsigned int left = count;
    while (left > 0)
    {
        while (index < 3)
        {
            block[index] = nodes[--left];
            if (!left)
                break;
            ++index;
        }
        if (left > 0)
        {
            block[3] = reinterpret_cast<unsigned int>(Alloc());
            block = Block(block[3]);
            if (!block)
                return count - left;
            ClearBlock(block);
            index = 0;
        }
    }
    return count;
}

inline unsigned int CListUser::DisconnectFromDynamicList(unsigned int id, void* node)
{
    return TrackDownInDynamicList(id, node, true);
}

inline bool CListUser::IsNodeInDynamicList(unsigned int id, void* node)
{
    return (TrackDownInDynamicList(id, node, false) ^ 1) & 1;
}

unsigned int CListUser::TrackDownInDynamicList(unsigned int id, void* node, bool remove)
{
    unsigned int result = 1;
    unsigned int* list = m_buffer + id;
    unsigned int* block = Block(*list);
    unsigned int* previous = 0;
    bool found = false;
    if (block)
    {
        unsigned int member = MemberWord(node);
        unsigned int index;
        while (!found && block)
        {
            found = true;
            if (block[0] == member)
                index = 0;
            else if (block[1] == member)
                index = 1;
            else if (block[2] == member)
                index = 2;
            else
            {
                previous = block;
                block = Block(block[3]);
                found = false;
            }
        }
        if (found && remove)
        {
            // Compact the remainder across all three-member blocks.
            block[index] = 0;
            unsigned int* hole = block + index;
            unsigned int* next;
            if (index < 2)
            {
                next = hole + 1;
                ++index;
            }
            else
            {
                next = Block(block[3]);
                index = 0;
                if (next)
                {
                    previous = block;
                    block = next;
                }
            }
            while (next)
            {
                for (int i = index; i < 3; ++i)
                {
                    *hole = *next;
                    hole = next++;
                }
                next = Block(*next);
                index = 0;
                if (next)
                {
                    previous = block;
                    block = next;
                }
            }
            *hole = 0;
            if (!block[0] && !block[1] && !block[2])
            {
                if (!previous)
                    *list = 0;
                else
                    previous[3] = 0;
                DeAlloc(block);
            }
        }
    }
    if (found)
        result = 0;
    return result;
}

inline unsigned int CListUser::DisconnectFromStaticList(unsigned int id, void* node)
{
    return TrackDownInStaticList(id, node, true);
}

inline bool CListUser::IsNodeInStaticList(unsigned int id, void* node)
{
    return (TrackDownInStaticList(id, node, false) ^ 1) & 1;
}

unsigned int CListUser::TrackDownInStaticList(unsigned int id, void* node, bool remove)
{
    unsigned int result = 1;
    bool found = false;
    unsigned int* start = m_buffer + id;
    unsigned int* entry = start + 1;
    unsigned int value = MemberWord(node);
    bool last, range;
    do
    {
        last = (*entry & LastMember) != 0;
        range = (*entry & RangeStart) != 0;
        unsigned int first = *entry & ~MemberTags;
        if (!range)
        {
            if (first == value)
                found = true;
            else
                ++entry;
        }
        else if (first <= value && value <= (entry[1] & ~MemberTags))
            found = true;
        else
        {
            last = (entry[1] & LastMember) != 0;
            entry += 2;
        }
    } while (!last && !found);
    if (found == true && remove)
        result = QuickStaticDelete(id, entry, node, range);
    else if (found)
        result = 0;
    return result;
}

inline unsigned int CListUser::QuickStaticDelete(unsigned int id, unsigned int* entry, void* node, bool range)
{
    unsigned int* start = m_buffer + id;
    unsigned int value = MemberWord(node);
    unsigned int result = 0;
    if (!range)
    {
        if (!(*entry & LastMember))
        {
            ClearHoleInStaticList(entry);
            result = 4;
        }
        else if (start + 1 < entry)
            entry[-1] |= LastMember;
        else
            *entry = LastMember;
    }
    else
    {
        unsigned int first = entry[0] & ~MemberTags;
        unsigned int end = entry[1] & ~MemberTags;
        unsigned int right = end - value;
        unsigned int left = value - first;
        unsigned int moveFirst, moveLast;
        // Keep the longer run static. Ties move the higher addresses.
        if (value - first >= end - value)
        {
            left -= sizeof(ZBaseGeom);
            moveFirst = value + sizeof(ZBaseGeom);
            moveLast = end;
            if (left < 2 * sizeof(ZBaseGeom))
            {
                entry[0] &= ~RangeStart;
                result = 2;
            }
            // The original suppresses the transfer if no lower span remains.
            if (!left)
                moveLast = 0;
            else
                entry[1] = (value - sizeof(ZBaseGeom)) | (entry[1] & MemberTags);
        }
        else
        {
            right -= sizeof(ZBaseGeom);
            moveFirst = first;
            moveLast = value - sizeof(ZBaseGeom);
            if (right < 2 * sizeof(ZBaseGeom))
            {
                entry[0] &= ~RangeStart;
                result = 2;
            }
            entry[0] = (value + sizeof(ZBaseGeom)) | (entry[0] & MemberTags);
        }
        for (unsigned int current = moveFirst; current <= moveLast; current += sizeof(ZBaseGeom))
            ConnectToList(id, Member(current));
    }
    return result;
}

unsigned int CListUser::AddRuntimeMember(void* node)
{
    unsigned int* list = static_cast<unsigned int*>(m_runtimePool->Alloc());
    if (!list)
        return 0;
    list[0] = 0;
    list[1] = LastMember;
    return (reinterpret_cast<unsigned int>(list) - reinterpret_cast<unsigned int>(m_buffer)) / sizeof(*list);
}

void CListUser::RemoveRuntimeMember(void* node)
{
    DisconnectFromAllMembers(node);
    ZBaseGeom* geom = static_cast<ZBaseGeom*>(node);
    m_runtimePool->DeAlloc(m_buffer + geom->ListId());
    geom->SetListId(0);
}

void CListUser::ClearHoleInStaticList(unsigned int* hole)
{
    do
    {
        *hole = hole[1];
        ++hole;
    } while (!(*hole & LastMember));
}

unsigned int CListUser::GetTotalBufferSize()
{
    return m_dynamicSize + m_runtimeSize + m_staticSize;
}

unsigned int* CListUser::GetFullBuffer()
{
    return m_buffer;
}

void CListUser::ConvertOffsetsToRefs(const unsigned int* context)
{
    unsigned int* current = m_buffer + 4;
    while (current < m_buffer + m_staticSize)
    {
        ConvertInDynamicBuf(*current, context);
        ++current;
        unsigned int value;
        do
        {
            value = *current;
            FixMember(current++, value, context);
        } while (!(value & LastMember));
    }
}

void CListUser::ConvertInDynamicBuf(unsigned int first, const unsigned int* context)
{
    unsigned int* block = Block(first);
    while (block)
    {
        FixMember(block, *block, context);
        ++block;
        FixMember(block, *block, context);
        ++block;
        FixMember(block, *block, context);
        block = Block(block[1]);
    }
}

void CListUser::FixMember(unsigned int* target, unsigned int value, const unsigned int* context)
{
    unsigned int offset = value & ~MemberTags;
    if (offset)
    {
        // Static list offsets start at 16. The first geometry follows the root.
        ZBaseGeom* geom = g_pSysInterface->m_engine->GeomRefToBasePtr(
            PackedGeomRef::FromOffset(offset - 16 + sizeof(ZBaseGeom)));
        *target = MemberWord(geom) | (value & MemberTags);
    }
}

CListUser::CListUser(void* buffer)
{
    if (!buffer)
    {
        m_catch = 0;
        return;
    }

    unsigned int* words = static_cast<unsigned int*>(buffer);
    m_staticSize = words[0];
    m_dynamicSize = words[1];
    m_runtimeSize = words[2];
    m_buffer = words;
    m_runtimePool = 0;
    m_runtimePool = new CMemPool;
    Init(16, m_dynamicSize * sizeof(unsigned int) / 16,
        m_buffer + m_staticSize + m_runtimeSize, 1);
    m_runtimePool->Init(8, m_runtimeSize * sizeof(unsigned int) / 8,
        m_buffer + m_staticSize, 1);
    m_dynamicBuffer = static_cast<unsigned int*>(GetPtrFromBlockNum(0));
    m_capacity = CatchCapacity;
    m_catch = 0;
    m_catch = new unsigned int[3 * m_capacity];
    m_unfold = m_catch + m_capacity;
    m_merged = m_unfold + m_capacity;
}

CListUser::~CListUser()
{
    if (m_catch)
    {
        delete[] m_catch;
        delete m_runtimePool;
        delete[] m_buffer;
    }
}

CListUserEditor::CListUserEditor(REFTAB* refs) : CListUser(0)
{
    if (refs)
    {
        RefRun run;
        refs->RunInitNxtRef(&run);
        for (unsigned int ref = refs->RunNxtRef(&run); run._RunPtr; ref = refs->RunNxtRef(&run))
        {
            ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (geom)
            {
                ZBaseGeom* base = geom->m_pBaseGeom;
                base->SetListId(MemberWord(base));
            }
        }
    }
}

unsigned int CListUserEditor::AddRuntimeMember(void* node)
{
    return MemberWord(node);
}

// The reference preserves reloads of the child advanced by RecurGetNext.
static inline void ReadWorldBox(const ZBaseGeom* const& geom, float* matrix, float* center, float* size)
{
    mreset(matrix);
    REH2_READ_GEOM_BOX(geom, center, size);
    geom->GetRootMatPos(matrix, center);
}

unsigned int* CListUserEditor::UnfoldList(unsigned int* count, unsigned int id)
{
    *count = 0;
    if (!id)
        return 0;
    ZBaseGeom* geom = Member(id);
    float matrix[9], center[3], size[3];
    ReadWorldBox(geom, matrix, center, size);

    ZGEOM* room = geom->GetGeom();
    while (!room->IsDerivedFrom(ZROOM::TypeID))
        room = room->Parent();
    const ZBaseGeom* child;
    ZGEOM* parent = room;
    // The last ZENVIRONMENT before the nested groups has priority.
    bool found = false;
    for (; parent && !found; parent = parent->Parent())
    {
        child = static_cast<ZGROUP*>(parent)->m_last;
        while (ForNotGroupsCheck(child))
        {
            if (child->GetType() == ZENVIRONMENT::TypeID)
            {
                m_lights[(*count)++] = MemberWord(child);
                found = true;
                break;
            }
            child = const_cast<ZBaseGeom*>(child)->GetPrev();
        }
    }

    child = room->m_pBaseGeom;
    while (child)
    {
        ZGEOM* extra = child->GetGeom();
        if (extra && (extra->m_classInfo->Type() & GeomType::Light))
        {
            float other[9], pos[3];
            memcpy(pos, center, sizeof(pos));
            mcpy(other, matrix);
            extra->GetLocalMatPos(other, pos);
            ZBaseGeom* light = extra->m_pBaseGeom;
            if (rectBoxColi(light->Mat(), light->Cen(), light->Size(), other, pos, size))
            {
                if (*count == MaxLights)
                {
                    // Earlier ListUser.cpp line 1057 passes this argument to
                    // UPrintFOnce("WARNING: More than 8 lights on %s", ...).
                    geom->Name();
                    break;
                }
                m_lights[(*count)++] = MemberWord(child);
            }
        }
        room->RecurGetNext(&child);
    }
    return m_lights;
}

static inline void RefreshLightList(ZBaseGeom* member)
{
    member->SetUpdateLight(false);
    member->SetUpdateLight(true);
}

void CListUserEditor::NotifyAllMembers(void* node)
{
    ZBaseGeom* geom = static_cast<ZBaseGeom*>(node);
    const ZBaseGeom* child;
    if (!(geom->GetType() & GeomType::Light))
    {
        if (geom->GetType() & GeomType::Group)
        {
            ZGEOM* group = geom->GetGeom();
            child = group->m_pBaseGeom;
            while (child)
            {
                RefreshLightList(const_cast<ZBaseGeom*>(child));
                group->RecurGetNext(&child);
            }
        }
        else
            geom->SetUpdateLight(true);
        return;
    }
    ZGEOM* room = geom->GetGeom();
    while (room && !room->IsDerivedFrom(ZROOM::TypeID))
        room = room->Parent();
    if (!room)
        return;

    float matrix[9], center[3], size[3];
    ReadWorldBox(geom, matrix, center, size);
    child = room->m_pBaseGeom;
    while (child)
    {
        if (child->GetGeom())
        {
            float other[9], pos[3], extent[3];
            ReadWorldBox(child, other, pos, extent);
            if (rectBoxColi(matrix, center, size, other, pos, extent))
            {
                RefreshLightList(const_cast<ZBaseGeom*>(child));
            }
        }
        room->RecurGetNext(&child);
    }
}

void CListUserEditor::DisconnectFromAllMembers(void* node)
{
    NotifyAllMembers(node);
}

unsigned int* CListUserEditor::GetCatchBuffer(unsigned int* capacity)
{
    static unsigned int buffer[CatchCapacity];
    *capacity = CatchCapacity;
    return buffer;
}

#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/sound.h"
#include "engine/zstdlib/AllocRef.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"

#include <string.h>

ZSoundObjectManager::ZSoundObjectManager()
{
    m_refs = 0;
    m_indices = 0;
    m_pool = 0;
    m_free = 0;
    m_count = 0;
    Initialize();
}

ZSoundObjectManager::~ZSoundObjectManager()
{
    if (m_refs)
        delete m_refs;
    if (m_indices)
        delete[] m_indices;
    if (m_pool)
        delete[] reinterpret_cast<char*>(m_pool);
}

void ZSoundObjectManager::Initialize()
{
    Reset();
    if (!m_pool)
        m_pool = reinterpret_cast<ZSoundObject*>(new char[Capacity * sizeof(ZSoundObject)]);
    int i;
    for (i = 0; i < Capacity - 1; ++i)
    {
        m_next[i] = i + 1;
        ::new (m_pool + i) ZSoundObject;
        m_pool[i].m_ref = 0;
    }
    m_next[i] = -1;
    m_pool[i].m_ref = 0;
    CheckAndInitRefs();
}

void ZSoundObjectManager::Load(ZLoadGame& game)
{
    Initialize();
    game >> m_count;
    int i;
    for (i = 0; i < m_count; ++i)
    {
        ZSoundObject* sound = &m_pool[i];
        game >> sound->m_owner;
        game >> sound->m_ref;
        game >> sound->m_position;
        game >> sound->m_direction;
        game >> sound->m_group;
        game >> sound->m_parent;
        game >> sound->m_flags;
        game >> sound->m_hotSpot;
        game >> sound->m_fallOff;
        game >> sound->m_coneOutsideVolume;
        game >> sound->m_lpCutOffFreq;
        game >> sound->m_minDistance;
        game >> sound->m_maxDistance;
        game >> sound->m_pitchDelta;
        game >> sound->m_pitch;
        game >> sound->m_pan;
        game >> sound->m_state;
        game >> sound->m_type;
        game >> sound->m_time;
        game >> sound->m_duration;
        game >> sound->m_delay;
        game >> sound->m_wave;
        game >> sound->m_originalWave;
        game >> sound->m_level;
        game >> sound->m_volume;
        sound->m_canPlayIn = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_chains.LoadRefChain(game);
        sound->m_dontPlayIn = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_chains.LoadRefChain(game);
        sound->m_notify = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_chains.LoadRefChain(game);
        sound->m_pathCount = 0;
    }
    m_free = i;
    game >> m_refs->m_lActRefNr;
    game >> m_refs->m_lRefAnd;
    game >> m_refs->m_lRefShift;
    game >> *m_refs->m_pRefStack;
    game.Get(m_refs->m_pUsedRefs, (m_refs->m_lRefAnd + 1) * sizeof(unsigned int));
    game.Get(m_indices, (m_refs->m_lRefAnd + 1) * sizeof(int));
}

void ZSoundObjectManager::Save(ZSaveGame& game)
{
    game << m_count;
    int indices[Capacity];
    int count = 0;
    memset(indices, 0, sizeof(indices));
    for (int i = 0; i < Capacity; ++i)
    {
        if (!m_pool[i].m_ref)
            continue;
        ZSoundObject* sound = &m_pool[i];
        unsigned int flags = sound->m_flags & ~ZSoundObject::Paused;
        game << sound->m_owner;
        game << sound->m_ref;
        game << sound->m_position;
        game << sound->m_direction;
        game << sound->m_group;
        game << sound->m_parent;
        game << flags;
        game << sound->m_hotSpot;
        game << sound->m_fallOff;
        game << sound->m_coneOutsideVolume;
        game << sound->m_lpCutOffFreq;
        game << sound->m_minDistance;
        game << sound->m_maxDistance;
        game << sound->m_pitchDelta;
        game << sound->m_pitch;
        game << sound->m_pan;
        game << sound->m_state;
        game << sound->m_type;
        game << g_pSysInterface->m_time;
        unsigned int waveId = sound->m_wave;
        SWave* wave = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->GetWave(
            g_pSysInterface->m_sound->GetSound(waveId));
        float duration = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->GetWaveDuration(wave);
        game << duration;
        game << sound->m_delay;
        game << sound->m_wave;
        game << sound->m_originalWave;
        game << sound->m_level;
        game << sound->m_volume;
        static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_chains.SaveRefChain(game, sound->m_canPlayIn);
        static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_chains.SaveRefChain(game, sound->m_dontPlayIn);
        static_cast<ZDllSound*>(g_pSysInterface->m_sound)->m_chains.SaveRefChain(game, sound->m_notify);
        indices[m_refs->m_lRefAnd & sound->m_ref] = count++;
    }
    game << m_refs->m_lActRefNr;
    game << m_refs->m_lRefAnd;
    game << m_refs->m_lRefShift;
    game << *m_refs->m_pRefStack;
    game.Add(m_refs->m_pUsedRefs, (m_refs->m_lRefAnd + 1) * sizeof(unsigned int));
    game.Add(indices, (m_refs->m_lRefAnd + 1) * sizeof(int));
}

void ZSoundObjectManager::PopScene()
{
    if (m_pool)
        delete[] reinterpret_cast<char*>(m_pool);
    m_pool = 0;
    CheckAndRemoveRefs();
    Reset();
}

void ZSoundObjectManager::Reset()
{
    m_free = 0;
    m_count = 0;
}

// Handle indices address the remap table. The mapped pool slot
// need not have the same number as the handle's low bits.
static inline int& SoundSlot(ZSoundObjectManager* objects, SREF ref)
{
    return objects->m_indices[objects->m_refs->m_lRefAnd & ref];
}

ZSoundObject* ZSoundObjectManager::ConvRefToPtr(SREF ref)
{
    if (!m_refs)
        return 0;
    if (!ref)
        return 0;
    if (!m_refs->CheckRefActive(ref))
        return 0;
    int i = SoundSlot(this, ref);
    if (i == -1)
        return 0;
    return &m_pool[i];
}

SREF ZSoundObjectManager::AllocateObject()
{
    if (m_count == Capacity)
        return 0;
    int i = m_free;
    m_free = m_next[i];
    SREF ref = m_refs->NewRef();
    SoundSlot(this, ref) = i;
    m_pool[i].m_ref = ref;
    m_pool[i].m_canPlayIn = 0;
    m_pool[i].m_dontPlayIn = 0;
    m_pool[i].m_notify = 0;
    m_pool[i].m_owner = 0;
    vset(m_pool[i].m_direction, 0.0f, 0.0f, 1.0f);
    vset(m_pool[i].m_rootDirection, 0.0f, 0.0f, 1.0f);
    ++m_count;
    return ref;
}

void ZSoundObjectManager::FreeObject(SREF ref)
{
    if (m_refs->FreeRef(ref))
    {
        int i = SoundSlot(this, ref);
        m_next[i] = m_free;
        m_pool[i].m_ref = 0;
        m_free = i;
        SoundSlot(this, ref) = -1;
        --m_count;
    }
}

void ZSoundObjectManager::CheckAndInitRefs()
{
    CheckAndRemoveRefs();
    m_refs = new ALLOCREF(9, Capacity);
    m_indices = new int[m_refs->m_lRefAnd + 1];
    // The Windows count is in bytes, despite the allocation of int entries.
    memset(m_indices, 0, m_refs->m_lRefAnd + 1);
    m_refs->m_bCheckLock = false;
}

void ZSoundObjectManager::CheckAndRemoveRefs()
{
    if (m_refs)
    {
        delete m_refs;
        delete[] m_indices;
        m_refs = 0;
        m_indices = 0;
    }
}

ZRefAlloc::ZRefAlloc()
{
    Initialize();
}

void ZRefAlloc::Initialize()
{
    m_free = 1;
    m_count = 0;
    int i;
    for (i = 1; i < Capacity - 1; ++i)
        m_entries[i].next = (i + 1) | End;
    m_entries[i].next = 0;
}

unsigned int ZRefAlloc::AllocRef()
{
    unsigned int& head = m_free;
    Entry* entry = &m_entries[m_free];
    unsigned int index = head;
    head = entry->next & ~End;
    ++m_count;
    entry->next = 0xfffffffe;
    return index;
}

void ZRefAlloc::FreeRef(unsigned int index)
{
    m_entries[index].next = m_free | End;
    m_free = index;
    --m_count;
}

unsigned int ZRefAlloc::AddToChain(unsigned int chain, REF ref)
{
    unsigned int index = AllocRef();
    m_entries[index].value = ref;
    if (chain == End || !chain)
    {
        m_entries[index].next = End;
        return index;
    }
    Entry* head = &m_entries[chain];
    m_entries[index].next = head->next;
    head->next = index;
    return chain;
}

void ZRefAlloc::FreeChain(unsigned int chain)
{
    while (chain != End)
    {
        unsigned int index = chain;
        chain = m_entries[index].next;
        FreeRef(index);
    }
}

int ZRefAlloc::GetChainLength(unsigned int chain)
{
    int count = 0;
    Entry* entry = GetEntry(chain);
    while (entry)
    {
        entry = GetEntry(entry->next);
        ++count;
    }
    return count;
}

void ZRefAlloc::SaveRefChain(ZSaveGame& game, unsigned int chain)
{
    game << GetChainLength(chain);
    for (Entry* entry = GetEntry(chain); entry; entry = GetEntry(entry->next))
        game << entry->value;
}

unsigned int ZRefAlloc::LoadRefChain(ZLoadGame& game)
{
    unsigned int chain = 0;
    int count;
    game >> count;
    while (count)
    {
        int value = 0;
        game >> value;
        chain = AddToChain(chain, value);
        --count;
    }
    return chain;
}

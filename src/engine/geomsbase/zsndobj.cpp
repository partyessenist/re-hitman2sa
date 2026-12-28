// The constructor calls TIMETYPE::operator= through ResetTime. ClassInit inlines it.
#pragma inline_depth(2)
#define REH2_SOURCE_FILE "Z:\\code\\engine\\geomsbase\\zsndobj.cpp"

#include "zsndobj.h"
#include "engine/drawing/renderbase.h"
#include "engine/zstdlib/dblk.h"
#include "engine/system/module_debug.h"
#include "engine/audio/audio.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/system/sysinterface.h"
#include "engine/audio/soundstate.h"
#include "engine/audio/sounddraw.inl"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_inline.h"

void ZSoundObject::CopyData(ZSoundObject* source)
{
    m_pitchDelta = source->m_pitchDelta;
    m_pitch = source->m_pitch;
    m_minDistance = source->m_minDistance;
    m_maxDistance = source->m_maxDistance;
    m_hotSpot = source->m_hotSpot;
    m_fallOff = source->m_fallOff;
    m_coneOutsideVolume = source->m_coneOutsideVolume;
    m_lpCutOffFreq = source->m_lpCutOffFreq;
    m_type = source->m_type;
    m_time = source->m_time;
    m_duration = source->m_duration;
    m_wave = source->m_wave;
    m_originalWave = source->m_originalWave;
    m_volume = source->m_volume;
    m_level = source->m_level;
    m_flags = source->m_flags;
    m_group = source->m_group;
    m_pan = source->m_pan;
    m_canPlayIn = source->m_canPlayIn;
    m_dontPlayIn = source->m_dontPlayIn;
    m_notify = source->m_notify;
}

void ZSoundObject::AddCanPlayIn(REF ref)
{
    m_canPlayIn = g_pSysInterface->m_sound->AddToRefChain(m_canPlayIn, ref);
    SetFlag(RoomFilter, true);
}

void ZSoundObject::AddDontPlayIn(REF ref)
{
    m_dontPlayIn = g_pSysInterface->m_sound->AddToRefChain(m_dontPlayIn, ref);
    SetFlag(RoomFilter, true);
}

void ZSoundObject::AddNotifyTarget(REF ref)
{
    m_notify = g_pSysInterface->m_sound->AddToRefChain(m_notify, ref);
}

void ZSoundObject::operator delete(void* pointer)
{
    g_pSysInterface->m_sound->DeleteSoundPtr(static_cast<ZSoundObject*>(pointer));
}

ZSoundObject::~ZSoundObject()
{
    if (!g_pSysInterface->m_sound || g_pSysInterface->m_sound->m_shuttingDown)
        return;
    if (m_owner)
    {
        ZSNDOBJ* owner = static_cast<ZSNDOBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(m_owner));
        if (owner)
        {
            owner->m_ref = 0;
            delete owner;
        }
    }
    if (m_notify && m_wave)
    {
        SSndMsg message;
        message.wave = m_wave;
        message.ref = g_pSysInterface->m_engine->SPtrToRef(this);
        g_pSysInterface->m_sound->NotifyStopped(m_notify, &message);
    }
    if (m_notify)
        g_pSysInterface->m_sound->FreeRefChain(m_notify);
    if (m_canPlayIn)
        g_pSysInterface->m_sound->FreeRefChain(m_canPlayIn);
    if (m_dontPlayIn)
        g_pSysInterface->m_sound->FreeRefChain(m_dontPlayIn);
    m_notify = 0;
    m_canPlayIn = 0;
    m_dontPlayIn = 0;
}

__declspec(dllexport) ZGEOMCLASSINFO ZSNDOBJ_ClassInfo("ZSNDOBJ", sizeof(ZSNDOBJ), "ZSTDOBJ", ZSNDOBJ::TypeID, 0, 0,
    ZGEOMAllocator<ZSNDOBJ>::AllocOne);

unsigned short ZSNDOBJ::m_msgActivateSound;
unsigned short ZSNDOBJ::m_msgDeactivateSound;

static const unsigned int SoundGeomClearMask =
    BaseGeomControl::RealtimeLight | BaseGeomControl::CastShadows |
    BaseGeomControl::ReceiveShadows | GeomCollision::Background | GeomCollision::Shot;

ZSNDOBJ::ZSNDOBJ(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSTDOBJ(info, name, base)
{
    m_pBaseGeom->SetControl(0, SoundGeomClearMask);
    m_msgActivateSound = REH2_REGISTER_MESSAGE("ActivateSound", 113);
    m_msgDeactivateSound = REH2_REGISTER_MESSAGE("DeactivateSound", 114);
    m_playing = true;
    m_ref = 0;
    if (g_pSysInterface->m_sound && !g_pSysInterface->m_engine->IsLoading())
    {
        m_sound = g_pSysInterface->m_sound->AllocateObject();
        m_sound->m_owner = g_pSysInterface->m_engine->GeomPtrToRef(this);
        m_sound->m_parent = 0;
        m_sound->m_flags = 0;
        m_sound->SetLooping(false);
        m_sound->ResetTime();
        m_sound->m_duration = 0;
        m_sound->m_type = SoundType::Spatial3D;
        m_sound->m_pan = 0;
        SetSoundLevels(m_sound);
        SetMinDistance(100.0f);
        REH2_INIT_PLAYBACK(m_sound);
        m_sound->m_state = SoundState::Idle;
        m_sound->m_originalWave = 0;
    }
    else
        m_sound = 0;
}

eGlobalTreeType ZSNDOBJ::GetBoundTreeType()
{
    return GT_None;
}

void ZSNDOBJ::Free()
{
    if (g_pSysInterface->m_sound && m_ref)
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(m_ref);
        if (sound)
        {
            sound->m_owner = 0;
            if (sound->m_ref)
                delete sound;
        }
    }
}

ZSNDOBJ::~ZSNDOBJ()
{
    Free();
}

void ZSNDOBJ::Start()
{
    if (!m_pBaseGeom->Active())
        return;
    if (!g_pSysInterface->m_sound)
    {
        delete this;
        return;
    }
    m_sound->m_state = SoundState::Idle;
    if (!g_pSysInterface->m_sound->AddNewPlayBuffer(m_ref))
    {
        ZSoundObject* sound = m_sound;
        // The Windows failure path preserves only the auto-delete bit.
        if (sound->m_flags &= ZSoundObject::AutoDelete)
            delete this;
        return;
    }
    vcpy(m_sound->m_position, m_pBaseGeom->Pos());
    vcpy(m_sound->m_direction, m_pBaseGeom->Mat());
    if (g_pSysInterface->m_engine->m_bSoundDisplay)
        Display(true);
    m_playing = true;
}

inline void ZSNDOBJ::SetRealPosition(float* position)
{
    vcpy(m_sound->m_position, position);
}

void ZSNDOBJ::Stop()
{
    if (g_pSysInterface->m_sound)
        g_pSysInterface->m_sound->RemovePlayBuffer(m_ref);
    m_playing = false;
}

void ZSNDOBJ::Activate(bool active)
{
    ZGEOM::Activate(active);
    if (active)
        Start();
    else
        Stop();
}

void ZSNDOBJ::ModifyGeomCon(int, int)
{
    m_pBaseGeom->SetControl(0, SoundGeomClearMask);
}

void ZSNDOBJ::CopyData(const ZGEOM* source)
{
    ZGEOM::CopyData(source);
    if (source->IsDerivedFrom(ZSNDOBJ::TypeID))
    {
        const ZSNDOBJ* other = static_cast<const ZSNDOBJ*>(source);
        m_playing = other->m_playing;
        if (g_pSysInterface->m_sound && m_sound)
            m_sound->CopyData(other->m_sound);
    }
}

void ZSNDOBJ::CopyDataBlock(DBLK* block)
{
    ZGEOM::CopyDataBlock(block);
    if (g_pSysInterface->m_sound && !g_pSysInterface->m_engine->IsLoading()
        && m_sound)
    {
        int kind;
        block->Get(&kind, 1);
        switch (kind)
        {
        case 0: m_sound->m_type = SoundType::Spatial3D; break;
        case 1: m_sound->m_type = SoundType::Panned2; break;
        case 2: m_sound->m_type = SoundType::Panned3; break;
        case 3: m_sound->m_type = SoundType::Global2D; break;
        default:
            ModuleDebugBreak();
            break;
        }
        block->Get(&m_sound->m_wave, 1);
        block->Get(&m_sound->m_hotSpot, 1);
        block->Get(&m_sound->m_fallOff, 1);
        block->Get(&m_sound->m_coneOutsideVolume, 1);
        block->Get(&m_sound->m_lpCutOffFreq, 1);
        if (block->GetType() == DataTag::Long)
        {
            // Earlier AutoAttach input. The release reader discards it.
            unsigned int autoAttach;
            block->Get(&autoAttach, 1);
        }
        if (block->GetType() == DataTag::Long)
        {
            int option = 0;
            block->Get(&option, 1);
            if (option)
                m_sound->SetLooping(true);
            block->Get(&m_sound->m_volume, 1);
            float distance;
            block->Get(&distance, 1);
            m_sound->SetMinDistance(distance);
            int group;
            block->Get(&group, 1);
            m_sound->m_group = group;

            block->Get(&option, 1);
            if (option)
                m_sound->SetAutoDelete(true);
            else
                m_sound->SetAutoDelete(false);
        }
    }
    block->NextBlock();
}

bool ZSNDOBJ::Save(ZSaveGame* game)
{
    if (!ZGEOM::Save(game))
        return false;
    *game << m_ref;
    *game << m_playing;
    return true;
}

bool ZSNDOBJ::Load(ZLoadGame* game)
{
    if (!ZGEOM::Load(game))
        return false;
    *game >> m_ref;
    *game >> m_playing;
    m_sound = g_pSysInterface->m_engine->SRefToPtr(m_ref);
    return true;
}

void ZSNDOBJ::SetMinDistance(float value)
{
    m_sound->SetMinDistance(value);
}

void ZSNDOBJ::StartPitchShift(float, float, float)
{
}

int ZSNDOBJ::GetFrequency()
{
    return 0;
}

void ZSNDOBJ::SetFrequency(int)
{
}

void ZSNDOBJ::CalcCenSize()
{
    if (!(m_control & Displayed))
    {
        m_pBaseGeom->SetCen(0.0f, 0.0f, 0.0f);
        float zero[3] = {0, 0, 0};
        m_pBaseGeom->SetSize(zero);
        m_pBaseGeom->SetRadius(0.0f);
        return;
    }
    float radius = g_pSysInterface->m_sound ? m_sound->m_minDistance * 2.0f : 200.0f;
    m_pBaseGeom->SetRadius(radius);
    float v[3];
    v[2] = v[1] = v[0] = radius;
    m_pBaseGeom->SetSize(v);
    v[2] = v[1] = v[0] = 0.0f;
    m_pBaseGeom->SetCen(v);
}

void ZSNDOBJ::Select(bool enable)
{
    ZGEOM::Select(enable);
}

void ZSNDOBJ::ClassInit()
{
    if (!m_sound)
    {
        delete this;
        return;
    }
    m_sound->SetTime(g_pSysInterface->m_time);
    m_sound->m_parent = g_pSysInterface->m_engine->GeomPtrToRef(Parent());
    m_ref = g_pSysInterface->m_engine->SPtrToRef(m_sound);
    m_sound->m_originalWave = m_sound->m_wave;
    Start();
}

int ZSNDOBJ::ClassCommand(unsigned short command, void* data)
{
    ZGEOM::ClassCommand(command, data);
    if (command == 0x802)
        delete this;
    else if (command == m_msgActivateSound)
        Activate(true);
    else if (command == m_msgDeactivateSound)
        Activate(false);
    return 0;
}

void ZSNDOBJ::Draw(ZRender* render, ZCAMERA* view, const float* matrix, const float* position)
{
    if (!(m_control & Displayed))
        return;

    float farRange, nearRange, hotSpot, fallOff;
    SoundRanges(m_sound, farRange, nearRange, hotSpot, fallOff);
    render->DrawSoundPrim(matrix, position, view, (m_control & Selected) != 0);
    render->DrawSoundFallOffPrim(matrix, position, fallOff, farRange);
    render->DrawSoundHotSpotPrim(matrix, position, hotSpot, nearRange);
}

inline void ZSNDOBJ::SetNewParent(REF parent)
{
    if (m_sound)
    {
        m_sound->m_parent = parent;
        vcpy(m_sound->m_position, m_pBaseGeom->Pos());
        vcpy(m_sound->m_direction, m_pBaseGeom->Mat());
    }
}

extern char* __fastcall InsertSpace(int count);

void ZSNDOBJ::PrintStatus(int indent, int) const
{
    InsertSpace(indent);
}

bool ZSNDOBJ::DisableParentBoundAdjust()
{
    return true;
}

char* ZSndObjParameters =
    "enum Type={3D,2D_Culled,2D,2D_Pure};"
    " SndRef Sound=0;"
    "float InnerConeAngle=360;"
    "float OuterConeAngle=360;"
    "float OuterConeVolume=0;"
    "float LPCutOffFreq=0;"
    "bool AutoAttach=false;"
    "BOOL Loop=false;"
    "float Volume=100;"
    "float mindist=1;"
    "long SourceGroup=0;"
    "BOOL Delete=true;";

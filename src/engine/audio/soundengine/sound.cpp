#define REH2_OUT_OF_LINE_TIME_ADD
#define REH2_GAME_IMPORT_VIEW
#define REH2_SOURCE_FILE "Z:\\code\\engine\\Audio\\soundengine\\sound.cpp"

#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/sound.h"
#include "engine/audio/soundengine/soundcommands.h"
#include "engine/audio/soundengine/synthvoice.h"
#include "engine/zstdlib/ccom.h"
#include "engine/geomsbase/zgroup.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/zstring.h"
#include "engine/system/debugbreak.h"
#include "engine/zstdlib/consolecommand.h"
#include <string.h>
#include "engine/timetype_math.inl"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/savetables.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysfile.h"
#include "engine/system/cconfiguration.h"
#include "engine/audio/soundstate.h"
#include "engine/audio/sounddraw.inl"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/audio/soundengine/eventcontroller.h"
#include "engine/drawing/renderbase.h"

ZDllSound::Command g_CmdFrameBuffer[SoundFrameBytes / sizeof(ZDllSound::Command)];
extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

struct SWave : SSoundBase
{
    unsigned int headerOffset; // Relative to the separate wave header pack.
    float duration;
};

struct SSoundSet : SSoundBase
{
    unsigned int count;
    unsigned int unknown_000c;
    unsigned int entries;

    unsigned int* Members(char* sounds);
    int RandomSelection(int line);
};

// Record and index field names are provisional. The offsets below are relative to m_sounds.
struct SoundMapping : SSoundBase
{
    int soundOffset;
    unsigned int firstMaterial;
    unsigned int secondMaterial;

    SSoundBase* Target(char* sounds);
};

struct SoundIndex
{
    enum Group { Wave, Sound, SoundSet, Material, Mapping, Room };
    unsigned int count[6];
    unsigned int offsets[6];

    bool HasSounds() const
    {
        return count[Sound] || count[Wave];
    }
};

// Offset zero can denote the pack base. The callers that reject it
// do so explicitly before converting the offset.
static inline SSoundBase* SoundAt(char* sounds, unsigned int offset)
{
    return reinterpret_cast<SSoundBase*>(sounds + offset);
}

static inline unsigned int* SoundEntries(char* sounds, unsigned int offset)
{
    return reinterpret_cast<unsigned int*>(sounds + offset);
}

inline unsigned int* SSoundSet::Members(char* sounds)
{
    return SoundEntries(sounds, entries);
}

inline SSoundBase* SoundMapping::Target(char* sounds)
{
    return SoundAt(sounds, soundOffset);
}

static inline SoundIndex* IndexAt(char* sounds)
{
    return reinterpret_cast<SoundIndex*>(sounds + *reinterpret_cast<unsigned int*>(sounds));
}

ZDllSound::ZDllSound()
{
    m_shuttingDown = false;
    m_synthEnabled = false;
    m_sounds = 0;
    m_graph = 0;
    m_events = 0;
    m_unknown_4943 = 0;
    m_unknown_48b7 = 0;
    m_unknown_493b = 0;
    m_listener = 0;
    m_defaultEnv = 0;
    m_command = 0;
    m_frameBuffer = 0;
    m_masterVolume = 1.0f;
    m_groupCount = SoundGroup::Count;
    m_groups[SoundGroup::Effects].volume = 1.0f;
    m_groups[SoundGroup::Music].volume = 0.2f;
    m_groups[SoundGroup::Speech].volume = 0.95f;
    m_groups[SoundGroup::IntroMusic].volume = 0.85f;
    m_groupVolumeChanged = false;
    m_paused = false;
    m_dispInfo = 0.0f;
    m_displayed = false;
    m_displayCommand = new CConsoleCommandVar("sound_displaystatus", "Display sound engine status", &m_dispInfo);
    g_pSysInterface->RegisterCommand(m_displayCommand);
    m_envMorphEnabled = 1;
}

ZDllSound::~ZDllSound()
{
    m_shuttingDown = true;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_displayCommand);
    delete m_displayCommand;
    delete m_graph;
    if (m_sounds)
        delete[] m_sounds;
    if (m_events)
        delete m_events;
}

void ZDllSound::SetMasterVolume(int volume)
{
    m_masterVolume = volume * 0.01f;
}

void ZDllSound::SetGroupVolume(int group, int volume, int mode)
{
    // The local curve matches all 101 PS2 entries at 0x4cb1d0.
    float levels[101] = {
        0.00f, 0.18f, 0.22f, 0.26f, 0.32f, 0.33f, 0.35f, 0.38f, 0.40f, 0.47f,
        0.56f, 0.67f, 0.79f, 0.89f, 1.00f, 1.12f, 1.26f, 1.50f, 1.78f, 2.11f,
        2.51f, 2.82f, 3.16f, 3.55f, 3.98f, 4.47f, 5.01f, 5.62f, 6.31f, 6.88f,
        7.50f, 8.18f, 8.91f, 9.72f, 10.59f, 11.55f, 12.59f, 13.34f, 14.13f, 14.96f,
        15.85f, 16.79f, 17.78f, 18.84f, 19.95f, 20.54f, 21.13f, 21.75f, 22.39f, 23.04f,
        23.71f, 24.41f, 25.12f, 25.85f, 26.61f, 27.38f, 28.18f, 29.01f, 29.85f, 30.73f,
        31.62f, 32.55f, 33.50f, 34.47f, 35.48f, 36.52f, 37.58f, 38.68f, 39.81f, 40.97f,
        42.17f, 43.40f, 44.67f, 45.97f, 47.32f, 48.70f, 50.12f, 51.58f, 53.09f, 54.64f,
        56.23f, 57.88f, 59.57f, 61.31f, 63.10f, 64.94f, 66.83f, 68.79f, 70.79f, 72.86f,
        74.99f, 77.18f, 79.43f, 81.75f, 84.14f, 86.60f, 89.13f, 91.73f, 94.41f, 97.16f,
        100.00f
    };
    float level = (float)volume;
    if (mode == SoundGroup::Exponential)
    {
        if (level != 100.0f)
            level = SignedPower(10.0f, (level - 100.0f) * 0.05f) * 100.0f;
    }
    else if (mode == SoundGroup::Table && level >= 0.0f && level <= 100.0f)
        level = levels[(int)level];

    if (group == SoundGroup::Music && mode == SoundGroup::Table)
        level *= 0.5f;
    m_groups[group].volume = level * 0.01f;
    if (m_groups[group].volume > 0.0f)
    {
        if (!m_groups[group].positiveVolume)
        {
            REFTAB* playing = &m_playing;
            if (playing)
            {
                RefRun it;
                playing->RunInitNxtRef(&it);
                for (SREF ref = playing->RunNxtRef(&it); it._RunPtr; ref = playing->RunNxtRef(&it))
                {
                    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                    if (sound && sound->m_group == group)
                        sound->m_state = SoundState::StartPending;
                }
            }
        }
        m_groups[group].positiveVolume = true;
    }
    else
        m_groups[group].positiveVolume = false;
    m_groupVolumeChanged = true;
}

float ZDllSound::GetGroupVolume(int group)
{
    return m_groups[group].volume * 100.0f;
}

bool ZDllSound::Load(ZLoadGame* game)
{
    game->SetBufferNr(ST_SOUNDDLL);
    *game >> m_playing;
    if (m_events)
        m_events->Load(game);
    m_chains.Initialize();
    m_objects.Load(*game);

    REFTAB* playing = &m_playing;
    if (playing)
    {
        RefRun it;
        playing->RunInitNxtRef(&it);
        for (unsigned int ref = playing->RunNxtRef(&it); it._RunPtr; ref = playing->RunNxtRef(&it))
        {
            ZSoundObject* sound = g_pSysInterface->m_engine->SRefToPtr(ref);
            if (sound && sound->m_state == SoundState::Playing)
                sound->m_state = SoundState::StartPending;
        }
    }
    return true;
}

bool ZDllSound::Save(ZSaveGame* game)
{
    game->SetBufferNr(ST_SOUNDDLL);
    *game << m_playing;
    if (m_events)
        m_events->Save(game);
    m_objects.Save(*game);
    return true;
}

static inline void PausePlaying(REFTAB* playing, bool pause)
{
    if (!playing)
        return;
    RefRun it;
    playing->RunInitNxtRef(&it);
    for (unsigned int ref = playing->RunNxtRef(&it); it._RunPtr; ref = playing->RunNxtRef(&it))
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (!sound)
            continue;
        if (pause)
            sound->SetFlag(ZSoundObject::Paused, true);
        else if (sound->m_flags & ZSoundObject::Paused)
        {
            sound->SetFlag(ZSoundObject::Paused, false);
            // Windows converts the existing start time to seconds and back.
            sound->SetTime(TIMETYPE::FromSeconds(sound->m_time.secs * (1.0f / 1024.0f)));
        }
    }
}

void ZDllSound::Init()
{
}

void ZDllSound::Initialize()
{
    m_shuttingDown = false;
    m_stoppedCommand = REH2_REGISTER_MESSAGE("MSG_SOUNDNOTIFYSTOPPED", 204);
    CConfiguration* config = g_pSysInterface->GetConfiguration();
    if (config)
    {
        SetGroupVolume(SoundGroup::Effects, config->GetSfxVolume(), SoundGroup::Linear);
        SetGroupVolume(SoundGroup::Music, config->GetMusicVolume(), SoundGroup::Linear);
        SetGroupVolume(SoundGroup::Speech, config->GetSpeechVolume(), SoundGroup::Linear);
    }
    if (InstallSynthesizer())
        m_synthEnabled = true;
}

void ZDllSound::End()
{
    FreeSynth();
}

inline void ZDllSound::AppendWaveCommand(int type, int index, MYSTR& path)
{
    WaveCommand* wave = static_cast<WaveCommand*>(m_command);
    wave->type = type;
    wave->size = sizeof(WaveCommand);
    wave->index = index;
    strcpy(wave->path, path);
    m_command = reinterpret_cast<Command*>(reinterpret_cast<char*>(m_command) + wave->size);
}

bool ZDllSound::InstallWaves(int index, char* file)
{
    if (m_synthEnabled)
    {
        if (index == -1)
            return false;
        MYSTR path;
        path = g_pSysFile->ConvertFilename(file);
        AppendWaveCommand(Command::InstallWaves, index, path);
        Command* end = m_command;
        end->size = sizeof(Command);
        end->type = Command::End;
        while (!SynthModuleReady())
            ;
        SendCmdFrameBuffer();
    }
    return true;
}

bool ZDllSound::InstallStreamWaves(int index, char* file)
{
    if (m_synthEnabled)
    {
        m_command = GetCmdFrameBuffer();
        if (index == -1)
            return false;
        MYSTR path;
        path = g_pSysFile->ConvertFilename(file);
        AppendWaveCommand(Command::InstallStreamWaves, index, path);
    }
    return true;
}

bool ZDllSound::InstallWaveHeaders(int index, char* file)
{
    if (m_synthEnabled)
    {
        if (index == -1)
            return false;
        MYSTR path;
        path = g_pSysFile->ConvertFilename(file);
        AppendWaveCommand(Command::InstallWaveHeaders, index, path);
    }
    return true;
}

void ZDllSound::SendSynthCmd(int command)
{
    if (!m_synthEnabled)
        return;
    while (!SynthModuleReady())
        ;
    Command* cmd = m_command = GetCmdFrameBuffer();
    cmd->type = command;
    cmd->size = sizeof(Command);
    ++m_command;
    Command* end = m_command;
    end->size = sizeof(Command);
    end->type = Command::End;
    SendCmdFrameBuffer();
}

bool ZDllSound::SendCmdFrameBuffer()
{
    if (!m_synthEnabled)
        return false;
    if (!m_command)
        return false;
    if (reinterpret_cast<char*>(m_command) - reinterpret_cast<char*>(GetCmdFrameBuffer()) > SoundFrameBytes)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
    if (m_command->type != Command::End)
    {
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
    ResetSynthReady();
    return true;
}

void ZDllSound::PushScene(const char* name)
{
    m_sceneName = name;
    m_stoppedCommand = REH2_REGISTER_MESSAGE("MSG_SOUNDNOTIFYSTOPPED", 360);
    m_objects.Initialize();
    m_events = new CEVENTCONTROLLER;
    m_events->FrameInit();
    m_listener = 0;
    Command* synth = GetSynthCmdArray();
    if (synth)
    {
        synth->type = Command::End;
        synth->size = sizeof(Command);
    }
    SendSynthCmd(Command::PushScene);
    if (m_synthEnabled)
        while (!SynthModuleReady())
            ;
}

void ZDllSound::PopScene()
{
    delete m_graph;
    m_graph = 0;
    if (m_sounds)
        delete[] m_sounds;
    m_sounds = 0;
    delete m_events;
    m_events = 0;
    m_objects.PopScene();
    Reset();
    SendSynthCmd(Command::PopScene);
    if (m_synthEnabled)
        while (!SynthModuleReady())
            ;
}

void ZDllSound::AllocSequenceStart()
{
    Reset();
}

void ZDllSound::Reset()
{
    m_listener = 0;
    m_playing.Clear();
    m_removed.Clear();
    m_groupVolumeChanged = false;
}

void ZDllSound::AllocSequenceEnd()
{
}

void ZDllSound::InsertStart()
{
    if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
}

void ZDllSound::InsertEnd()
{
}

void ZDllSound::CrashFree()
{
}

void ZDllSound::Pause(bool pause)
{
    if (m_paused == pause)
        return;
    m_paused = pause;
    if (pause)
    {
        m_pauseTime = TIMETYPE(g_pSysInterface->m_time);
        PausePlaying(&m_playing, true);
    }
    else
    {
        m_pauseTime = g_pSysInterface->m_time - m_pauseTime;
        PausePlaying(&m_playing, false);
    }
}

bool ZDllSound::RenderFrame()
{
    InitFrame();
    RenderFrame(m_playing);
    return true;
}

void ZDllSound::DispatchSoundEvents()
{
    if (m_events)
        m_events->NotifyReceivers();
}

bool ZDllSound::AddEvent(ZGROUP* group, float* position, int type, unsigned int /*wave*/,
                         REF source, unsigned int data)
{
    if (type && m_events)
    {
        CEVENTCONTROLLER::Event* event = m_events->AddEvent();
        event->type = type;
        event->room = g_pSysInterface->m_engine->GeomPtrToRef(group);
        event->source = source;
        event->data = data;
        vcpy(event->position, position);
    }
    return true;
}

bool ZDllSound::InstallSounds(char* sounds)
{
    m_sounds = sounds;
    return true;
}

void ZDllSound::DumpObject(SSoundBase* obj)
{
    switch (obj->kind)
    {
    case SoundKind::Wave:
    case SoundKind::Sound:
    case SoundKind::SoundSet:
    case SoundKind::Material:
    case SoundKind::Room:
        break;
    case SoundKind::Mapping:
    {
        SoundMapping* mapping = static_cast<SoundMapping*>(obj);
        unsigned int first = mapping->firstMaterial;
        unsigned int second = mapping->secondMaterial;
        if (first)
            GetName(SoundAt(m_sounds, first));
        if (second)
            GetName(SoundAt(m_sounds, second));
        break;
    }
    default:
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
}

void ZDllSound::DumpObjectGroup(unsigned int offset, unsigned int count, const char* name)
{
    if (count)
    {
        unsigned int* entries = SoundEntries(m_sounds, offset);
        for (unsigned int i = 0; i < count; ++i)
            DumpObject(SoundAt(m_sounds, entries[i]));
    }
}

void ZDllSound::DumpAll()
{
    SoundIndex* index = IndexAt(m_sounds);
    DumpObjectGroup(index->offsets[SoundIndex::Wave], index->count[SoundIndex::Wave], "Waves");
    DumpObjectGroup(index->offsets[SoundIndex::Sound], index->count[SoundIndex::Sound], "Sounds");
    DumpObjectGroup(index->offsets[SoundIndex::SoundSet], index->count[SoundIndex::SoundSet], "Sound Sets");
    DumpObjectGroup(index->offsets[SoundIndex::Material], index->count[SoundIndex::Material], "Materials");
    DumpObjectGroup(index->offsets[SoundIndex::Mapping], index->count[SoundIndex::Mapping], "Material Mappings");
    DumpObjectGroup(index->offsets[SoundIndex::Room], index->count[SoundIndex::Room], "Rooms");
}

bool ZDllSound::IsWave(int wave)
{
    if (wave && m_sounds && SoundAt(m_sounds, wave)->kind == SoundKind::Wave)
        return true;
    return false;
}

SSoundBase* ZDllSound::FindObject(unsigned int offset, unsigned int count, const char* name)
{
    if (!m_sounds || !offset)
        return 0;
    unsigned int* entries = SoundEntries(m_sounds, offset);
    for (unsigned int i = 0; i < count; ++i)
    {
        SSoundBase* obj = SoundAt(m_sounds, entries[i]);
        if (!striwcmp(m_sounds + obj->nameOffset, name))
            return obj;
    }
    return 0;
}

int ZDllSound::FindObjectIdx(unsigned int offset, unsigned int count, const char* name)
{
    if (!m_sounds || !name || !*name)
        return 0;
    unsigned int* entries = SoundEntries(m_sounds, offset);
    for (unsigned int i = 0; i < count; ++i)
    {
        int key = SoundAt(m_sounds, entries[i])->nameOffset;
        if (!striwcmp(m_sounds + key, name))
            return entries[i];
    }
    return 0;
}

int ZDllSound::GetMapping(unsigned int first, unsigned int second)
{
    if (!first || !second)
        return 0;
    if (!m_sounds)
        return 0;
    int result = 0;
    SoundIndex* index = IndexAt(m_sounds);
    int count = index->count[SoundIndex::Mapping];
    for (int i = 0; i < count; ++i)
    {
        unsigned int* entries = SoundEntries(m_sounds, index->offsets[SoundIndex::Mapping]);
        SoundMapping* mapping = static_cast<SoundMapping*>(SoundAt(m_sounds, entries[i]));
        if ((first == mapping->firstMaterial && second == mapping->secondMaterial) ||
            (first == mapping->secondMaterial && second == mapping->firstMaterial))
        {
            result = mapping->soundOffset;
            break;
        }
    }
    return result;
}

inline int ZDllSound::FindIndexInGroup(int group, const char* name)
{
    if (!m_sounds)
        return 0;
    SoundIndex* index = IndexAt(m_sounds);
    return FindObjectIdx(index->offsets[group], index->count[group], name);
}

inline SSoundBase* ZDllSound::FindInGroup(int group, const char* name)
{
    if (!m_sounds)
        return 0;
    SoundIndex* index = IndexAt(m_sounds);
    return FindObject(index->offsets[group], index->count[group], name);
}

int ZDllSound::FindWave(const char* name)
{
    return FindIndexInGroup(SoundIndex::Wave, name);
}

int ZDllSound::FindSound(const char* name)
{
    return FindIndexInGroup(SoundIndex::Sound, name);
}

int ZDllSound::FindSoundSet(const char* name)
{
    return FindIndexInGroup(SoundIndex::SoundSet, name);
}

int ZDllSound::FindMaterial(const char* name)
{
    return FindIndexInGroup(SoundIndex::Material, name);
}

SSoundBase* ZDllSound::FindMapping(const char* name)
{
    return FindInGroup(SoundIndex::Mapping, name);
}

SSoundBase* ZDllSound::FindRoom(const char* name)
{
    return FindInGroup(SoundIndex::Room, name);
}

SSoundBase* ZDllSound::FindSoundObject(const char* name)
{
    if (!m_sounds)
        return 0;
    // The Windows tests follow the addition, even when the lookup returned zero.
    SSoundBase* obj = reinterpret_cast<SSoundBase*>(m_sounds + FindWave(name));
    if (obj)
        return obj;
    obj = reinterpret_cast<SSoundBase*>(m_sounds + FindSound(name));
    if (obj)
        return obj;
    obj = reinterpret_cast<SSoundBase*>(m_sounds + FindSoundSet(name));
    if (obj)
        return obj;
    obj = reinterpret_cast<SSoundBase*>(m_sounds + FindMaterial(name));
    if (obj)
        return obj;
    obj = FindMapping(name);
    if (obj)
        return obj;
    return FindRoom(name);
}

SSoundBase* ZDllSound::GetObjFromSoundSet(SSoundSet* set, const char* name)
{
    int index = GetIdxFromSoundSet(set, name);
    if (index)
        return GetSoundObject(index);
    return 0;
}

inline int ZDllSound::LookupSoundSet(SSoundSet* set, const char* name, unsigned int depth)
{
    // Both Windows searches scan just this set, including the _Rec entry.
    if (depth < 1 || !set || !name || !m_sounds)
        return 0;
    for (int i = 0; i < (int)set->count; ++i)
    {
        if (!set->entries)
            return 0;
        unsigned int* entries = set->Members(m_sounds);
        if (!entries[i])
            return 0;
        SSoundBase* obj = SoundAt(m_sounds, entries[i]);
        const char* key = GetName(obj);
        if (!key)
            return 0;
        if (!striwcmp(key, name))
            return entries[i];
    }
    return 0;
}

int ZDllSound::GetIdxFromSoundSet(SSoundSet* set, const char* name)
{
    return LookupSoundSet(set, name, 1);
}

int ZDllSound::GetIdxFromSoundSet_Rec(SSoundSet* set, const char* name, unsigned int depth)
{
    return LookupSoundSet(set, name, depth);
}

int ZDllSound::FindInSoundSet(int offset, const char* name)
{
    if (!offset)
        return 0;
    if (!name)
        return 0;
    if (!m_sounds)
        return 0;
    SSoundSet* set = static_cast<SSoundSet*>(SoundAt(m_sounds, offset));
    if (!set)
        return 0;
    if (set->kind != SoundKind::SoundSet)
        return 0;
    if (!strlen(name))
        return GetRandomFromSoundSet(set);
    return GetIdxFromSoundSet_Rec(set, name, 2);
}

inline int SSoundSet::RandomSelection(int line)
{
    return (int)(g_pSysInterface->FRand(REH2_SOURCE_FILE, line) *
                 count - 0.01f);
}

int ZDllSound::GetRandomFromSoundSet(SSoundSet* set)
{
    if (!m_sounds)
        return 0;
    unsigned int* entries = set->Members(m_sounds);
    return entries[set->RandomSelection(829)];
}

SoundDefinition* ZDllSound::GetSoundObject(int wave)
{
    if (!m_sounds)
        return 0;
    if (!wave)
        return 0;
    return static_cast<SoundDefinition*>(SoundAt(m_sounds, wave));
}

void ZDllSound::DumpObject(unsigned int index)
{
    if (index)
        DumpObject(SoundAt(m_sounds, index));
}

const char* ZDllSound::GetName(SSoundBase* sound)
{
    if (!m_sounds)
        return 0;
    if (!sound)
        return 0;
    if (!sound->nameOffset)
        return 0;
    return m_sounds + sound->nameOffset;
}

const char* ZDllSound::GetName(int wave)
{
    return GetName(GetSoundObject(wave));
}

SWave* ZDllSound::GetWave(SSoundBase* sound)
{
    if (!m_sounds)
        return 0;
    if (!sound)
        return 0;
    switch (sound->kind)
    {
    case SoundKind::Wave:
        return static_cast<SWave*>(sound);
    case SoundKind::Sound:
        if (!static_cast<SoundDefinition*>(sound)->waveOffset)
            return 0;
        return static_cast<SWave*>(SoundAt(m_sounds, static_cast<SoundDefinition*>(sound)->waveOffset));
    }
    return 0;
}

float ZDllSound::GetWaveDuration(int wave)
{
    if (!m_sounds)
        return 0.0f;
    SSoundBase* sound = SoundAt(m_sounds, wave);
    switch (sound->kind)
    {
    case SoundKind::Sound:
        sound = SoundAt(m_sounds, static_cast<SoundDefinition*>(sound)->waveOffset);
        // Fall through.
    case SoundKind::Wave:
        return GetWaveDuration(static_cast<SWave*>(sound));
    default:
        GetName(sound);
        return 0.0f;
    }
}

float ZDllSound::GetWaveDuration(SWave* wave)
{
    if (!wave)
        return 0.0f;
    return wave->duration;
}

float ZDllSound::GetPitchChange(int pitch)
{
    return SoundPitchChange(pitch);
}

unsigned int ZDllSound::GetSoundIdx(unsigned int index)
{
    if (!index || !m_sounds || !IndexAt(m_sounds)->HasSounds())
        return 0;
    SSoundBase* obj = SoundAt(m_sounds, index);
    switch (obj->kind)
    {
    case SoundKind::Wave:
    case SoundKind::Sound:
        return index;
    case SoundKind::Mapping:
    {
        SoundMapping* mapping = static_cast<SoundMapping*>(obj);
        obj = mapping->Target(m_sounds);
        if (obj->kind == SoundKind::Sound)
            return mapping->soundOffset;
    }
    // Fall through to resolve the mapped set.
    case SoundKind::SoundSet:
        while (obj->kind != SoundKind::Sound && obj->kind != SoundKind::Wave)
        {
            SSoundSet* set = static_cast<SSoundSet*>(obj);
            if (!set->count)
                return 0;
            unsigned int* entries = set->Members(m_sounds);
            int selected = set->RandomSelection(954);
            obj = SoundAt(m_sounds, entries[selected]);
            if (obj->kind == SoundKind::SoundSet)
            {
                if (!static_cast<SSoundSet*>(obj)->count)
                    return 0;
            }
            else
                index = entries[selected];
        }
        return index;
    case SoundKind::Material:
    case SoundKind::Room:
        return 0;
    default:
        return 0;
    }
}

SSoundBase* ZDllSound::GetSound(unsigned int index)
{
    if (!index || !m_sounds || !IndexAt(m_sounds)->HasSounds())
        return 0;
    SSoundBase* obj = SoundAt(m_sounds, index);
    switch (obj->kind)
    {
    case SoundKind::Wave:
    case SoundKind::Sound:
        return obj;
    case SoundKind::Mapping:
    {
        SoundMapping* mapping = static_cast<SoundMapping*>(obj);
        obj = mapping->Target(m_sounds);
        if (obj->kind == SoundKind::Sound)
            return obj;
    }
    // Fall through to resolve the mapped set.
    case SoundKind::SoundSet:
        while (obj->kind != SoundKind::Sound)
        {
            SSoundSet* set = static_cast<SSoundSet*>(obj);
            unsigned int* entries = set->Members(m_sounds);
            int selected = set->RandomSelection(1002);
            obj = SoundAt(m_sounds, entries[selected]);
            if (obj->kind == SoundKind::SoundSet && !static_cast<SSoundSet*>(obj)->count)
                return 0;
        }
        break;
    case SoundKind::Material:
    case SoundKind::Room:
        return 0;
    default:
        return 0;
    }
    return obj;
}

unsigned int ZDllSound::AddToRefChain(unsigned int chain, REF ref)
{
    return m_chains.AddToChain(chain, ref);
}

void ZDllSound::FreeRefChain(unsigned int chain)
{
    m_chains.FreeChain(chain);
}

void ZDllSound::NotifyStopped(unsigned int chain, SSndMsg* message)
{
    while (chain != ZRefAlloc::End)
    {
        ZRefAlloc::Entry* entry = m_chains.GetEntry(chain);
        chain = entry->next;
        ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(entry->value);
        if (target)
            target->SendCommand(m_stoppedCommand, message, 0);
    }
}

static inline bool QueueNewSound(ZDllSound* module, ZSoundObject* sound)
{
    if (module->AddNewPlayBuffer(sound))
        return true;
    delete sound;
    return false;
}

SREF ZDllSound::AddSound3d(ZGEOM* parent, int wave, float* direction, float* position)
{
    SREF ref = m_objects.AllocateObject();
    if (!ref)
        return 0;
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    sound->m_type = SoundType::Unassigned;
    sound->m_priority = 0;
    sound->SetLooping(false);
    sound->ResetTime();
    sound->m_duration = 0;
    sound->m_type = SoundType::Spatial3D;
    SetSoundLevels(sound);
    sound->m_flags = 0;
    REH2_INIT_PLAYBACK(sound);
    sound->m_originalWave = wave;
    sound->SetTime(g_pSysInterface->m_time);
    sound->m_state = SoundState::Idle;
    sound->m_wave = wave;
    sound->m_parent = g_pSysInterface->m_engine->GeomPtrToRef(parent);
    sound->m_type = SoundType::Spatial3D;
    sound->m_group = SoundGroup::Effects;
    vcpy(sound->m_position, position);
    vcpy(sound->m_direction, direction);
    if (!QueueNewSound(this, sound))
        return 0;
    return ref;
}

SREF ZDllSound::AddSound2d(int wave)
{
    SREF ref = m_objects.AllocateObject();
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    ZEngineDataBase* engine = g_pSysInterface->m_engine;
    sound->m_parent = engine->GeomPtrToRef(engine->m_pRoot);
    sound->SetLooping(false);
    sound->m_pan = 0;
    SetSoundLevels(sound);
    sound->SetMinDistance(100.0f);
    sound->m_flags = 0;
    REH2_INIT_PLAYBACK(sound);
    sound->m_state = SoundState::Idle;
    sound->m_originalWave = wave;
    sound->AddDistDelay(false);
    sound->m_delay = 0;
    sound->m_pan = 0;
    REH2_RESET_SOUND_PITCH(sound);
    sound->SetTime(g_pSysInterface->m_time);
    sound->m_state = SoundState::Idle;
    sound->m_wave = wave;
    sound->m_pathCount = 0;
    sound->m_type = SoundType::Global2D;
    if (!QueueNewSound(this, sound))
        return 0;
    return ref;
}

ZSoundObject* ZDllSound::AllocateObject()
{
    SREF ref = m_objects.AllocateObject();
    return REH2_RESOLVE_SOUND(ref);
}

bool ZDllSound::AddNewPlayBuffer(SREF ref)
{
    ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
    if (!sound)
        return false;
    return AddNewPlayBuffer(sound);
}

bool ZDllSound::AddNewPlayBuffer(ZSoundObject* sound)
{
    if (sound->m_state != SoundState::Idle)
        return false;
    unsigned int wave = sound->m_wave;
    wave = GetSoundIdx(wave);
    if (!wave)
        return false;
    sound->m_wave = wave;
    sound->SetTime(g_pSysInterface->m_time);
    sound->m_duration = GetWaveDuration(wave);
    SoundDefinition* def = GetSoundObject(wave);
    switch (def->kind)
    {
    case SoundKind::Wave:
        break;
    case SoundKind::Sound:
        sound->SetLooping(def->loop != 0);
        sound->m_volume = def->volume;
        sound->SetMinDistance(def->minDistance);
        break;
    default:
        return false;
    }
    sound->m_state = m_groups[sound->m_group].positiveVolume
        ? SoundState::Queued : SoundState::GroupMuted;
    m_playing.Add(sound->m_ref);
    return true;
}

void ZDllSound::RemovePlayBuffer(SREF ref)
{
    if (m_playing.Exists(ref))
    {
        m_removed.Add(ref);
        m_playing.Remove(ref);
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (sound)
            sound->m_state = SoundState::Idle;
    }
}

void ZDllSound::AdjustExit(unsigned int index, float value)
{
    if (m_graph && index != (unsigned int)-1 && index < m_graph->m_exitCount)
        m_graph->m_exits[index].adjustment = value;
}

void ZDllSound::CalculateSoundGraph()
{
}

static inline char* EmptySoundGraph(unsigned int* size)
{
    if (g_pInt3Handler)
        g_pInt3Handler();
    else
        ZDebugBreak();
    *size = 0;
    return 0;
}

char* ZDllSound::GetSoundGraph(unsigned int* size)
{
    return EmptySoundGraph(size);
}

char* ZDllSound::GetRemapTable(unsigned int* size)
{
    return EmptySoundGraph(size);
}

void ZDllSound::InstallSoundGraph(char* data, int size)
{
    if (data)
    {
        m_graph = new ZSoundGraph;
        m_graph->InstallLoadedGraph(data, size);
    }
}

void ZDllSound::InitializeSoundGraph()
{
    if (m_graph)
        m_graph->Initialize();
}

void ZDllSound::ActorRegister(ZGEOM* actor)
{
    if (m_events)
        m_events->AddActor(actor);
}

void ZDllSound::ActorRemove(ZGEOM* actor)
{
    if (m_events)
        m_events->RemoveActor(actor);
}

ZDllSound::Command* ZDllSound::GetCmdFrameBuffer()
{
    return m_frameBuffer;
}

void ZDllSound::SetTemporaryEnv(unsigned int ref)
{
    m_temporaryEnv = ref;
}

void ZDllSound::SetDefaultEnv(unsigned int ref)
{
    m_defaultEnv = ref;
}

void ZDllSound::SetListener(unsigned int ref)
{
    if (g_pSysInterface->m_engine->GeomRefToPtr(ref))
    {
        m_listener = ref;
        m_listenerPosition[0] = m_listenerPosition[1] = m_listenerPosition[2] = 0.0f;
    }
}

ZGEOM* ZDllSound::GetListener()
{
    ZGEOM* listener = 0;
    if (g_disableSound)
        return 0;
    if (g_pSysInterface->m_engine->GeomRefToPtr(m_listener))
        listener = g_pSysInterface->m_engine->GeomRefToPtr(m_listener);
    else if (g_pSysInterface->m_currentRender)
        listener = g_pSysInterface->m_engine->GeomRefToPtr(g_pSysInterface->m_currentRender->GetCamera(0));
    return listener;
}

void ZDllSound::InitFrame()
{
    if (m_events)
        m_events->FrameInit();
    ProcessSynthCmdArray();
}

int ZDllSound::CalcVolume(float distance, float minimum, float volume)
{
    if (distance == 0.0f)
        distance = 1.0f;
    float ratio = 0.0f;
    if (distance > minimum)
        ratio = distance / minimum;
    return (int)((100.0f - volume) * -100.0f - ratio * ratio * 10.0f);
}

ZROOM* ZDllSound::ParentRoom(ZGEOM* geom)
{
    ZGEOM* parent = geom->Parent();
    while (parent != g_pSysInterface->m_engine->m_pRoot && !parent->IsDerivedFrom(ZROOM::TypeID))
        parent = parent->Parent();
    return static_cast<ZROOM*>(parent);
}

ZROOM* ZDllSound::GetCurrentRoom(ZGEOM* geom)
{
    if (!geom)
        return g_pSysInterface->m_engine->m_pRoot;
    return static_cast<ZCAMERA*>(geom)->CurrentRoom();
}

float ZDllSound::CalcDelayTime(float distance)
{
    if (distance < 1000.0f)
        return 0.0f;
    return distance * (1.0f / 343.0f);
}

int ZDllSound::SetMasterPan(int)
{
    return 1;
}

int ZDllSound::CalcVolume(float volume)
{
    float level = -10000.0f;
    if (volume != 0.0f)
        level = SoundLog10(volume * 0.01f) * 3000.0f;
    return (int)level;
}

void ZDllSound::UpdateBufferVolumes()
{
}

void ZDllSound::Draw(ZRender* render, ZCAMERA* view)
{
    REFTAB* playing = &m_playing;
    if (playing)
    {
        RefRun it;
        playing->RunInitNxtRef(&it);
        for (SREF ref = playing->RunNxtRef(&it); it._RunPtr; ref = playing->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (!sound || (sound->m_flags & ZSoundObject::Paused) ||
                sound->m_type != SoundType::Spatial3D)
                continue;

            float farRange, nearRange, hotSpot, fallOff;
            SoundRanges(sound, farRange, nearRange, hotSpot, fallOff);
            float matrix[9], position[3];
            mreset(matrix);
            vcpy(position, sound->m_rootPosition);
            vcpy(matrix, sound->m_rootDirection);
            view->GetLocalMatPos(matrix, position);
            render->DrawSoundPrim(matrix, position, view, false);
            render->DrawSoundFallOffPrim(matrix, position, fallOff, farRange);
            render->DrawSoundHotSpotPrim(matrix, position, hotSpot, nearRange);
        }
    }
}

void ZDllSound::DispInfo(REFTAB32& list)
{
    // Both builds still prepare the display values even though no text is emitted here.
    ZGEOM* listener = GetListener();
    GetCurrentRoom(listener);
    list.Count();
    RefRun it;
    list.RunInitNxtRef(&it);
    for (SREF ref = list.RunNxtRef(&it); it._RunPtr; ref = list.RunNxtRef(&it))
    {
        ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
        if (!sound || (sound->m_flags & ZSoundObject::Paused))
            continue;
        unsigned int index = sound->m_wave;
        SSoundBase* obj = GetSound(index);
        SWave* wave = GetWave(obj);
        char mode[20]; // Provisional extent of the local buffer.
        if (sound->m_flags & ZSoundObject::Looping)
            strcpy(mode, "Looping");
        else
            strcpy(mode, "OneShot");
        if (!wave)
            continue;
        const char* name = m_sounds + wave->nameOffset;
        const char* file = strrchr(name, '/');
        if (file)
            name = file + 1;
        REF owner = sound->m_parent;
        ZGEOM* parent = g_pSysInterface->m_engine->GeomRefToPtr(owner);
        if (parent)
            parent->m_pBaseGeom->GetOwnerRoom();
        float volume = sound->m_volume * sound->m_level * 0.01f;
        if (volume != 0.0f)
            SoundLog10(volume);
    }
}

void ZDllSound::DisplaySounds(REFTAB32& list)
{
    if (g_pSysInterface->m_debug < 1.0f)
        return;
    REFTAB* tab = &list;
    if (tab)
    {
        RefRun it;
        tab->RunInitNxtRef(&it);
        for (SREF ref = tab->RunNxtRef(&it); it._RunPtr; ref = tab->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (!sound || (sound->m_flags & ZSoundObject::Paused))
                continue;
            unsigned int index = sound->m_wave;
            SSoundBase* obj = GetSound(index);
            SWave* wave = GetWave(obj);
            float pos[3];
            vcpy(pos, sound->m_rootPosition);
            pos[1] += 15.0f;
            unsigned int cameraRef = CComRead(g_pSysInterface->m_engine->GetSceneCom(), "MainCamera");
            ZCAMERA* camera = static_cast<ZCAMERA*>(g_pSysInterface->m_engine->GeomRefToPtr(cameraRef));
            camera->GetLocalPoint(pos);
            if (!(pos[2] > 0.0f))
                continue;
            float view[4];
            camera->GetViewport(view);
            float screen[3];
            screen[0] = (pos[0] / pos[2] * camera->m_scale + 0.5) * view[2] + view[0];
            screen[1] = (1.0f - (view[1] + view[3])) + (view[3] / camera->GetViewAspect()) *
                        (pos[1] / pos[2] * camera->m_projection[1] * camera->m_scale - 0.5);
            screen[0] = float_ceil(g_pSysInterface->m_currentRender->GetTextSizeX() * screen[0]);
            screen[1] = float_ceil(-g_pSysInterface->m_currentRender->GetTextSizeY() * screen[1]);
            if (!wave)
                continue;
            const char* file = strrchr(m_sounds + wave->nameOffset, '/');
            // Windows assumes that every wave name includes a slash. A failed
            // lookup also goes through the increment below, without a fallback.
            if (!file)
                file = 0;
            const char* text = file + 1;
            screen[0] -= (*text ? static_cast<float>(strlen(text)) : 0.0f) * 0.5f;
            if (screen[0] >= 0.0f && screen[0] < g_pSysInterface->m_currentRender->GetTextSizeX() &&
                screen[1] >= 0.0f && screen[1] < g_pSysInterface->m_currentRender->GetTextSizeX())
            {
                // The release build still queries the column count on both axes.
            }
        }
    }
}

void ZDllSound::PrintStatus()
{
}

bool ZDllSound::SetEnvironment()
{
    return true;
}

void ZDllSound::StopBuffers()
{
}

bool ZDllSound::CanPlayInRoom(ZSoundObject* sound, ZGEOM* room)
{
    if (!sound->m_canPlayIn && !sound->m_dontPlayIn)
        return true;
    if (sound->m_canPlayIn)
    {
        unsigned int chain = sound->m_canPlayIn;
        while (chain != ZRefAlloc::End)
        {
            ZRefAlloc::Entry* entry = m_chains.GetEntry(chain);
            chain = entry->next;
            if (g_pSysInterface->m_engine->GeomRefToPtr(entry->value) == room)
                return true;
        }
        return false;
    }
    if (sound->m_dontPlayIn)
    {
        unsigned int chain = sound->m_dontPlayIn;
        while (chain != ZRefAlloc::End)
        {
            ZRefAlloc::Entry* entry = m_chains.GetEntry(chain);
            chain = entry->next;
            if (g_pSysInterface->m_engine->GeomRefToPtr(entry->value) == room)
                return false;
        }
    }
    return true;
}

void ZDllSound::GetAudiable(REFTAB32& list, REFTAB32& pending, REFTAB32& audible, REFTAB32& deleted)
{
    ZGEOM* listener = GetListener();
    ZROOM* room = GetCurrentRoom(listener);
    RefRun it;
    REFTAB* tab = &list;
    if (tab)
    {
        tab->RunInitNxtRef(&it);
        for (SREF ref = tab->RunNxtRef(&it); it._RunPtr; ref = tab->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (!sound || sound->m_state == SoundState::Stopped)
                continue;
            if (sound->m_flags & ZSoundObject::DistanceDelay)
            {
                float delta[3];
                vsub(delta, sound->m_rootPosition, m_listenerPos);
                float delay = vlen(delta) * (1.0f / 34.3f);
                sound->m_delay = delay * 0.001f;
                sound->AddDistDelay(false);
            }
            if (g_pSysInterface->m_time.secs < (TIMETYPE(sound->m_time) + sound->m_delay).secs)
            {
                sound->m_state = SoundState::Waiting;
                continue;
            }
            if (sound->m_state == SoundState::Waiting ||
                sound->m_state == SoundState::Queued)
                sound->m_state = SoundState::StartPending;
            if (sound->m_type == SoundType::Global2D)
                audible.Add(ref);
            else if (CanPlayInRoom(sound, room))
            {
                if (sound->m_type != SoundType::Spatial3D)
                    pending.Add(ref);
                else
                {
                    float delta[3];
                    vsub(delta, sound->m_rootPosition, m_listenerPos);
                    if (vlen2(delta) < ((sound->m_maxDistance) * (sound->m_maxDistance)))
                    {
                        if (sound->m_flags & ZSoundObject::RoomFilter)
                            audible.Add(ref);
                        else
                            pending.Add(ref);
                    }
                    else
                    {
                        sound->m_state = SoundState::Waiting;
                        deleted.Add(ref);
                    }
                }
            }
            else
            {
                sound->m_state = SoundState::Waiting;
                deleted.Add(ref);
            }
        }
    }
    if (m_graph)
        m_graph->GetAudiable(room, pending, audible);
    else
    {
        REFTAB* entries = &pending;
        if (entries)
        {
            RefRun it;
            entries->RunInitNxtRef(&it);
            for (SREF ref = entries->RunNxtRef(&it); it._RunPtr; ref = entries->RunNxtRef(&it))
            {
                audible.Add(ref);
                entries->RunDelRef(&it);
            }
        }
    }
}

void ZDllSound::CalcPrioTab(REFTAB32& list, LINKSORTREFTAB& priorities)
{
    REFTAB* tab = &list;
    if (tab)
    {
        RefRun it;
        tab->RunInitNxtRef(&it);
        for (SREF ref = tab->RunNxtRef(&it); it._RunPtr; ref = tab->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (!sound || !sound->m_wave)
                continue;
            if (!GetWave(GetSound(sound->m_wave)))
                continue;
            float priority;
            if (sound->m_type == SoundType::Panned3 ||
                sound->m_type == SoundType::Panned2)
                priority = sound->m_level * 100.0f;
            else if (sound->m_type == SoundType::Global2D)
                priority = 1000.0f;
            else
            {
                float distance = vdist(m_listenerPos, sound->m_rootPosition);
                if (distance == 0.0f)
                    distance = 1.0f;
                float minDistance = sound->m_minDistance;
                priority = sound->m_volume * sound->m_level /
                    (distance / minDistance);
            }
            sound->m_priority = (int)(priority * 10.0f);
            priorities.AddSort(ref, priority, 0);
        }
    }
}

void ZDllSound::GetDeletedSounds(REFTAB32& list, REFTAB32& deleted)
{
    RefRun it;
    REFTAB* removed = &m_removed;
    if (removed)
    {
        removed->RunInitNxtRef(&it);
        for (SREF ref = removed->RunNxtRef(&it); it._RunPtr; ref = removed->RunNxtRef(&it))
        {
            deleted.Add(ref);
            removed->RunDelRef(&it);
        }
    }
    REFTAB* tab = &list;
    if (tab)
    {
        RefRun it;
        tab->RunInitNxtRef(&it);
        for (SREF ref = tab->RunNxtRef(&it); it._RunPtr; ref = tab->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (!sound)
            {
                tab->RunDelRef(&it);
                deleted.Add(ref);
                continue;
            }
            if (sound->m_parent && !g_pSysInterface->m_engine->GeomRefToPtr(sound->m_parent))
            {
                tab->RunDelRef(&it);
                deleted.Add(ref);
                delete sound;
                continue;
            }
            if (sound->m_flags & ZSoundObject::Paused)
                continue;
            ZSoundObject* source = REH2_RESOLVE_SOUND(ref);
            if (source->m_type != SoundType::Global2D)
            {
                REF parentRef = source->m_parent;
                ZGEOM* parent = g_pSysInterface->m_engine->GeomRefToPtr(parentRef);
                if (source->m_owner)
                {
                    ZGEOM* owner = g_pSysInterface->m_engine->GeomRefToPtr(source->m_owner);
                    if (owner)
                    {
                        vcpy(source->m_position, owner->m_pBaseGeom->Pos());
                        // The original also copies the direction onto itself here.
                        vcpy(source->m_direction, source->m_direction);
                    }
                }
                vcpy(source->m_rootPosition, source->m_position);
                vcpy(source->m_rootDirection, source->m_direction);
                if (parent)
                {
                    parent->GetRootPoint(source->m_rootPosition);
                    parent->GetRootVect(source->m_rootDirection);
                }
                else
                    GetName(source->m_wave);
            }
            unsigned int index = sound->m_wave;
            SWave* wave = GetWave(GetSound(index));
            GetWaveDuration(wave);
            if (sound->m_flags & ZSoundObject::Looping)
                continue;
            if (g_pSysInterface->m_time.secs > (TIMETYPE(sound->m_time) + sound->m_delay).secs)
            {
                float frameTime = g_pSysInterface->m_value;
                int delta = sound->m_pitchDelta;
                float duration = (sound->m_duration - frameTime) / GetPitchChange(delta);
                sound->m_duration = duration;
                sound->m_pitchDelta = 0;
                TIMETYPE elapsed = g_pSysInterface->m_time - TIMETYPE::FromSeconds(sound->m_delay) - sound->m_time;
                float elapsedSeconds = elapsed.secs * (1.0f / 1024.0f);
                // Both targets add elapsed time to the remaining duration before comparison.
                if (elapsedSeconds >= elapsedSeconds + duration)
                {
                    tab->RunDelRef(&it);
                    sound->m_state = SoundState::Idle;
                    sound->m_flags &= ZSoundObject::AutoDelete;
                    if (sound->m_flags)
                        delete sound;
                    deleted.Add(ref);
                }
                else if (sound->m_state == SoundState::Stopped)
                    deleted.Add(ref);
            }
        }
    }
}

void ZDllSound::DeleteStoppedSounds(REFTAB32&)
{
}

void ZDllSound::AddFilterChainCommands()
{
}

void ZDllSound::AddSourceCommands(LINKSORTREFTAB& priorities)
{
    REFTAB* tab = &priorities;
    if (tab)
    {
        RefRun it;
        tab->RunInitNxtRef(&it);
        for (SREF ref = tab->RunNxtRef(&it); it._RunPtr; ref = tab->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            SStartSoundBase* cmd = static_cast<SStartSoundBase*>(m_command);
            int id = sound->m_wave;
            SoundDefinition* def = g_pSysInterface->m_sound->GetSoundObject(id);
            SWave* wave = static_cast<ZDllSound*>(g_pSysInterface->m_sound)->GetWave(def);
            if (!wave)
            {
                GetName(def);
                continue;
            }
            if (!wave->headerOffset)
                continue;
            if (sound->m_state == SoundState::StartPending)
            {
                sound->m_state = SoundState::Playing;
                cmd->start = 1;
            }
            else
                cmd->start = 0;
            cmd->ref = ref;
            cmd->priority = sound->m_priority;
            cmd->waveOffset = wave->headerOffset;
            bool loop;
            if (sound->m_flags & ZSoundObject::Looping)
                loop = true;
            else
                loop = false;
            cmd->looping = loop;
            cmd->chain = static_cast<int>(sound->m_pathCount) <= 0 ? -1 : sound->m_paths[0];
            cmd->paused = 0;
            if (sound->m_flags & ZSoundObject::Paused)
                cmd->paused = 1;
            AddSourceCommand(sound, cmd);
            AdvanceCommand();
        }
    }
}

inline void ZDllSound::AppendStops(REFTAB* tab)
{
    if (tab)
    {
        RefRun it;
        tab->RunInitNxtRef(&it);
        for (SREF ref = tab->RunNxtRef(&it); it._RunPtr; ref = tab->RunNxtRef(&it))
        {
            SoundCommand* cmd = static_cast<SoundCommand*>(m_command);
            cmd->ref = ref;
            cmd->size = sizeof(SoundCommand);
            cmd->type = Command::StopSource;
            AdvanceCommand();
        }
    }
}

void ZDllSound::BuildFrame(LINKSORTREFTAB& priorities, REFTAB32& pending, REFTAB32& deleted)
{
    AppendStops(&deleted);
    AppendStops(&pending);
    if (m_graph && m_graph->m_removedChains.Count())
    {
        REFTAB* entries = &m_graph->m_removedChains;
        Command* cmd = m_command;
        cmd->type = Command::RemoveChains;
        cmd->size = sizeof(Command) + (entries->Count() + 1) * sizeof(unsigned int);
        unsigned int* data = reinterpret_cast<unsigned int*>(m_command + 1);
        *data++ = entries->Count();
        RefRun it;
        entries->RunInitNxtRef(&it);
        for (unsigned int ref = entries->RunNxtRef(&it); it._RunPtr; ref = entries->RunNxtRef(&it))
            *data++ = ref;
        AdvanceCommand();
    }
    AddFilterChainCommands();
    AddSourceCommands(priorities);
    AddListenerCommands();
    m_command->type = Command::End;
}

bool ZDllSound::RenderFrame(REFTAB32& list)
{
    ZGEOM* listener = GetListener();
    if (!listener)
        return false;
    listener->GetRootTM(m_listenerMatrix, m_listenerPos);

    REFTAB32 deleted;
    REFTAB32 pending;
    REFTAB32 audible;
    LINKSORTREFTAB priorities(32, 0);
    GetDeletedSounds(list, deleted);
    DeleteStoppedSounds(list);
    if (!m_synthEnabled)
        return true;
    GetAudiable(list, pending, audible, deleted);
    CalcPrioTab(audible, priorities);
    if (m_groupVolumeChanged)
    {
        REFTAB* playing = &m_playing;
        if (playing)
        {
            RefRun it;
            playing->RunInitNxtRef(&it);
            for (SREF ref = playing->RunNxtRef(&it); it._RunPtr; ref = playing->RunNxtRef(&it))
            {
                ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
                if (sound && !m_groups[sound->m_group].positiveVolume)
                {
                    sound->m_state = SoundState::GroupMuted;
                    deleted.Add(ref);
                }
            }
        }
        m_groupVolumeChanged = false;
    }
    {
        RefRun it;
        priorities.RunInitNxtRef(&it);
        for (SREF ref = priorities.RunNxtRef(&it); it._RunPtr; ref = priorities.RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (sound && !m_groups[sound->m_group].positiveVolume)
                priorities.RunDelRef(&it);
        }
    }
    if (SynthModuleReady())
    {
        m_command = m_frameBuffer;
        m_command->type = Command::End;
        m_command->size = sizeof(Command);
        BuildFrame(priorities, pending, deleted);
        SendCmdFrameBuffer();
    }
    else
    {
        RefRun it;
        deleted.RunInitNxtRef(&it);
        for (SREF ref = deleted.RunNxtRef(&it); it._RunPtr; ref = deleted.RunNxtRef(&it))
        {
            if (!m_removed.Exists(ref))
                m_removed.Add(ref);
        }
    }
    if (g_pSysInterface->m_engine->m_bSoundDisplay)
        DisplaySounds(list);
    if (m_dispInfo != 0.0f)
    {
        DispInfo(list);
        m_displayed = true;
    }
    else if (m_displayed)
        m_displayed = false;
    return true;
}

void ZDllSound::ProcessSynthCmdArray()
{
    if (!FrameReady())
        return;
    Command* cmd = GetSynthCmdArray();
    if (!cmd)
        return;
    while (cmd->type != Command::End)
    {
        switch (cmd->type)
        {
        case Command::AdjustDuration:
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(static_cast<SoundCommand*>(cmd)->ref);
            if (sound)
            {
                TIMETYPE elapsed = g_pSysInterface->m_time - sound->m_time;
                sound->m_duration = sound->m_duration +
                    elapsed.secs * (1.0f / 1024.0f) - sound->m_delay;
            }
            break;
        }
        case Command::Finished:
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(static_cast<SoundCommand*>(cmd)->ref);
            if (sound && !(sound->m_flags & ZSoundObject::Looping) &&
                sound->m_group != SoundGroup::Music && sound->m_state != SoundState::GroupMuted)
                sound->m_state = SoundState::Stopped;
            break;
        }
        default:
            if (!ProcessSynthCmd(reinterpret_cast<const char*>(cmd)))
            {
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
        }
        cmd = cmd->Next();
    }
    cmd = GetSynthCmdArray();
    if (cmd)
        cmd->type = Command::End;
    SignalSoundEngineReady();
}

bool ZDllSound::ProcessSynthCmd(const char*)
{
    return true;
}

void ZDllSound::DeleteSounds(int group)
{
    REFTAB* playing = &m_playing;
    if (playing)
    {
        RefRun it;
        playing->RunInitNxtRef(&it);
        for (SREF ref = playing->RunNxtRef(&it); it._RunPtr; ref = playing->RunNxtRef(&it))
        {
            ZSoundObject* sound = REH2_RESOLVE_SOUND(ref);
            if (sound && sound->m_group == group)
                delete sound;
        }
    }
}

inline ZSoundDllBase::~ZSoundDllBase()
{
}

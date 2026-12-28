#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/soundcommands.h"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/audio/soundstate.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysmemnew.h"
#include "engine/zstdlib/consolecommand.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/savetables.h"
#include "engine/system/_wintel/cconfigurationwintel.h"
#include <string.h>
#include <stdlib.h>

#include "engine/audio/soundengine/environment.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/audio/soundengine/synth.h"
#include "engine/audio/soundengine/synthvoice.h"
#include "engine/system/debugbreak.h"

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();
extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void*, unsigned long);
extern "C" __declspec(dllimport) int __stdcall ResetEvent(void*);
extern "C" __declspec(dllimport) int __stdcall SetEvent(void*);

extern "C" __declspec(dllimport) void __stdcall Sleep(unsigned long);
extern "C" __declspec(dllimport) void* __stdcall CreateThread(
    void*, unsigned long, unsigned long (__stdcall*)(void*), void*, unsigned long, unsigned long*);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriority(void*, int);
extern "C" __declspec(dllimport) int __stdcall SetThreadPriorityBoost(void*, int);

extern "C" __declspec(dllimport) void* __stdcall CreateEventA(void*, int, int, const char*);

unsigned long __stdcall SynthThread(void* data);

void* g_hSynthReady;
void* g_hCommandsReady;
void* g_hSoundEvent;
int g_disableSound;

bool CWindowsSoundModule::FrameReady()
{
    return WaitForSingleObject(g_hFrameReady, 0) == 0 ? true : false;
}

bool CWindowsSoundModule::SendCmdFrameBuffer()
{
    return ZDllSound::SendCmdFrameBuffer() ? true : false;
}

ZDllSound::Command* CWindowsSoundModule::GetSynthCmdArray()
{
    return g_SynthCmdArray;
}

CWindowsSoundModule::CWindowsSoundModule()
{
    m_synth = 0;
    m_frameBuffer = g_CmdFrameBuffer;
    m_deviceCount = 0;
    m_env = 0;
    m_envCommand = 0;
    m_midi = 0;
    m_midiCommand = 0;
    m_envCommand = new CConsoleCommandVar("sound_envdef", "enables environment defenition", &m_env);
    g_pSysInterface->RegisterCommand(m_envCommand);
    m_midiCommand = new CConsoleCommandVar("sound_setmidideviceid", "sets the midi device id", &m_midi);
    g_pSysInterface->RegisterCommand(m_midiCommand);
}

CWindowsSoundModule::~CWindowsSoundModule()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_envCommand);
    delete m_envCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(m_midiCommand);
    delete m_midiCommand;
}

void CWindowsSoundModule::FreeSynth()
{
    if (m_synth)
    {
        while (!SynthModuleReady())
            ;
        m_command = m_frameBuffer;
        m_command->type = Command::Shutdown;
        m_command->size = sizeof(Command);
        AdvanceCommand();
        m_command->type = Command::End;
        m_command->size = sizeof(Command);
        SendCmdFrameBuffer();
        WaitForSingleObject(m_thread, 5000);
        m_synth->Close();
        delete m_synth;
        m_synth = 0;
    }
}

void CWindowsSoundModule::End()
{
    ZDllSound::End();
}

bool CWindowsSoundModule::CleanupBeforeCloseDown()
{
    return false;
}

void CWindowsSoundModule::AllocSequenceStart()
{
}

bool CWindowsSoundModule::Load(ZLoadGame* load)
{
    load->SetBufferNr(ST_SOUNDDLL);
    ZDllSound::Load(load);
    return true;
}

bool CWindowsSoundModule::Save(ZSaveGame* save)
{
    save->SetBufferNr(ST_SOUNDDLL);
    ZDllSound::Save(save);
    return true;
}

int CWindowsSoundModule::GetDeviceCount()
{
    return m_deviceCount;
}

CWindowsSoundModule::Device* CWindowsSoundModule::GetDevice(int index)
{
    if (!m_deviceCount)
        return 0;
    return m_devices[index];
}

CWindowsSoundModule::Device* CWindowsSoundModule::GetDevice(const char* name)
{
    if (!name)
        return GetDevice(0);
    for (int i = 0; i < m_deviceCount; ++i)
        if (!stricmp(GetDevice(i)->name, name))
            return GetDevice(i);
    return GetDevice(0);
}

int CWindowsSoundModule::GetDeviceId(const char* name)
{
    Device* device = GetDevice(name);
    return device ? device->id : 0;
}

void CWindowsSoundModule::ListDevices()
{
    if (m_deviceCount)
        for (int i = 0; i < m_deviceCount; ++i)
            GetDevice(i);
}

inline void CWindowsSoundModule::AddDevice(ZSynthWintel* synth)
{
    m_devices[m_deviceCount] = synth->GetDevice();
    m_devices[m_deviceCount]->id = m_deviceCount;
    ++m_deviceCount;
}

static inline unsigned int EventMask(int& seed)
{
    seed = seed * 69069u + 1;
    return (seed >> 8) & 0x7fff;
}

void CWindowsSoundModule::Initialize()
{
    char* value = 0;
    if (g_pSysInterface->GetOption("NoEnvMorph", &value))
        m_envMorphEnabled = 0;
    else
        m_envMorphEnabled = 1;

    bool directSound = true;
    bool openAL = false;
    bool dieselPower = true;
    if (g_pSysInterface->GetOption("EnableDirectSound", &value) && value)
        directSound = atoi(value) != 0;
    if (g_pSysInterface->GetOption("EnableOpenAL", &value) && value)
        openAL = atoi(value) != 0;
    if (g_pSysInterface->GetOption("EnableDieselPower", &value) && value)
        dieselPower = atoi(value) != 0;

    int streams = 4;
    if (g_pSysInterface->GetOption("NumberOfStreams", &value) && value)
    {
        streams = atoi(value);
        if (streams < 1)
            streams = 1;
        else if (streams > 4)
            streams = 4;
    }
    m_streamCount = streams;
    if (directSound)
    {
        ZSynthDS* synth = new ZSynthDS;
        DirectSoundDevice* device = static_cast<DirectSoundDevice*>(synth->GetDevice());
        if (g_pSysInterface->GetOption("EaxDisable", &value))
            device->enableEAX = false;
        else
            device->enableEAX = true;
        if (synth->Probe())
            AddDevice(synth);
        delete synth;
    }
    if (openAL)
    {
        COpenALSynth* synth = new COpenALSynth;
        if (synth->Probe())
            AddDevice(synth);
        delete synth;
    }
    if (dieselPower)
    {
        CDieselPowerSynth* synth = new CDieselPowerSynth;
        if (synth->Probe())
        {
            AddDevice(synth);
            DieselPowerDevice* device = static_cast<DieselPowerDevice*>(synth->GetDevice());
            device->flush = DieselPowerDevice::FlushAll;
            char* mode;
            if (g_pSysInterface->GetOption("Dp_Flush", &mode))
            {
                if (!stricmp(mode, "default"))
                    device->flush = DieselPowerDevice::FlushDefault;
                else if (!stricmp(mode, "engine"))
                    device->flush = DieselPowerDevice::FlushEngine;
                else if (!stricmp(mode, "allbutlistener"))
                    device->flush = DieselPowerDevice::FlushAllButListener;
                else if (!stricmp(mode, "all"))
                    device->flush = DieselPowerDevice::FlushAll;
            }
        }
        delete synth;
    }

    // The event name "EV_8566" is stored masked on Windows.
    const unsigned int key = 0x3cd760;
    const unsigned int a = key * 69069u + 1;
    const unsigned int b = a * 69069u + 1;
    const unsigned int c = b * 69069u + 1;
    const unsigned int d = c * 69069u + 1;
    unsigned int event[2];
    event[0] = ('E' | 'V' << 8 | '_' << 16 | '8' << 24) ^
        ((a >> 8 & 0x7fff) | (b >> 8 & 0x7fff) << 16);
    event[1] = ('5' | '6' << 8 | '6' << 16) ^
        ((c >> 8 & 0x7fff) | (d >> 8 & 255) << 16);
    int seed = key;
    unsigned short* p = reinterpret_cast<unsigned short*>(event);
    for (int i = 0; i < 3; ++i)
        *p++ ^= EventMask(seed);
    *reinterpret_cast<char*>(p) ^= EventMask(seed);
    g_hSoundEvent = CreateEventA(0, 1, 0, reinterpret_cast<char*>(event));
    g_hCommandsReady = CreateEventA(0, 0, 1, 0);
    g_hSynthReady = CreateEventA(0, 1, 1, 0);
    CConfigurationWin* config = static_cast<CConfigurationWin*>(g_pSysInterface->GetConfiguration());
    if (config)
    {
        int buffers = 16;
        bool eax = false;
        char* text;
        if (g_pSysInterface->GetOption("UseEAX", &text))
            eax = atoi(text) != 0;
        if (g_pSysInterface->GetOption("NumSoundBuffers", &text))
            buffers = atoi(text);
        config->SetNumSoundBuffers(buffers);
        config->SetUseEAX(eax);
    }
    ZDllSound::Initialize();
}

void CWindowsSoundModule::ReinstallSynth()
{
    char* state = m_synth->m_headers;
    m_synth->m_headers = 0;
    char* data = m_synth->m_waveData;
    m_synth->m_waveData = 0;
    char name[256];
    strcpy(name, m_synth->m_name);
    InstallSynthesizer();
    m_synth->m_headers = state;
    m_synth->m_waveData = data;
    m_synth->Restore(0, name);
}

bool CWindowsSoundModule::InstallSynthesizer()
{
    if (!m_deviceCount)
        return false;
    ListDevices();
    FreeSynth();
    CConfigurationWin* config = static_cast<CConfigurationWin*>(g_pSysInterface->GetConfiguration());
    const char* name = 0;
    int count = 16;
    bool eax = false;
    bool hardware = true;
    if (config)
    {
        name = config->GetGenericOption("SoundRender");
        GetDevice(name);
        eax = config->m_useEAX;
        count = config->GetGenericInt("NumSoundBuffers", count);
        if (config->GetGenericInt("ForceSoftBuffers", 0))
        {
            hardware = false;
            eax = false;
        }
    }

    DirectSoundDevice* directSound = 0;
    Device* device = GetDevice(name);
    if (device)
    {
        if (!stricmp(device->name, "OpenAL"))
            m_synth = new COpenALSynth;
        else if (!stricmp(device->name, "DieselPower"))
            m_synth = new CDieselPowerSynth;
        else if (!stricmp(device->name, "DirectSound"))
        {
            m_synth = new ZSynthDS;
            directSound = static_cast<DirectSoundDevice*>(m_synth->GetDevice());
        }
    }

    if (m_synth)
    {
        device = GetDevice(name);
        if (count > device->maxBuffers)
            count = device->maxBuffers;
        if (!device->supportsEAX)
            eax = false;
        m_synth->SetNumBuffers(count);
        m_synth->SetUseEAX(eax);
        if (directSound)
        {
            if (!directSound->hardware)
                static_cast<ZSynthDS*>(m_synth)->m_hardware = false;
            else
                static_cast<ZSynthDS*>(m_synth)->m_hardware = hardware;
        }
        m_synth->m_streamCount = m_streamCount;
        if (!m_synth->Initialize())
        {
            delete m_synth;
            m_synth = 0;
            return false;
        }
        unsigned long id;
        m_thread = CreateThread(0, 0, SynthThread, m_synth, 0, &id);
        SetThreadPriority(m_thread, 15);
        SetThreadPriorityBoost(m_thread, 1);
    }
    return true;
}

bool CWindowsSoundModule::RenderFrame()
{
    if (!g_disableSound)
        ZDllSound::RenderFrame();
    return true;
}

bool CWindowsSoundModule::SynthModuleReady()
{
    return WaitForSingleObject(g_hSynthReady, 0) == 0 ? true : false;
}

void CWindowsSoundModule::SignalSoundEngineReady()
{
    // The supplied Windows image returns immediately at slot +0x180.
    // Preserve EAX without changing the shared void signature. This
    // accounts only for the entry, not the original implementation.
    __asm xor eax, eax
    __asm inc eax
}

void CWindowsSoundModule::ResetSynthReady()
{
    ResetEvent(g_hSynthReady);
}

unsigned long __stdcall SynthThread(void* data)
{
    ZSynthWintel* synth = static_cast<ZSynthWintel*>(data);
    while (synth->m_running)
    {
        if (synth->FramePending())
        {
            synth->RunFrame();
            synth->CompleteFrame();
        }
        if (!synth->m_running)
            break;
        synth->Update();
        Sleep(15);
    }
    return 0;
}

void CWindowsSoundModule::CalculateSoundGraph()
{
    delete m_graph;
    m_graph = new ZSoundGraphEdit;
    static_cast<ZSoundGraphEdit*>(m_graph)->CalculateGraph();
}

char* CWindowsSoundModule::GetSoundGraph(unsigned int* size)
{
    unsigned int exitCount = m_graph->m_exitCount;
    unsigned int pairCount = m_graph->m_pairCount;
    unsigned int roomCount = m_graph->m_roomCount;
    unsigned int connectionCount = m_graph->m_connectionCount;
    unsigned int exitSize = exitCount * sizeof(SExit);
    unsigned int pairSize = pairCount * sizeof(SExitPair);
    unsigned int roomSize = roomCount * sizeof(ZSoundGraph::Room);
    unsigned int connectionSize = connectionCount * sizeof(unsigned int);
    unsigned int total = 4 * sizeof(unsigned int) + exitSize + pairSize + roomSize + connectionSize;
    char* data = new char[total];
    char* result = data;
    *reinterpret_cast<unsigned int*>(data) = exitCount;
    data += sizeof(unsigned int);
    *reinterpret_cast<unsigned int*>(data) = pairCount;
    data += sizeof(unsigned int);
    *reinterpret_cast<unsigned int*>(data) = roomCount;
    data += sizeof(unsigned int);
    *reinterpret_cast<unsigned int*>(data) = connectionCount;
    data += sizeof(unsigned int);
    memcpy(data, m_graph->m_exits, exitSize);
    data += exitSize;
    memcpy(data, m_graph->m_pairs, pairSize);
    data += pairSize;
    memcpy(data, m_graph->m_rooms, roomSize);
    data += roomSize;
    memcpy(data, m_graph->m_connections, connectionSize);
    *size = total;
    return result;
}

char* CWindowsSoundModule::GetRemapTable(unsigned int* size)
{
    ZSoundGraphEdit* graph = static_cast<ZSoundGraphEdit*>(m_graph);
    char* result = new char[graph->m_remapSize];
    memcpy(result, graph->m_remap, graph->m_remapSize);
    *size = graph->m_remapSize;
    return result;
}

char* CWindowsSoundModule::TEMPCALCSOUNDGRAPH(unsigned int* size)
{
    CalculateSoundGraph();
    unsigned int graphSize = 0;
    unsigned int remapSize = 0;
    char* graph = GetSoundGraph(&graphSize);
    char* remap = GetRemapTable(&remapSize);
    char* result = new char[graphSize + remapSize];
    memcpy(result, graph, graphSize);
    memcpy(result + graphSize, remap, remapSize);
    delete[] graph;
    delete[] remap;
    *size = graphSize + remapSize;
    delete m_graph;
    return result;
}

void CWindowsSoundModule::BuildFrame(LINKSORTREFTAB& priorities, REFTAB32& pending, REFTAB32& deleted)
{
    ZDllSound::BuildFrame(priorities, pending, deleted);
}

struct EnvironmentDefinition
{
    unsigned char unknown[0x84];
    SoundEnvironment environment;
};

void CWindowsSoundModule::AddFilterChainCommands()
{
    if (!m_graph)
        return;

    Command* cmd = m_command;
    cmd->type = Command::BeginChains;
    cmd->size = sizeof(Command);
    AdvanceCommand();
    SPath* paths = m_graph->m_paths;
    for (int i = 0; i < m_graph->m_pathCount; ++i)
    {
        SPath* path = &paths[i];
        ChainCommand* chain = static_cast<ChainCommand*>(m_command);
        chain->type = Command::BeginChain;
        chain->size = sizeof(ChainCommand);
        AdvanceCommand();
        chain->newChain = path->newChain;
        chain->previousChain = path->previousChain;

        for (int j = 0; j < path->count; ++j)
        {
            SPath::Node* node = &path->nodes[j];
            switch (node->type)
            {
            case SoundFilter::DefaultReverb:
                cmd = m_command;
                cmd->size = sizeof(FilterCommand);
                cmd->type = Command::DefaultReverb;
                AdvanceCommand();
                break;
            case SoundFilter::Reverb:
            {
                SoundEnvironment* env;
                if (m_env != 0.0f)
                {
                    EnvironmentDefinition* def = static_cast<EnvironmentDefinition*>(ResolveReference(node->index));
                    env = def ? &def->environment : 0;
                }
                else
                    env = reinterpret_cast<SoundEnvironment*>(m_sounds + node->index);
                if (env)
                {
                    EnvironmentCommand* filter = static_cast<EnvironmentCommand*>(m_command);
                    filter->size = sizeof(EnvironmentCommand);
                    filter->type = Command::Reverb;
                    filter->environment = *env;
                }
                AdvanceCommand();
                break;
            }
            case SoundFilter::MorphReverb:
            {
                SoundEnvironment* first = 0;
                SoundEnvironment* second = 0;
                if (m_env != 0.0f)
                {
                    EnvironmentDefinition* def = static_cast<EnvironmentDefinition*>(ResolveReference(node->index));
                    if (def)
                        first = &def->environment;
                    def = static_cast<EnvironmentDefinition*>(ResolveReference(m_graph->m_environment));
                    if (def)
                        second = &def->environment;
                }
                else
                {
                    first = reinterpret_cast<SoundEnvironment*>(m_sounds + node->index);
                    second = reinterpret_cast<SoundEnvironment*>(m_sounds + m_graph->m_environment);
                }
                if (first && second)
                {
                    EAXLISTENERPROPERTIES a, b, result;
                    memset(&a, 0, sizeof(a));
                    memset(&b, 0, sizeof(b));
                    memset(&result, 0, sizeof(result));
                    m_synth->ExpandEnvironment(&a, first);
                    m_synth->ExpandEnvironment(&b, second);
                    EAX3ListenerInterpolate(&a, &b, m_graph->m_blend, &result, false);
                    EnvironmentCommand* filter = static_cast<EnvironmentCommand*>(m_command);
                    filter->size = sizeof(EnvironmentCommand);
                    filter->type = Command::Reverb;
                    m_synth->CompactEnvironment(&filter->environment, &result);
                    AdvanceCommand();
                }
                break;
            }
            case SoundFilter::Exit:
            {
                SExit* exit = &m_graph->m_exits[node->index];
                ExitCommand* filter = static_cast<ExitCommand*>(m_command);
                filter->size = sizeof(ExitCommand);
                filter->type = Command::ExitFilter;
                filter->adjustment = exit->adjustment;
                filter->unknown_0010 = 0;
                AdvanceCommand();
                break;
            }
            case SoundFilter::GateAngle:
            {
                ExitCommand* filter = static_cast<ExitCommand*>(m_command);
                filter->size = sizeof(ExitCommand);
                filter->type = Command::GateAngleFilter;
                filter->adjustment = node->cosine;
                AdvanceCommand();
                break;
            }
            default:
                if (g_pInt3Handler)
                    g_pInt3Handler();
                else
                    ZDebugBreak();
            }
        }
        cmd = m_command;
        cmd->type = Command::EndChain;
        cmd->size = sizeof(Command);
        AdvanceCommand();
    }
    cmd = m_command;
    cmd->size = sizeof(Command);
    cmd->type = Command::EndChains;
    AdvanceCommand();
}

void CWindowsSoundModule::AddSourceCommand(ZSoundObject* sound, SStartSoundBase* cmd)
{
    cmd->volume = sound->m_volume * sound->m_level;
    cmd->volume *= m_groups[sound->m_group].volume * m_masterVolume;
    cmd->pitch = sound->m_pitch;
    switch (sound->m_type)
    {
    case SoundType::Spatial3D:
    {
        StartSound3D* spatial = static_cast<StartSound3D*>(cmd);
        cmd->type = Command::Source3D;
        cmd->size = sizeof(StartSound3D);
        float minimum = sound->m_minDistance;
        spatial->minimum = minimum;
        float maximum = sound->m_maxDistance;
        spatial->maximum = maximum;
        float hotSpot = sound->m_hotSpot;
        spatial->hotSpot = hotSpot;
        float fallOff = sound->m_fallOff;
        spatial->fallOff = fallOff;
        float coneOutsideVolume = sound->m_coneOutsideVolume;
        spatial->coneOutsideVolume = coneOutsideVolume;
        vcpy(spatial->direction, sound->m_rootDirection);
        vcpy(spatial->pos, sound->m_rootPosition);
        spatial->velocity[0] = spatial->velocity[1] = spatial->velocity[2] = 0;
        break;
    }
    case SoundType::Panned2:
    case SoundType::Panned3:
    case SoundType::Global2D:
        cmd->type = Command::Source2D;
        cmd->size = sizeof(StartSound2D);
        static_cast<StartSound2D*>(cmd)->pan = sound->m_pan;
        break;
    default:
        if (g_pInt3Handler)
            g_pInt3Handler();
        else
            ZDebugBreak();
    }
}

void CWindowsSoundModule::AddListenerCommands()
{
    ListenerCommand* cmd = static_cast<ListenerCommand*>(m_command);
    cmd->size = sizeof(ListenerCommand);
    cmd->type = Command::UpdateListener;
    mcpy(cmd->matrix, m_listenerMatrix);
    vcpy(cmd->pos, m_listenerPos);
    cmd->velocity[0] = cmd->velocity[1] = cmd->velocity[2] = 0;
    AdvanceCommand();
}

void* CWindowsSoundModule::GetSynth()
{
    return m_synth;
}

bool ZSynthWintel::FramePending()
{
    return WaitForSingleObject(g_hSynthReady, 0) == 258 ? true : false;
}

void ZSynthWintel::CompleteFrame()
{
    SetEvent(g_hSynthReady);
}

template<class D, class S>
static inline void CopyEnvironment(D* output, const S* input)
{
    output->environment = input->environment;
    output->environmentSize = input->environmentSize;
    output->diffusion = input->diffusion;
    output->room = input->room;
    output->roomHF = input->roomHF;
    output->roomLF = input->roomLF;
    output->decayTime = input->decayTime;
    output->decayHFRatio = input->decayHFRatio;
    output->decayLFRatio = input->decayLFRatio;
    output->reflections = input->reflections;
    output->reflectionsDelay = input->reflectionsDelay;
    output->reverb = input->reverb;
    output->reverbDelay = input->reverbDelay;
    output->echoTime = input->echoTime;
    output->echoDepth = input->echoDepth;
    output->modulationTime = input->modulationTime;
    output->modulationDepth = input->modulationDepth;
    output->airAbsorptionHF = input->airAbsorptionHF;
    output->hfReference = input->hfReference;
    output->lfReference = input->lfReference;
    output->roomRolloff = input->roomRolloff;
    output->flags = input->flags;
}

void ZSynthWintel::ExpandEnvironment(EAXLISTENERPROPERTIES* output, const SoundEnvironment* input)
{
    CopyEnvironment(output, input);
}

void ZSynthWintel::CompactEnvironment(SoundEnvironment* output, const EAXLISTENERPROPERTIES* input)
{
    CopyEnvironment(output, input);
}

int ZSynthWintel::SetNumBuffers(int count)
{
    CWindowsSoundModule::Device* device = GetDevice();
    if (count > device->maxBuffers)
        m_numBuffers = device->maxBuffers;
    else
        m_numBuffers = count;
    return m_numBuffers;
}

bool ZSynthWintel::SetUseEAX(bool enable)
{
    CWindowsSoundModule::Device* device = GetDevice();
    m_useEAX = false;
    if (enable && device->supportsEAX)
        m_useEAX = true;
    return m_useEAX;
}

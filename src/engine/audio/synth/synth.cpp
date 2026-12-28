#define REH2_GAME_IMPORT_VIEW
#include "engine/system/module_operators.h"
#include "engine/audio/soundengine/synth.h"
#include "engine/audio/soundengine/soundcommands.h"
#include "engine/audio/soundengine/synthvoice.h"
#include "engine/audio/soundengine/soundgraph.h"
#include "engine/audio/soundengine/synthlistener.h"
#include "engine/drawing/renderbase.h"
#include "engine/system/sysinterface.h"
#include "engine/system/sysfile.h"
#include <stdio.h>
#include <string.h>
#include "engine/system/debugbreak.h"

extern REH2_GAME_IMPORT void (__fastcall* g_pInt3Handler)();

extern "C" __declspec(dllimport) unsigned long __stdcall WaitForSingleObject(void*, unsigned long);
extern "C" __declspec(dllimport) int __stdcall SetEvent(void*);
extern "C" __declspec(dllimport) void* __stdcall CreateEventA(void*, int, int, const char*);

void* g_hFrameReady = 0;
ZDllSound::Command g_SynthCmdArray[SynthCommandBytes / sizeof(ZDllSound::Command)];

CSynth::CSynth()
{
    m_unknown_0004 = 0;
    m_numBuffers = 16;
    m_maxPlaying = 16;
    m_unknown_804d = 0;
    m_unknown_8051 = 0;
    m_listener = 0;
    m_chainCount = 0;
    m_streams = 0;
    m_name = 0;
    m_headers = 0;
    m_playing = 0;
    m_frameBuffer = 0;
    m_running = false;
    m_stoppedCount = 0;
    m_finishedCount = 0;
    m_headerSize = 0;
    BeginCommands();
}

CSynth::~CSynth()
{
}

void CSynth::Slot04()
{
}

void CSynth::CreateBuffers()
{
    m_buffers = new CSynthVoice*[m_numBuffers];
    for (int i = 0; i < m_numBuffers; ++i)
        m_buffers[i] = CreateBuffer();
}

void CSynth::Close()
{
    Clear();
    delete m_streams;
    m_streams = 0;
    if (m_name)
        delete[] m_name;
    m_name = 0;
    delete m_listener;
    m_listener = 0;
    for (int i = 0; i < m_numBuffers; ++i)
        delete m_buffers[i];
    delete[] m_buffers;
    m_buffers = 0;
}

bool CSynth::Initialize()
{
    if (!OpenDevice())
        return false;
    CreateBuffers();
    CreateStreamManager();
    m_running = true;
    return true;
}

void CSynth::Restore(int, char* name)
{
    if (name)
    {
        m_name = new char[strlen(name) + 1];
        strcpy(m_name, name);
        if (m_streams)
            m_streams->Restore(name);
    }
}

void CSynth::Reset()
{
    m_unknown_0004 = 0;
    BeginCommands();
}

void CSynth::Clear()
{
    m_unknown_8059 = 0;
    m_unknown_804d = 0;
    m_chainCount = 0;
    m_unknown_8051 = 0;
    if (m_headers)
        delete[] m_headers;
    m_headers = 0;
    if (m_name)
        delete[] m_name;
    m_name = 0;
    for (int i = 0; i < m_numBuffers; ++i)
    {
        m_buffers[i]->Clear();
        m_buffers[i]->Free();
    }
    if (m_streams)
        m_streams->Clear();
    m_stoppedCount = 0;
    m_finishedCount = 0;
}

static inline char* WaveAt(char* base, unsigned int offset)
{
    if (!base)
        return 0;
    if (!offset)
        return 0;
    return base + offset;
}

SynthWave* CSynth::GetWave(unsigned int offset)
{
    return reinterpret_cast<SynthWave*>(WaveAt(m_headers, offset));
}

unsigned int CSynth::WaveLength(SynthWave* wave)
{
    return wave->sampleCount / wave->sampleRate / wave->channels;
}

CSynthVoice* CSynth::SelectBuffer(unsigned int priority, SynthWave* wave, bool)
{
    m_playing = 0;
    int streams = 0;
    for (int i = 0; i < m_numBuffers; ++i)
    {
        CSynthVoice* buffer = m_buffers[i];
        if (buffer->m_active)
        {
            if (buffer->m_wave->StreamFlag())
                ++streams;
            ++m_playing;
        }
    }

    bool full = false;
    if (streams == CSynthStreamManager::MaxStreams && wave->StreamFlag())
        full = true;
    CSynthVoice* selected = 0;
    if (m_playing == m_maxPlaying || full)
    {
        for (int j = 0; j < m_numBuffers; ++j)
        {
            CSynthVoice* buffer = m_buffers[j];
            if (buffer->m_active)
            {
                if (full)
                {
                    if (!selected)
                    {
                        if (buffer->m_wave && buffer->m_wave->StreamFlag())
                            selected = buffer;
                    }
                    else if (selected->m_wave->StreamFlag() && buffer->m_priority <= selected->m_priority)
                        selected = buffer;
                }
                else if (!selected || buffer->m_priority <= selected->m_priority)
                    selected = buffer;
            }
        }
        if (selected)
        {
            if (full)
            {
                if (selected->m_priority <= priority)
                    return selected;
            }
            else if (selected->m_priority < priority)
                return selected;
            return 0;
        }
    }
    for (int k = 0; k < m_numBuffers; ++k)
    {
        CSynthVoice* buffer = m_buffers[k];
        if (!buffer->m_active)
        {
            ++m_playing;
            return buffer;
        }
        if (!selected)
            selected = buffer;
        else if (buffer->m_priority < selected->m_priority)
            selected = buffer;
    }
    return selected->m_priority < priority ? selected : 0;
}

void CSynth::Slot14()
{
    Clear();
}

bool CSynth::CommandsReady()
{
    return true;
}

void CSynth::SignalCommands()
{
}

void CSynth::BeginCommands()
{
    m_command = g_SynthCmdArray;
    Command* cmd = m_command;
    cmd->type = Command::End;
    cmd->size = sizeof(Command);
}

void CSynth::UpdateBuffers()
{
    for (int i = 0; i < m_numBuffers; ++i)
    {
        CSynthVoice* voice = m_buffers[i];
        if (voice->m_active)
        {
            voice->Update();
            if (!voice->m_playing && voice->m_started)
            {
                voice->Start();
                if (voice->m_type == CSynthVoice::Streamed)
                {
#if defined(REH2_SYNTH_QUEUE_STORES)
                    m_stopped[m_stoppedCount++] = voice->m_ref;
#else
#ifndef REH2_SYNTH_SCALAR
                    // Both loads survive. Windows has four NOPs in place of
                    // the stopped reference store at 0x5fa19c.
                    static_cast<volatile CSynth*>(this)->m_stoppedCount;
                    static_cast<volatile CSynthVoice*>(voice)->m_ref;
                    __asm
                    {
                        nop
                        nop
                        nop
                        nop
                    }
#endif
                    ++m_stoppedCount;
#endif
                }
            }
        }
    }
}

inline void CSynth::AppendReply(int type, const SREF& ref)
{
    SoundCommand* cmd = static_cast<SoundCommand*>(m_command);
    cmd->type = type;
    cmd->size = sizeof(SoundCommand);
    cmd->ref = ref;
    m_command = static_cast<SoundCommand*>(m_command) + 1;
}

void CSynth::WriteCommands()
{
    Slot30();
    for (int i = 0; i < m_stoppedCount; ++i)
        AppendReply(Command::AdjustDuration, m_stopped[i]);
    for (int j = 0; j < m_finishedCount; ++j)
        AppendReply(Command::Finished, m_finished[j]);
    m_stoppedCount = 0;
    m_finishedCount = 0;
}

void CSynth::Slot30()
{
}

void CSynth::Update()
{
    UpdateBuffers();
    if (CommandsReady())
    {
        BeginCommands();
        WriteCommands();
        Command* cmd = m_command;
        cmd->size = sizeof(Command);
        cmd->type = Command::End;
        ++m_command;
        SendCommands();
    }
}

bool CSynth::SendCommands()
{
    SignalCommands();
    return true;
}

ZSynthWintel::ZSynthWintel()
{
    m_refreshBuffers = false;
    m_streams = 0;
    m_waveData = 0;
    m_unknown_a272 = false;
    m_unknown_8055 = 8;
    m_frameBuffer = g_CmdFrameBuffer;
}

ZSynthWintel::~ZSynthWintel()
{
}

void ZSynthWintel::LoadHeaders(int size, const char* path)
{
    m_headers = new char[size];
    g_pSysFile->Load(path, m_headers, size, 0, false);
}

void ZSynthWintel::LoadWaves(int size, const char* path)
{
    m_waveData = new char[size];
    g_pSysFile->Load(path, m_waveData, size, 0, false);
}

void ZSynthWintel::Clear()
{
    if (m_waveData)
        delete[] m_waveData;
    m_waveData = 0;
    CSynth::Clear();
}

void ZSynthWintel::Close()
{
    if (m_streams)
        static_cast<CWindowsSynthStreamManager*>(m_streams)->Close();
    CSynth::Close();
}

bool ZSynthWintel::CommandsReady()
{
    return WaitForSingleObject(g_hCommandsReady, 0) == 0 ? true : false;
}

void ZSynthWintel::SignalCommands()
{
    SetEvent(g_hFrameReady);
}

HWND__* ZSynthWintel::GetWindow()
{
    if (g_pSysInterface->m_currentRender)
        return g_pSysInterface->m_currentRender->GetWindowHandle();
    return g_pSysInterface->m_window;
}

void ZSynthWintel::RefreshBuffers()
{
    for (int i = 0; i < m_numBuffers; ++i)
    {
        CSynthVoice* voice = m_buffers[i];
        if (voice && voice->m_wave)
            GetWaveName(voice->m_wave);
    }
}

void ZSynthWintel::ApplyChain(SynthChain*, int)
{
}

void ZSynthWintel::Slot80()
{
}

void ZSynthWintel::Apply(unsigned int)
{
}

void ZSynthWintel::ApplyList(unsigned int* list, int count)
{
    for (int i = 0; i < count; ++i)
        Apply(list[i]);
}

void ZSynthWintel::Update()
{
    if (m_streams)
        m_streams->Update();
    CSynth::Update();
}

void ZSynthWintel::RunFrame()
{
    CSynth::RunFrame();
    if (m_refreshBuffers)
        RefreshBuffers();
}

bool ZSynthWintel::Initialize()
{
    g_hFrameReady = CreateEventA(0, 0, 0, 0);
    if (!CSynth::Initialize())
        return false;
    return CreateListener() ? true : false;
}

// The formatted chain descriptions are discarded in this build.
static inline void FormatFilters(char* text, SynthChain& chain, bool verbose)
{
    for (int j = 0; j < chain.count; ++j)
    {
        SynthChain::Filter& filter = chain.filters[j];
        switch (filter.type)
        {
        case SoundFilter::Exit:
        {
            char value[20];
            if (verbose)
                sprintf(value, "%5.2f", static_cast<ExitCommand*>(filter.command)->adjustment);
            strcat(text, "lowp ");
            if (verbose)
                strcat(text, value);
            break;
        }
        case SoundFilter::Reverb:
            strcat(text, "reverb ");
            break;
        case SoundFilter::DefaultReverb:
            strcat(text, "default reverb ");
            break;
        default:
            strcat(text, "Unknown ");
        }
    }
}

void ZSynthWintel::FormatChains()
{
    for (int i = 0; i < m_chainCount; ++i)
    {
        char text[512] = "";
        sprintf(text, "chain %2d: ", i);
        FormatFilters(text, m_chains[i], false);
    }
}

CDieselPowerSynth::CDieselPowerSynth()
{
    m_engine = 0;
}

CWindowsSoundModule::Device* CDieselPowerSynth::GetDevice()
{
    return &g_dieselPowerDevice;
}

bool CDieselPowerSynth::Probe()
{
    strcpy(g_dieselPowerDevice.description, "AM:3D DieselPower");
    strcpy(g_dieselPowerDevice.name, "DieselPower");
    if (!OpenDevice())
        return false;
    g_dieselPowerDevice.supportsEAX = false;
    g_dieselPowerDevice.maxBuffers = 32;
    CloseDevice();
    return true;
}

CDieselPowerSynth::~CDieselPowerSynth()
{
}

void CDieselPowerSynth::Close()
{
    ZSynthWintel::Close();
    CloseDevice();
}

CWindowsSoundModule::Device* COpenALSynth::GetDevice()
{
    return &g_openALDevice;
}

COpenALSynth::COpenALSynth()
{
}

COpenALSynth::~COpenALSynth()
{
}

void COpenALSynth::Close()
{
    ZSynthWintel::Close();
    CloseDevice();
}

void COpenALSynth::FormatChains()
{
}

void COpenALSynth::SlotBC()
{
}

ZSynthDS::ZSynthDS()
{
    m_device = 0;
    m_useEAX = false;
    m_hardware = true;
}

ZSynthDS::~ZSynthDS()
{
}

void ZSynthDS::FormatChains()
{
    for (int i = 0; i < m_chainCount; ++i)
    {
        char text[512] = "";
        g_pSysInterface->BeforeFormat()->SPrintF(text, "chain %2d: ", i);
        FormatFilters(text, m_chains[i], true);
    }
}

CWindowsSoundModule::Device* ZSynthDS::GetDevice()
{
    return &g_directSoundDevice;
}

void ZSynthDS::RunFrame()
{
    ZSynthWintel::RunFrame();
}

void ZSynthDS::Update()
{
    ZSynthWintel::Update();
}

void ZSynthDS::Close()
{
    ZSynthWintel::Close();
    CloseDevice();
}

char* CSynth::GetWaveName(SynthWave* wave)
{
    return wave ? m_headers + wave->nameOffset : 0;
}

void CSynth::RunFrame()
{
    Command* cmd = m_frameBuffer;
    while (cmd->type != Command::End)
    {
        switch (static_cast<unsigned int>(cmd->type))
        {
        case Command::Source2D:
        case Command::Source3D:
        {
            SStartSoundBase* start = static_cast<SStartSoundBase*>(cmd);
            SynthWave* wave = GetWave(start->waveOffset);
            if (!wave || !wave->fileOffset)
                break;
            if (!m_streams && wave->StreamFlag())
                break;
            CSynthVoice* active = 0;
            for (int i = 0; i < m_numBuffers; ++i)
            {
                CSynthVoice* voice = m_buffers[i];
                if (voice && voice->IsActive(start->ref))
                {
                    active = voice;
                    break;
                }
            }
            if (active)
            {
                active->Apply(start);
                break;
            }
            if (!start->start && !start->looping)
                break;
            CSynthVoice* voice = SelectBuffer(start->priority, wave, true);
            if (voice)
            {
                voice->m_looping = start->looping != 0;
                bool created;
                if (cmd->type == Command::Source3D)
                    created = voice->Create(wave, CSynthVoice::Spatial3D);
                else
                    created = voice->Create(wave, CSynthVoice::Panned2D);
                if (created)
                    voice->Apply(start);
                else
                    voice->Free();
            }
            break;
        }
        case Command::StopSource:
        {
            SoundCommand* stop = static_cast<SoundCommand*>(cmd);
            for (int i = 0; i < m_numBuffers; ++i)
            {
                CSynthVoice* voice = m_buffers[i];
                if (voice->IsActive(stop->ref))
                    voice->Clear();
            }
            break;
        }
        case Command::UpdateListener:
            m_listener->Update(static_cast<ListenerCommand*>(cmd));
            break;
        case Command::FreeBuffers:
        {
            for (int i = 0; i < m_numBuffers; ++i)
                m_buffers[i]->Free();
            break;
        }
        case Command::RemoveChains:
        {
            unsigned int* refs = reinterpret_cast<unsigned int*>(cmd + 1);
            ApplyList(refs + 1, refs[0]);
            break;
        }
        case Command::BeginChains:
        {
            int chain = 0;
            int filter = 0;
            while (cmd->type != Command::EndChains)
            {
                switch (static_cast<unsigned int>(cmd->type))
                {
                case Command::BeginChain:
                {
                    ChainCommand* begin = static_cast<ChainCommand*>(cmd);
                    m_chains[chain].newChain = begin->newChain;
                    m_chains[chain].previousChain = begin->previousChain;
                    break;
                }
                case Command::DefaultReverb:
                    m_chains[chain].filters[filter].command = 0;
                    m_chains[chain].filters[filter++].type = SoundFilter::DefaultReverb;
                    break;
                case Command::Reverb:
                    m_chains[chain].filters[filter].command = cmd;
                    m_chains[chain].filters[filter++].type = SoundFilter::Reverb;
                    break;
                case Command::ExitFilter:
                    m_chains[chain].filters[filter].command = cmd;
                    m_chains[chain].filters[filter++].type = SoundFilter::Exit;
                    break;
                case Command::GateAngleFilter:
                    m_chains[chain].filters[filter].command = cmd;
                    m_chains[chain].filters[filter++].type = SoundFilter::GateAngle;
                    break;
                case Command::EndChain:
                    m_chains[chain].count = filter;
                    ApplyChain(&m_chains[chain], chain);
                    ++chain;
                    filter = 0;
                    break;
                }
                cmd = cmd->Next();
            }
            m_chainCount = chain;
            Slot80();
            FormatChains();
            break;
        }
        case Command::PushScene:
            Reset();
            break;
        case Command::InstallWaveHeaders:
        {
            ZDllSound::WaveCommand* wave = static_cast<ZDllSound::WaveCommand*>(cmd);
            if (strlen(wave->path))
            {
                m_headerSize = wave->index;
                LoadHeaders(wave->index, wave->path);
            }
            break;
        }
        case Command::InstallWaves:
        {
            ZDllSound::WaveCommand* wave = static_cast<ZDllSound::WaveCommand*>(cmd);
            LoadWaves(wave->index, wave->path);
            break;
        }
        case Command::PopScene:
            Slot14();
            break;
        case Command::InstallStreamWaves:
        {
            ZDllSound::WaveCommand* wave = static_cast<ZDllSound::WaveCommand*>(cmd);
            Restore(wave->index, wave->path);
            break;
        }
        default:
            if (g_pInt3Handler)
                g_pInt3Handler();
            else
                ZDebugBreak();
            break;
        case Command::Shutdown:
            m_running = false;
            break;
        case 0x200:
            m_unknown_0004 = 187;
            break;
        }
        cmd = cmd->Next();
    }
    m_frameBuffer->type = Command::End;
}

char* ZSynthWintel::GetWaveBytes(unsigned int offset)
{
    return WaveAt(m_waveData, offset);
}

bool ZSynthWintel::CreateStreamManager()
{
    m_streams = new CWindowsSynthStreamManager;
    m_streams->m_streamCount = m_streamCount;
    m_streams->Initialize();
    return true;
}

bool COpenALSynth::GetUseEAX()
{
    return m_useEAX;
}

void COpenALSynth::EnableHardware(bool enable)
{
    m_hardware = enable;
}

void COpenALSynth::EnableEAX(bool enable)
{
    m_useEAX = enable;
}

#ifndef REH2_SOUND_ENGINE_SYNTH_H
#define REH2_SOUND_ENGINE_SYNTH_H

#include "engine/audio/soundengine/soundpc.h"
#include "engine/audio/soundengine/environment.h"

// Windows synthesis classes. Names remain provisional.
#pragma pack(push, 1)
struct HWND__;
class CSynthVoice;
class CSynthStreamManager;
class CSynthListener;

struct SynthWave
{
    unsigned int kind;
    unsigned int nameOffset;
    unsigned int flags;
    unsigned int sampleRate;
    unsigned int bitsPerSample;
    unsigned int dataSize;
    unsigned int fileSize;
    unsigned int channels;
    unsigned int fileOffset;
    unsigned int sampleCount;
    unsigned int blockAlign;
    unsigned int samplesPerBlock;

    enum { PCM = 1, IMA_ADPCM = 0x11, Vorbis = 0x1000, Stream = 0x80000000 };

    unsigned int StreamFlag() const { return flags & Stream; }
    unsigned int Format() const { return flags & ~Stream; }

    void InitTestWave(unsigned int samples)
    {
        bitsPerSample = 16;
        fileOffset = 0;
        blockAlign = 2;
        dataSize = 32;
        flags = PCM;
        nameOffset = 0;
        channels = 1;
        sampleCount = 16;
        sampleRate = 22050;
        samplesPerBlock = samples;
        kind = SoundKind::WaveHeader;
    }
};

struct ListenerCommand : ZDllSound::Command
{
    float matrix[9];
    float pos[3];
    float velocity[3];
};

struct FilterCommand : ZDllSound::Command
{
    unsigned int unknown_0008;
};

struct ExitCommand : FilterCommand
{
    float adjustment;
    float unknown_0010;
};

struct EnvironmentCommand : FilterCommand
{
    SoundEnvironment environment;
};

struct ChainCommand : ZDllSound::Command
{
    int newChain;
    unsigned int previousChain;
};

struct SynthChain
{
    int newChain;
    unsigned int previousChain;
    int count;
    int unknown_000c;
    struct Filter
    {
        ZDllSound::Command* command;
        int type;
    } filters[32];
};

class CSynth
{
public:
    typedef ZDllSound::Command Command;
    typedef ZDllSound::SoundCommand SoundCommand;
    CSynth();
    virtual void CreateBuffers();
    virtual void Slot04();
    virtual CSynthVoice* SelectBuffer(unsigned int priority, SynthWave*, bool);
    virtual bool OpenDevice() = 0;
    virtual void Reset();
    virtual void Slot14();
    virtual void BeginCommands();
    virtual bool SendCommands();
    virtual bool CommandsReady();
    virtual void SignalCommands();
    virtual void UpdateBuffers();
    virtual void WriteCommands();
    virtual void Slot30();
    virtual bool FramePending() { return true; }
    virtual void CompleteFrame() {}
    virtual CSynthVoice* CreateBuffer() = 0;
    virtual unsigned int WaveLength(SynthWave*);
    virtual SynthWave* GetWave(unsigned int offset);
    virtual ~CSynth();
    virtual bool Initialize();
    virtual void Clear();
    virtual void Close();
    virtual bool CreateStreamManager() = 0;
    virtual void LoadHeaders(int, const char*) = 0;
    virtual void LoadWaves(int, const char*) = 0;
    virtual void Restore(int, char*);
    virtual void RunFrame();
    virtual void Update();
    virtual bool Slot70(CSynthVoice*) { return true; }
    virtual CSynthVoice* DuplicateBuffer(CSynthVoice*) { return 0; }
    virtual void FormatChains() = 0;
    virtual void ApplyChain(SynthChain*, int) = 0;
    virtual void Slot80() = 0;
    virtual void ApplyList(unsigned int*, int) = 0;
    virtual void Apply(unsigned int) = 0;
    char* GetWaveName(SynthWave*);
    void AppendReply(int type, const SREF& ref);

    int m_unknown_0004;
    unsigned int m_unknown_0008[3];
    SREF m_stopped[4096];
    SREF m_finished[4096];
    int m_stoppedCount;
    int m_finishedCount;
    bool m_running;
    Command* m_frameBuffer;
    Command* m_command;
    int m_playing;
    int m_maxPlaying;
    char* m_name;
    char* m_headers;
    int m_headerSize;
    unsigned int m_unknown_8039;
    CSynthVoice** m_buffers;
    unsigned int m_unknown_8041[2];
    CSynthListener* m_listener;
    int m_unknown_804d;
    int m_unknown_8051;
    int m_unknown_8055;
    int m_unknown_8059;
    int m_numBuffers;
    CSynthStreamManager* m_streams;
    int m_chainCount;
    SynthChain m_chains[32];
};

class ZSynthWintel : public CSynth
{
public:
    ZSynthWintel();
    virtual ~ZSynthWintel();
    void ExpandEnvironment(EAXLISTENERPROPERTIES* output, const SoundEnvironment* input);
    void CompactEnvironment(SoundEnvironment* output, const EAXLISTENERPROPERTIES* input);
    virtual bool CommandsReady();
    virtual void SignalCommands();
    virtual bool FramePending();
    virtual void CompleteFrame();
    virtual bool Initialize();
    virtual void Clear();
    virtual void Close();
    virtual bool CreateStreamManager();
    virtual void LoadHeaders(int, const char*);
    virtual void LoadWaves(int, const char*);
    virtual void RunFrame();
    virtual void Update();
    virtual void FormatChains();
    virtual void ApplyChain(SynthChain*, int);
    virtual void Slot80();
    virtual void ApplyList(unsigned int*, int);
    virtual void Apply(unsigned int);
    virtual bool CreateListener() { return true; }
    virtual HWND__* GetWindow();
    virtual char* GetWaveBytes(unsigned int offset);
    virtual void RefreshBuffers();
    virtual int SetNumBuffers(int count);
    virtual bool SetUseEAX(bool enable);
    virtual CWindowsSoundModule::Device* GetDevice() { return 0; }
    virtual bool Probe() { return false; }

    char* m_waveData;
    bool m_refreshBuffers;
    int m_streamCount;
    bool m_unknown_a272;
    bool m_useEAX;
};

class COpenALSynth : public ZSynthWintel
{
public:
    COpenALSynth();
    virtual ~COpenALSynth();
    virtual bool OpenDevice();
    virtual CSynthVoice* CreateBuffer();
    virtual void Close();
    virtual CSynthVoice* DuplicateBuffer(CSynthVoice*);
    virtual void FormatChains();
    virtual bool CreateListener();
    virtual CWindowsSoundModule::Device* GetDevice();
    virtual bool Probe();
    virtual void CloseDevice();
    bool SupportsEAX();
    virtual int SlotB0(unsigned int);
    virtual int SlotB4(unsigned int) { return 1; }
    virtual int SlotB8(unsigned int);
    virtual void SlotBC();
    virtual bool GetUseEAX();
    virtual void EnableHardware(bool);
    virtual void EnableEAX(bool);
    unsigned char m_unknown_a274[4];
    bool m_useEAX;
    bool m_hardware;
};

class CDieselPowerEngine;
class CDieselPowerSynth : public ZSynthWintel
{
public:
    CDieselPowerSynth();
    virtual ~CDieselPowerSynth();
    virtual bool OpenDevice();
    virtual CSynthVoice* CreateBuffer();
    virtual void Close();
    virtual bool CreateListener();
    virtual CWindowsSoundModule::Device* GetDevice();
    virtual bool Probe();
    virtual void CloseDevice();
    CDieselPowerEngine* m_engine;
};

struct IDirectSound8;
struct IDirectSoundBuffer;
class _ZSoundBufferDS;
class ZSynthDS : public ZSynthWintel
{
public:
    ZSynthDS();
    virtual ~ZSynthDS();
    virtual bool OpenDevice();
    virtual CSynthVoice* CreateBuffer();
    virtual void Close();
    virtual void RunFrame();
    virtual void Update();
    virtual CSynthVoice* DuplicateBuffer(CSynthVoice*);
    virtual void FormatChains();
    virtual bool CreateListener();
    virtual CWindowsSoundModule::Device* GetDevice();
    virtual bool Probe();
    _ZSoundBufferDS* CreateTestBuffer();
    virtual bool CreatePrimaryBuffer();
    virtual void CloseDevice();
    virtual int SlotB4(unsigned int);
    virtual int SlotB8(unsigned int) { return 1; }
    virtual int SlotBC(unsigned int);
    virtual void GetCaps();
    virtual IDirectSound8* GetDirectSound();
    virtual bool GetUseEAX();
    virtual void EnableHardware(bool);
    virtual void EnableEAX(bool);
    IDirectSound8* m_device;
    IDirectSoundBuffer* m_primaryBuffer;
    bool m_hardware;
    unsigned char m_unknown_a27d[0xa2dd - 0xa27d];
};
#pragma pack(pop)

#endif

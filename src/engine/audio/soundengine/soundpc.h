#ifndef REH2_SOUND_ENGINE_SOUND_PC_H
#define REH2_SOUND_ENGINE_SOUND_PC_H

#include "engine/audio/soundengine/sound.h"

// Provisional Windows platform subclass and device records.
class ZSynthWintel;
class CWindowsSoundModule : public ZDllSound
{
public:
    CWindowsSoundModule();
    virtual ~CWindowsSoundModule();
    virtual bool CleanupBeforeCloseDown();
    virtual void End();
    virtual void AllocSequenceStart();
    virtual void Initialize();
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual bool RenderFrame();
    virtual char* TEMPCALCSOUNDGRAPH(unsigned int*);
    virtual bool SendCmdFrameBuffer();
    virtual void BuildFrame(LINKSORTREFTAB&, REFTAB32&, REFTAB32&);
    virtual void AddFilterChainCommands();
    virtual void AddSourceCommand(ZSoundObject*, SStartSoundBase*);
    virtual void AddListenerCommands();
    virtual void FreeSynth();
    virtual Command* GetSynthCmdArray();
    virtual bool SynthModuleReady();
    virtual void ResetSynthReady();
    virtual void SignalSoundEngineReady();
    virtual bool FrameReady();
    virtual bool InstallSynthesizer();
    virtual void CalculateSoundGraph();
    virtual char* GetSoundGraph(unsigned int*);
    virtual char* GetRemapTable(unsigned int*);

#pragma pack(push, 1)
    struct Device
    {
        int id;
        char name[64];
        char description[128];
        int maxBuffers;
        bool supportsEAX;
    };

    struct DirectSoundDevice : Device
    {
        bool hardware;
        bool enableEAX;
    };

    struct DieselPowerDevice : Device
    {
        enum
        {
            FlushStart = 1,
            FlushEngine = 2,
            FlushParameters = 4,
            FlushListener = 8,
            FlushDefault = FlushStart | FlushEngine,
            FlushAllButListener = FlushDefault | FlushParameters,
            FlushAll = FlushAllButListener | FlushListener
        };

        int flush;
    };

#pragma pack(pop)

    virtual int GetDeviceCount();
    virtual Device* GetDevice(int);
    virtual Device* GetDevice(const char*);
    virtual int GetDeviceId(const char*);
    virtual void ListDevices();
    virtual void* GetSynth();
    virtual void ReinstallSynth();

    void AddDevice(ZSynthWintel* synth);

    unsigned int m_unknown_4b60;
    Device* m_devices[3];
    int m_deviceCount;
    CConsoleCommandVar* m_envCommand;
    CConsoleCommandVar* m_midiCommand;
    float m_env;
    float m_midi;
    int m_streamCount;
    void* m_thread;
    ZSynthWintel* m_synth;
};

#endif

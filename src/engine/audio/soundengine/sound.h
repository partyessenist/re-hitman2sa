#ifndef REH2_SOUND_ENGINE_SOUND_H
#define REH2_SOUND_ENGINE_SOUND_H

#include "engine/ref.h"
#include "engine/audio/audio.h"
#include "engine/audio/soundstate.h"
#include "engine/timetype.h"
#include "soundobjectmanager.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zstring.h"
#include "engine/geomsbase/zsndobj.h"

class CEVENTCONTROLLER;
class ZROOM;
class ZRender;
class ZCAMERA;
class CConsoleCommandVar;
struct SWave;
struct SStartSoundBase;
struct SSoundSet;

#pragma pack(push, 1)
// Partial Windows sound module. PS2 sound.h identifies the reference accessors.
class ZDllSound : public ZSoundDllBase
{
public:
    // Provisional names for the shared command header and reference payload.
    struct Command
    {
        enum
        {
            Source2D = 1,
            Source3D = 2,
            StopSource = 4,
            FreeBuffers = 5,
            UpdateListener = 0x20,
            BeginChains = 0x30,
            EndChains = 0x31,
            RemoveChains = 0x32,
            EndChain = 0x40,
            BeginChain = 0x41,
            ExitFilter = 0x42,
            GateAngleFilter = 0x44,
            Reverb = 0x70,
            DefaultReverb = 0x71,
            PushScene = 0x80,
            PopScene = 0x81,
            InstallWaves = 0x100,
            InstallWaveHeaders = 0x101,
            InstallStreamWaves = 0x102,
            Shutdown = 0x1000,
            AdjustDuration = 0x1001,
            Finished = 0x1002,
            End = 0x10000
        };
        int type;
        int size;

        Command* Next() { return reinterpret_cast<Command*>(reinterpret_cast<char*>(this) + size); }
    };

    struct WaveCommand : Command
    {
        int index;
        char path[128];
    };

    struct SoundCommand : Command
    {
        SREF ref;
    };

    ZDllSound();
    virtual ~ZDllSound();
    virtual void InsertStart();
    virtual void InsertEnd();
    virtual void CrashFree();
    virtual void PrintStatus();
    virtual void PushScene(const char*);
    virtual void PopScene();
    virtual void AllocSequenceStart();
    virtual void AllocSequenceEnd();
    virtual void Init();
    virtual void End();
    virtual void Initialize();
    virtual bool InstallWaves(int, char*);
    virtual bool InstallStreamWaves(int, char*);
    virtual bool InstallWaveHeaders(int, char*);
    virtual char* TEMPCALCSOUNDGRAPH(unsigned int*);
    virtual void MuteAllWaves(float);
    virtual void InitSoundPack();
    virtual void InitSoundPackPS2();
    virtual void InitSoundPackXBox();
    virtual void SetGroupVolume(int, int, int);
    virtual SSoundBase* GetSound(unsigned int);
    virtual ZSoundObject* AllocateObject();
    virtual bool AddNewPlayBuffer(ZSoundObject*);
    virtual bool AddNewPlayBuffer(SREF);
    virtual void RemovePlayBuffer(SREF);
    virtual SoundDefinition* GetSoundObject(int);
    virtual int GetMapping(unsigned int, unsigned int);
    virtual int FindMaterial(const char*);
    virtual int FindInSoundSet(int, const char*);
    virtual int FindSoundSet(const char*);
    virtual int FindSound(const char*);
    virtual int FindWave(const char*);
    virtual bool IsWave(int);
    virtual void AdjustExit(unsigned int, float);
    virtual void ActorRegister(ZGEOM*);
    virtual void ActorRemove(ZGEOM*);
    virtual void InstallSoundGraph(char*, int);
    virtual void InitializeSoundGraph();
    virtual void SetMasterVolume(int);
    virtual void DispatchSoundEvents();
    virtual bool AddEvent(ZGROUP*, float*, int, unsigned int, REF, unsigned int);
    virtual float GetGroupVolume(int);
    virtual bool Load(ZLoadGame*);
    virtual bool Save(ZSaveGame*);
    virtual bool InstallSounds(char*);
    virtual void SetListener(unsigned int);
    virtual ZGEOM* GetListener();
    virtual void DeleteSnd(SREF);
    virtual void DeleteSoundPtr(ZSoundObject*);
    virtual SREF AddSound3d(ZGEOM*, int, float*, float*);
    virtual SREF AddSound2d(int);
    virtual unsigned int AddToRefChain(unsigned int, REF);
    virtual void FreeRefChain(unsigned int);
    virtual void NotifyStopped(unsigned int, SSndMsg*);
    virtual ZSoundObject* SRefToPtr(SREF);
    virtual SREF SPtrToRef(ZSoundObject*);
    virtual ZSoundGraph* GetGraph();
    virtual void SetDefaultEnv(unsigned int);
    virtual void SetTemporaryEnv(unsigned int);
    virtual void Pause(bool);
    virtual bool IsPaused() const;
    virtual void DeleteSounds(int);
    virtual void Draw(ZRender*, ZCAMERA*); // Provisional Windows slot 0x120.
    virtual bool SetEnvironment();
    virtual void StopBuffers();
    virtual void DispInfo(REFTAB32&);
    virtual void DisplaySounds(REFTAB32&);
    // VC6 allocates these adjacent overloads in reverse order.
    virtual int CalcVolume(float);
    virtual int CalcVolume(float, float, float);
    virtual void SendSynthCmd(int);
    virtual bool SendCmdFrameBuffer();
    virtual void GetDeletedSounds(REFTAB32&, REFTAB32&);
    virtual void DeleteStoppedSounds(REFTAB32&);
    virtual void CalcPrioTab(REFTAB32&, LINKSORTREFTAB&);
    virtual void GetAudiable(REFTAB32&, REFTAB32&, REFTAB32&, REFTAB32&);
    virtual void BuildFrame(LINKSORTREFTAB&, REFTAB32&, REFTAB32&);
    virtual void AddFilterChainCommands();
    virtual void AddSourceCommands(LINKSORTREFTAB&);
    virtual void AddSourceCommand(ZSoundObject*, SStartSoundBase*) = 0;
    virtual void AddListenerCommands() = 0;
    virtual void FreeSynth() = 0;
    virtual Command* GetSynthCmdArray();
    virtual void ProcessSynthCmdArray();
    virtual bool ProcessSynthCmd(const char*);
    virtual bool SynthModuleReady() = 0;
    virtual void ResetSynthReady();
    virtual void SignalSoundEngineReady();
    virtual bool FrameReady();
    virtual SSoundBase* FindObject(unsigned int, unsigned int, const char*);
    virtual int FindObjectIdx(unsigned int, unsigned int, const char*);
    virtual void DumpObjectGroup(unsigned int, unsigned int, const char*);
    virtual void ResetSynth();
    virtual bool RenderFrame();
    virtual bool RenderFrame(REFTAB32&);
    virtual int GetRandomFromSoundSet(SSoundSet*);
    virtual int GetIdxFromSoundSet_Rec(SSoundSet*, const char*, unsigned int);
    virtual SSoundBase* FindSoundObject(const char*);
    virtual SSoundBase* FindRoom(const char*);
    virtual SSoundBase* FindMapping(const char*);
    virtual SSoundBase* GetObjFromSoundSet(SSoundSet*, const char*);
    virtual int GetIdxFromSoundSet(SSoundSet*, const char*);
    virtual SWave* GetWave(SSoundBase*);
    virtual float GetWaveDuration(int);
    virtual float GetWaveDuration(SWave*);

    virtual float GetPitchChange(int);
    virtual const char* GetName(int);
    virtual const char* GetName(SSoundBase*);
    virtual void DumpObject(unsigned int);
    virtual void DumpObject(SSoundBase*);
    virtual void DumpAll();
    virtual bool InstallSynthesizer() = 0;
    virtual void CalculateSoundGraph();
    virtual char* GetSoundGraph(unsigned int*);
    virtual char* GetRemapTable(unsigned int*);
    virtual void Reset();
    virtual int SetMasterPan(int);
    virtual void UpdateBufferVolumes();
    virtual float CalcDelayTime(float);
    virtual ZROOM* ParentRoom(ZGEOM*);
    virtual ZROOM* GetCurrentRoom(ZGEOM*);
    virtual void InitFrame();

    virtual bool EditStopSound(char*);
    virtual bool EditPlaySound(char*);
    virtual void EditSoundChangeName(char*, char*);
    virtual void EditSoundSetVolume(char*, float);
    virtual void EditSoundSetLoop(char*, int);
    virtual bool EditSoundSetWave(char*, char*);
    virtual bool EditUpdateBuffers(char*, char*);

    bool CanPlayInRoom(ZSoundObject*, ZGEOM*);
    void AdvanceCommand()
    {
        m_command = reinterpret_cast<Command*>(reinterpret_cast<char*>(m_command) + m_command->size);
    }

    void AppendStops(REFTAB*);
    void AppendWaveCommand(int type, int index, MYSTR& path);
    Command* GetCmdFrameBuffer();

    int FindIndexInGroup(int group, const char* name);
    SSoundBase* FindInGroup(int group, const char* name);
    int LookupSoundSet(SSoundSet*, const char*, unsigned int);
    unsigned int GetSoundIdx(unsigned int);

    float m_listenerMatrix[9];
    float m_listenerPos[3];
    unsigned char m_envMorphEnabled;
    ZSoundObjectManager m_objects;
    ZRefAlloc m_chains;
    unsigned short m_stoppedCommand;
    bool m_paused;
    float m_listenerPosition[3];
    TIMETYPE m_pauseTime;
    bool m_synthEnabled;
    CConsoleCommandVar* m_displayCommand;
    float m_dispInfo;
    bool m_groupVolumeChanged;
    int m_groupCount;
    struct Group
    {
        float volume;
        bool positiveVolume;
    } m_groups[SoundGroup::Count]; // Only the four explicitly initialized volumes are named.
    unsigned char m_unknown_488f[0x48a7 - 0x488f];
    Command* m_frameBuffer;
    Command* m_command;
    unsigned int m_listener;
    float m_masterVolume;
    unsigned int m_unknown_48b7;
    MYSTR m_sceneName;
    unsigned int m_unknown_493b;
    unsigned int m_unknown_493f;
    unsigned int m_unknown_4943;
    bool m_displayed;
    REFTAB32 m_unknown_4948;
    unsigned int m_defaultEnv;
    unsigned int m_temporaryEnv;
    CEVENTCONTROLLER* m_events;
    ZSoundGraph* m_graph;
    char* m_sounds;
    REFTAB32 m_removed;
    REFTAB32 m_playing;
};
#pragma pack(pop)

inline ZDllSound::Command* ZDllSound::GetSynthCmdArray()
{
    return 0;
}

inline void ZDllSound::ResetSynthReady()
{
}

inline void ZDllSound::SignalSoundEngineReady()
{
}

inline bool ZDllSound::FrameReady()
{
    return true;
}

inline ZSoundObject* ZDllSound::SRefToPtr(SREF ref)
{
    return m_objects.ConvRefToPtr(ref);
}

inline SREF ZDllSound::SPtrToRef(ZSoundObject* sound)
{
    if (!sound)
        return 0;
    return sound->m_ref;
}

inline void ZDllSound::ResetSynth()
{
}

inline void ZDllSound::InitSoundPack()
{
}

inline void ZDllSound::InitSoundPackPS2()
{
}

inline void ZDllSound::InitSoundPackXBox()
{
}

inline char* ZDllSound::TEMPCALCSOUNDGRAPH(unsigned int*)
{
    return 0;
}

inline void ZDllSound::MuteAllWaves(float)
{
}

inline ZSoundGraph* ZDllSound::GetGraph()
{
    return m_graph;
}

inline bool ZDllSound::IsPaused() const
{
    return m_paused;
}

inline bool ZDllSound::EditStopSound(char*)
{
    return false;
}

inline bool ZDllSound::EditPlaySound(char*)
{
    return false;
}

inline void ZDllSound::EditSoundChangeName(char*, char*)
{
}

inline void ZDllSound::EditSoundSetVolume(char*, float)
{
}

inline void ZDllSound::EditSoundSetLoop(char*, int)
{
}

inline bool ZDllSound::EditSoundSetWave(char*, char*)
{
    return false;
}

inline bool ZDllSound::EditUpdateBuffers(char*, char*)
{
    return false;
}

inline void ZDllSound::DeleteSnd(SREF ref)
{
    m_objects.FreeObject(ref);
}

inline void ZDllSound::DeleteSoundPtr(ZSoundObject* sound)
{
    if (sound)
        DeleteSnd(sound->m_ref);
}

#endif

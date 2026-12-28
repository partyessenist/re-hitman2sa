#ifndef REH2_AUDIO_H
#define REH2_AUDIO_H

#include "engine/ref.h"
#include "engine/zstdlib/dllbase.h"

// Provisional group and curve names from CConfiguration and ZDllSound.
namespace SoundGroup
{
    enum { Effects = 0, Music = 1, Speech = 2, IntroMusic = 3, Count = 4 };
    enum { Linear = 0, Exponential = 1, Table = 2 };
}

struct SoundDefinition;
class ZSoundObject;
class ZSoundGraph;
class ZLoadGame;
class ZSaveGame;
struct SSoundBase;
struct SSndMsg;
class ZGEOM;
class ZGROUP;
class ZRender;
class ZCAMERA;

// The sound engine and the sound extension event share this folded body.
inline float SoundPitchChange(int pitch)
{
    if (pitch < 0)
        return 1.0f / (1.0f + (-(float)pitch / 1200.0f));
    if (pitch > 0)
        return 1.0f + (float)pitch / 1200.0f;
    return 1.0f;
}

// PS2 ZDllSound supplies names and argument types. Return types and the
// uncalled neighbors of the Windows sound slots are provisional.

class ZSoundDllBase : public ZDllBase
{
public:
    virtual ~ZSoundDllBase();
    virtual void Initialize() = 0;
    virtual SSoundBase* GetSound(unsigned int) = 0;
    virtual ZSoundObject* AllocateObject() = 0;
    virtual bool AddNewPlayBuffer(ZSoundObject*) = 0;
    virtual bool AddNewPlayBuffer(SREF ref) = 0;
    virtual void RemovePlayBuffer(SREF ref) = 0;
    virtual SoundDefinition* GetSoundObject(int wave) = 0;
    virtual int GetMapping(unsigned int, unsigned int) = 0;
    virtual int FindMaterial(const char* name) = 0;
    virtual int FindInSoundSet(int set, const char* name) = 0;
    virtual int FindSoundSet(const char* name) = 0;
    virtual int FindSound(const char* name) = 0;
    virtual int FindWave(const char* name) = 0;
    virtual bool IsWave(int wave) = 0;
    virtual float GetWaveDuration(int wave) = 0;
    virtual const char* GetName(int wave) = 0;
    virtual void AdjustExit(unsigned int, float) = 0;
    virtual void ActorRegister(ZGEOM* actor) = 0;
    virtual void ActorRemove(ZGEOM* actor) = 0;
    virtual bool Load(ZLoadGame*) = 0;
    virtual bool Save(ZSaveGame*) = 0;
    virtual void InstallSoundGraph(char* data, int size) = 0;
    virtual void InitializeSoundGraph() = 0;
    virtual bool InstallWaves(int, char*) = 0;
    virtual bool InstallSounds(char*) = 0;
    virtual bool InstallStreamWaves(int, char*) = 0;
    virtual bool InstallWaveHeaders(int, char*) = 0;
    virtual void InitFrame() = 0;
    virtual bool RenderFrame() = 0;
    virtual void DispatchSoundEvents() = 0;
    virtual char* TEMPCALCSOUNDGRAPH(unsigned int*) = 0;
    virtual char* GetSoundPack();
    virtual void SetListener(unsigned int) {}
    virtual ZGEOM* GetListener() = 0;
    virtual ZSoundGraph* GetGraph() = 0;
    virtual void SetDefaultEnv(unsigned int) {}
    virtual void SetTemporaryEnv(unsigned int) {}
    virtual void MuteAllWaves(float) = 0;
    virtual bool AddEvent(ZGROUP*, float*, int, unsigned int, REF, unsigned int) = 0;
    virtual void InitSoundPack() = 0;
    virtual void InitSoundPackPS2() = 0;
    virtual void InitSoundPackXBox() = 0;
    virtual void SetMasterVolume(int) = 0;
    virtual void SetGroupVolume(int group, int volume, int mode) = 0;
    virtual float GetGroupVolume(int group) = 0;
    virtual void DeleteSnd(SREF ref) = 0;
    virtual void DeleteSoundPtr(ZSoundObject*) = 0;
    virtual SREF AddSound3d(ZGEOM*, int, float*, float*) = 0;
    virtual SREF AddSound2d(int wave) = 0;
    virtual ZSoundObject* SRefToPtr(SREF ref) = 0;
    virtual SREF SPtrToRef(ZSoundObject* sound) = 0;
    virtual unsigned int AddToRefChain(unsigned int chain, REF ref) = 0;
    virtual void FreeRefChain(unsigned int chain) = 0;
    virtual void NotifyStopped(unsigned int chain, SSndMsg* message) = 0;

    virtual void Pause(bool pause) = 0;
    virtual bool IsPaused() const = 0;
    virtual void DeleteSounds(int group) = 0;
    virtual void Draw(ZRender*, ZCAMERA*) = 0;

    bool m_shuttingDown;
};

inline char* ZSoundDllBase::GetSoundPack()
{
    return 0;
}

#endif

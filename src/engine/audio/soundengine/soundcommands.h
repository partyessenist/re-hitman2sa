#ifndef REH2_SOUND_ENGINE_SOUND_COMMANDS_H
#define REH2_SOUND_ENGINE_SOUND_COMMANDS_H

#include "engine/audio/soundengine/soundpc.h"

// The buffer names come from SLUS soundps2.cpp. Windows has twice its
// reply capacity. Both directions use an eight-byte header and variable
// payloads. The Windows element declarations and units remain inferred.
enum { SoundFrameBytes = 0x4000, SynthCommandBytes = 0x2000 };
extern ZDllSound::Command g_CmdFrameBuffer[SoundFrameBytes / sizeof(ZDllSound::Command)];
extern ZDllSound::Command g_SynthCmdArray[SynthCommandBytes / sizeof(ZDllSound::Command)];

extern void* g_hSynthReady;
extern void* g_hCommandsReady;
extern void* g_hFrameReady;
extern int g_disableSound;

extern CWindowsSoundModule::Device g_openALDevice;
extern CWindowsSoundModule::DieselPowerDevice g_dieselPowerDevice;
extern CWindowsSoundModule::DirectSoundDevice g_directSoundDevice;

#endif

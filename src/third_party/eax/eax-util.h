#ifndef REH2_EAX_UTIL_H
#define REH2_EAX_UTIL_H

// Reconstructed EAX 3 listener interface. Field spellings follow the
// engine's compact SoundEnvironment record for the shared conversions.
typedef struct _EAXVECTOR
{
    float x, y, z;
} EAXVECTOR;

typedef struct _EAXLISTENERPROPERTIES
{
    unsigned int environment;
    float environmentSize;
    float diffusion;
    int room;
    int roomHF;
    int roomLF;
    float decayTime;
    float decayHFRatio;
    float decayLFRatio;
    int reflections;
    float reflectionsDelay;
    EAXVECTOR reflectionsPan;
    int reverb;
    float reverbDelay;
    EAXVECTOR reverbPan;
    float echoTime;
    float echoDepth;
    float modulationTime;
    float modulationDepth;
    float airAbsorptionHF;
    float hfReference;
    float lfReference;
    float roomRolloff;
    unsigned int flags;
} EAXLISTENERPROPERTIES;

void __fastcall Clamp(EAXVECTOR* v);
bool __fastcall CheckEAX3LP(EAXLISTENERPROPERTIES* env);
bool __fastcall EAX3ListenerInterpolate(EAXLISTENERPROPERTIES* first, EAXLISTENERPROPERTIES* second,
                                         float blend, EAXLISTENERPROPERTIES* output, bool validate);

#endif

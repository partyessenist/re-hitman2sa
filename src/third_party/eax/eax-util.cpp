#include <math.h>
#include "third_party/eax/eax-util.h"

bool __fastcall EAX3ListenerInterpolate(EAXLISTENERPROPERTIES* first, EAXLISTENERPROPERTIES* second,
                                         float blend, EAXLISTENERPROPERTIES* output, bool validate)
{
    EAXVECTOR a, b;
    if (validate)
    {
        if (!CheckEAX3LP(first))
            return false;
        if (!CheckEAX3LP(second))
            return false;
    }
    if (blend >= 1.0f)
    {
        *output = *second;
        return true;
    }
    if (blend <= 0.0f)
    {
        *output = *first;
        return true;
    }

    float inverse = 1.0f - blend;
    output->environment = 26;
    // Several products have separate temporaries to preserve the x87 operand order.
    if (first->environmentSize == second->environmentSize)
        output->environmentSize = first->environmentSize;
    else
    {
        double left = log(first->environmentSize) * inverse;
        output->environmentSize = (float)exp(left + log(second->environmentSize) * blend);
    }
    if (first->diffusion == second->diffusion)
        output->diffusion = first->diffusion;
    else
        output->diffusion = first->diffusion * inverse + second->diffusion * blend;
    if (first->room == second->room)
        output->room = first->room;
    else
        output->room = (int)(first->room * inverse + second->room * blend);
    if (first->roomHF == second->roomHF)
        output->roomHF = first->roomHF;
    else
        output->roomHF = (int)(first->roomHF * inverse + second->roomHF * blend);
    if (first->roomLF == second->roomLF)
        output->roomLF = first->roomLF;
    else
        output->roomLF = (int)(first->roomLF * inverse + second->roomLF * blend);
    if (first->decayTime == second->decayTime)
        output->decayTime = first->decayTime;
    else
        output->decayTime = (float)exp(log(first->decayTime) * inverse + log(second->decayTime) * blend);
    if (first->decayHFRatio == second->decayHFRatio)
        output->decayHFRatio = first->decayHFRatio;
    else
        output->decayHFRatio = (float)exp(log(first->decayHFRatio) * inverse + log(second->decayHFRatio) * blend);
    if (first->decayLFRatio == second->decayLFRatio)
        output->decayLFRatio = first->decayLFRatio;
    else
        output->decayLFRatio = (float)exp(log(first->decayLFRatio) * inverse + log(second->decayLFRatio) * blend);
    if (first->reflections == second->reflections)
        output->reflections = first->reflections;
    else
        output->reflections = (int)(first->reflections * inverse + second->reflections * blend);
    if (first->reflectionsDelay == second->reflectionsDelay)
        output->reflectionsDelay = first->reflectionsDelay;
    else
    {
        double left = log(first->reflectionsDelay + 0.0001) * inverse;
        output->reflectionsDelay = (float)exp(left + log(second->reflectionsDelay + 0.0001) * blend);
    }

    {
        a = first->reflectionsPan;
        b = second->reflectionsPan;
        Clamp(&a);
        Clamp(&b);
        if (first->reflectionsPan.x == second->reflectionsPan.x)
            output->reflectionsPan.x = first->reflectionsPan.x;
        else
            output->reflectionsPan.x = (a.x - b.x) * inverse + b.x;
        if (first->reflectionsPan.y == second->reflectionsPan.y)
            output->reflectionsPan.y = first->reflectionsPan.y;
        else
            output->reflectionsPan.y = (a.y - b.y) * inverse + b.y;
        if (first->reflectionsPan.z == second->reflectionsPan.z)
            output->reflectionsPan.z = first->reflectionsPan.z;
        else
            output->reflectionsPan.z = (a.z - b.z) * inverse + b.z;
    }
    if (first->reverb == second->reverb)
        output->reverb = first->reverb;
    else
        output->reverb = (int)(first->reverb * inverse + second->reverb * blend);
    if (first->reverbDelay == second->reverbDelay)
        output->reverbDelay = first->reverbDelay;
    else
        output->reverbDelay = (float)exp(log(first->reverbDelay + 0.0001) * inverse + log(second->reverbDelay + 0.0001) * blend);

    {
        a = first->reverbPan;
        b = second->reverbPan;
        Clamp(&a);
        Clamp(&b);
        if (first->reverbPan.x == second->reverbPan.x)
            output->reverbPan.x = first->reverbPan.x;
        else
            output->reverbPan.x = (a.x - b.x) * inverse + b.x;
        if (first->reverbPan.y == second->reverbPan.y)
            output->reverbPan.y = first->reverbPan.y;
        else
            output->reverbPan.y = (a.y - b.y) * inverse + b.y;
        if (first->reverbPan.z == second->reverbPan.z)
            output->reverbPan.z = first->reverbPan.z;
        else
            output->reverbPan.z = (a.z - b.z) * inverse + b.z;
    }
    if (first->echoTime == second->echoTime)
        output->echoTime = first->echoTime;
    else
    {
        double left = log(first->echoTime) * inverse;
        double right = log(second->echoTime) * blend;
        output->echoTime = (float)exp(left + right);
    }
    if (first->echoDepth == second->echoDepth)
        output->echoDepth = first->echoDepth;
    else
        output->echoDepth = first->echoDepth * inverse + second->echoDepth * blend;
    if (first->modulationTime == second->modulationTime)
        output->modulationTime = first->modulationTime;
    else
    {
        double left = log(first->modulationTime) * inverse;
        output->modulationTime = (float)exp(left + log(second->modulationTime) * blend);
    }
    if (first->modulationDepth == second->modulationDepth)
        output->modulationDepth = first->modulationDepth;
    else
    {
        float left = first->modulationDepth * inverse;
        output->modulationDepth = left + second->modulationDepth * blend;
    }
    if (first->airAbsorptionHF == second->airAbsorptionHF)
        output->airAbsorptionHF = first->airAbsorptionHF;
    else
    {
        float left = first->airAbsorptionHF * inverse;
        float right = second->airAbsorptionHF * blend;
        output->airAbsorptionHF = left + right;
    }
    if (first->hfReference == second->hfReference)
        output->hfReference = first->hfReference;
    else
        output->hfReference = (float)exp(log(first->hfReference) * inverse + log(second->hfReference) * blend);
    if (first->lfReference == second->lfReference)
        output->lfReference = first->lfReference;
    else
    {
        double left = log(first->lfReference) * inverse;
        output->lfReference = (float)exp(left + log(second->lfReference) * blend);
    }
    if (first->roomRolloff == second->roomRolloff)
        output->roomRolloff = first->roomRolloff;
    else
    {
        float left = first->roomRolloff * inverse;
        output->roomRolloff = left + second->roomRolloff * blend;
    }

    // The delay offset in the logarithms is retained. Only the upper bounds are applied.
    output->flags = first->flags & second->flags;
    if (output->reflectionsDelay > 0.3f)
        output->reflectionsDelay = 0.3f;
    if (output->reverbDelay > 0.1f)
        output->reverbDelay = 0.1f;
    return true;
}

bool __fastcall CheckEAX3LP(EAXLISTENERPROPERTIES* env)
{
    if (env->room < -10000 || env->room > 0)
        return false;
    if (env->roomHF < -10000 || env->roomHF > 0)
        return false;
    if (env->roomLF < -10000 || env->roomLF > 0)
        return false;
    if (env->environment > 26)
        return false;
    if (env->environmentSize < 1.0f || env->environmentSize > 100.0f)
        return false;
    if (env->diffusion < 0.0f || env->diffusion > 1.0f)
        return false;
    if (env->decayTime < 0.1f || env->decayTime > 20.0f)
        return false;
    if (env->decayHFRatio < 0.1f || env->decayHFRatio > 2.0f)
        return false;
    if (env->decayLFRatio < 0.1f || env->decayLFRatio > 2.0f)
        return false;
    if (env->reflections < -10000 || env->reflections > 1000)
        return false;
    if (env->reflectionsDelay < 0.0f || env->reflectionsDelay > 0.3f)
        return false;
    if (env->reverb < -10000 || env->reverb > 2000)
        return false;
    if (env->reverbDelay < 0.0f || env->reverbDelay > 0.1f)
        return false;
    if (env->echoTime < 0.075f || env->echoTime > 0.25f)
        return false;
    if (env->echoDepth < 0.0f || env->echoDepth > 1.0f)
        return false;
    if (env->modulationTime < 0.04f || env->modulationTime > 4.0f)
        return false;
    if (env->modulationDepth < 0.0f || env->modulationDepth > 1.0f)
        return false;
    if (env->airAbsorptionHF < -100.0f || env->airAbsorptionHF > 0.0f)
        return false;
    if (env->hfReference < 1000.0f || env->hfReference > 20000.0f)
        return false;
    if (env->lfReference < 20.0f || env->lfReference > 1000.0f)
        return false;
    if (env->roomRolloff < 0.0f || env->roomRolloff > 10.0f)
        return false;
    return (env->flags & ~0xffU) ? false : true;
}

void __fastcall Clamp(EAXVECTOR* v)
{
    float z = v->z;
    float y = v->y;
    float x = v->x;
    float length = sqrt(x * x + y * y + z * z);
    if (length <= 1.0f)
        return;
    float scale = 1.0f / length;
    v->x *= scale;
    v->y *= scale;
    v->z *= scale;
}

// EAX 3 listener environments, in EAX-UTIL table order.
const char* EAX30_SCENARIO_NAMES[] = {
    "Castle", "Factory", "IcePalace", "SpaceStation", "WoodenShip", "Sports", "Prefab",
    "Domes and Pipes", "Outdoors", "Mood", "Driving", "City", "Miscellaneous", "Original"
};

const char* EAX30_LOCATION_NAMES[] = {
    "Hall", "Large Room", "Medium Room", "Small Room", "Cupboard", "Alcove",
    "Long Passage", "Short Passage", "Courtyard"
};

enum { ScaleRoom = 0x1f, LimitHighFrequencyDecay = 0x20 };
// EAX 3 custom environments use the same listener layout. Taps are
// (level in millibels, delay in milliseconds), first reflections then
// late reverb. Echo and modulation take a period in ms and a depth.
enum { CustomRoom = 26 };
#define TAPS(early, ms1, late, ms2) early, (ms1) / 1000.f, {0,0,0}, late, (ms2) / 1000.f, {0,0,0}
#define PULSE(ms, depth) (ms) / 1000.f, depth
#define NO_ECHO PULSE(250, 0)
#define NO_MODULATION PULSE(250, 0)
#define RESPONSE(absorption, highHz, lowHz, flags) absorption, highHz, lowHz, 0, flags
#define CASTLE_RESPONSE  RESPONSE(-5,  5168.6f, 139.5f, LimitHighFrequencyDecay)
#define FACTORY_RESPONSE RESPONSE( 0,  3762.6f, 362.5f, LimitHighFrequencyDecay)
#define ICE_RESPONSE     RESPONSE( 0, 12428.5f,  99.6f, LimitHighFrequencyDecay)
#define STATION_RESPONSE RESPONSE(-5,  3316.1f, 458.2f, LimitHighFrequencyDecay)
#define WOOD_RESPONSE    RESPONSE(-5,  4705.0f,  99.6f, ScaleRoom | LimitHighFrequencyDecay)

// Each row starts with size, diffusion, room/HF/LF levels, decay time
// and its HF/LF ratios. The first five groups share the nine room names.
// No separate SpaceStation courtyard. Both slots use the hall response.
#define STATION_HALL { CustomRoom, 1.9f, 0.87f, -1000,  -400,  -100, 7.11f, 0.38f, 0.61f, \
      TAPS(-1500, 100, -1000, 47), PULSE(250, 0.25f), NO_MODULATION, STATION_RESPONSE }

EAXLISTENERPROPERTIES EAX30_STANDARD_PRESETS[5][9] = {
    { // Castle
        { CustomRoom, 8.3f, 0.81f, -1000, -1100, -1500, 3.14f, 0.79f, 0.62f,
          TAPS(-1300, 56, -500, 24), NO_ECHO, NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.82f, -1000, -1100, -1800, 2.53f, 0.83f, 0.5f,
          TAPS(-900, 34, -400, 16), PULSE(185, 0.07f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.93f, -1000, -1100, -2000, 2.04f, 0.83f, 0.46f,
          TAPS(-300, 22, -200, 11), PULSE(155, 0.03f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.89f, -1100,  -800, -2000, 1.22f, 0.83f, 0.31f,
          TAPS(-100, 22, 0, 11), PULSE(138, 0.08f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.89f, -1000, -1100, -2000, 0.67f, 0.87f, 0.31f,
          TAPS(300, 10, 300, 7), PULSE(138, 0.08f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.89f, -1000,  -600, -2000, 1.64f, 0.87f, 0.31f,
          TAPS(-100, 7, -500, 34), PULSE(138, 0.08f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.89f, -1000,  -800, -2000, 3.42f, 0.83f, 0.31f,
          TAPS(-200, 7, -600, 23), PULSE(138, 0.08f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.89f, -1000, -1000, -2000, 2.32f, 0.83f, 0.31f,
          TAPS(-100, 7, -500, 23), PULSE(138, 0.08f), NO_MODULATION, CASTLE_RESPONSE },
        { CustomRoom, 8.3f, 0.42f, -1100,  -700,  -900, 2.13f, 0.61f, 0.23f,
          TAPS(-2300, 112, -1500, 36), PULSE(250, 0.37f), NO_MODULATION, RESPONSE(0, 5000, 250, 0x1f) }
    },
    { // Factory
        { CustomRoom, 1.9f, 0.75f, -1000,  -300,  -400, 7.43f, 0.51f, 1.31f,
          TAPS(-2400, 73, -500, 27), PULSE(250, 0.07f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.9f, 0.75f, -1200,  -300,  -400, 4.24f, 0.51f, 1.31f,
          TAPS(-1500, 39, -600, 23), PULSE(231, 0.07f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.9f, 0.82f, -1200,  -200,  -600, 2.76f, 0.65f, 1.31f,
          TAPS(-1100, 22, -400, 23), PULSE(174, 0.07f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.8f, 0.82f, -1200,  -200,  -600, 1.72f, 0.65f, 1.31f,
          TAPS(-300, 10, -200, 24), PULSE(119, 0.07f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.7f, 0.63f, -1200,  -200,  -600, 0.49f, 0.65f, 1.31f,
          TAPS(200, 10, 200, 32), PULSE(107, 0.07f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.8f, 0.59f, -1200,  -200,  -600, 3.14f, 0.65f, 1.31f,
          TAPS(300, 10, -1200, 38), PULSE(114, 0.1f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.8f, 0.64f, -1200,  -200,  -600, 4.06f, 0.65f, 1.31f,
          TAPS(0, 20, -900, 37), PULSE(135, 0.23f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.8f, 0.64f, -1200,  -200,  -600, 2.53f, 0.65f, 1.31f,
          TAPS(0, 10, -600, 38), PULSE(135, 0.23f), NO_MODULATION, FACTORY_RESPONSE },
        { CustomRoom, 1.7f, 0.57f, -1000, -1000,  -400, 2.32f, 0.29f, 0.56f,
          TAPS(-2400, 90, -2000, 39), PULSE(250, 0.29f), NO_MODULATION, FACTORY_RESPONSE }
    },
    { // Ice Palace
        { CustomRoom, 2.9f, 0.76f, -1000,  -700,  -500, 5.49f, 1.53f, 0.38f,
          TAPS(-1900, 54, -1400, 52), PULSE(226, 0.11f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.9f, 0.81f, -1000,  -500,  -700, 3.14f, 1.53f, 0.32f,
          TAPS(-1200, 39, -1300, 27), PULSE(214, 0.11f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.7f, 0.87f, -1000,  -500,  -700, 2.22f, 1.53f, 0.32f,
          TAPS(-800, 39, -1200, 27), PULSE(186, 0.12f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.7f, 0.84f, -1000,  -500, -1100, 1.51f, 1.53f, 0.27f,
          TAPS(-100, 10, -900, 11), PULSE(164, 0.14f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.7f, 0.83f, -1000,  -600, -1300, 0.76f, 1.53f, 0.26f,
          TAPS(100, 12, 100, 16), PULSE(143, 0.08f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.7f, 0.84f, -1000,  -500, -1100, 2.76f, 1.46f, 0.28f,
          TAPS(100, 10, -1200, 30), PULSE(161, 0.09f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.7f, 0.77f, -1000,  -500,  -800, 3.01f, 1.46f, 0.28f,
          TAPS(-200, 12, -800, 25), PULSE(186, 0.04f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.7f, 0.75f, -1000,  -500, -1100, 1.79f, 1.46f, 0.28f,
          TAPS(-600, 10, -700, 19), PULSE(177, 0.09f), NO_MODULATION, ICE_RESPONSE },
        { CustomRoom, 2.9f, 0.59f, -1000, -1100, -1000, 2.04f, 1.2f, 0.38f,
          TAPS(-2000, 73, -2200, 43), PULSE(235, 0.48f), NO_MODULATION, ICE_RESPONSE }
    },
    { // Space Station
        STATION_HALL,
        { CustomRoom, 1.8f, 0.81f, -1000,  -400,  -100, 3.89f, 0.38f, 0.61f,
          TAPS(-1200, 56, -800, 35), PULSE(233, 0.28f), NO_MODULATION, STATION_RESPONSE },
        { CustomRoom, 1.5f, 0.75f, -1000,  -400,  -100, 3.01f, 0.5f, 0.55f,
          TAPS(-1000, 34, -700, 35), PULSE(209, 0.31f), NO_MODULATION, STATION_RESPONSE },
        { CustomRoom, 1.5f, 0.7f, -1000,  -300,  -100, 1.72f, 0.82f, 0.55f,
          TAPS(-400, 7, -500, 13), PULSE(188, 0.26f), NO_MODULATION, STATION_RESPONSE },
        { CustomRoom, 1.4f, 0.56f, -1000,  -300,  -100, 0.79f, 0.81f, 0.55f,
          TAPS(200, 7, 400, 18), PULSE(181, 0.31f), NO_MODULATION, STATION_RESPONSE },
        { CustomRoom, 1.5f, 0.78f, -1100,  -300,  -100, 1.16f, 0.81f, 0.55f,
          TAPS(300, 7, -500, 18), PULSE(192, 0.21f), NO_MODULATION, STATION_RESPONSE },
        { CustomRoom, 1.9f, 0.82f, -1000,  -400,  -100, 4.62f, 0.62f, 0.55f,
          TAPS(0, 12, -800, 31), PULSE(250, 0.23f), NO_MODULATION, STATION_RESPONSE },
        { CustomRoom, 1.5f, 0.87f, -1000,  -400,  -100, 3.57f, 0.5f, 0.55f,
          TAPS(0, 12, -600, 16), PULSE(172, 0.2f), NO_MODULATION, STATION_RESPONSE },
        STATION_HALL
    },
    { // Wooden Ship
        { CustomRoom, 7.5f, 1, -1200, -2200, -1100, 1.95f, 0.3f, 0.82f,
          TAPS(-300, 68, -500, 63), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1200, -2100, -1100, 1.45f, 0.33f, 0.82f,
          TAPS(-300, 56, -500, 49), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1200, -2000, -1100, 1.07f, 0.42f, 0.82f,
          TAPS(-300, 39, -400, 29), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1200, -1900, -1000, 0.79f, 0.32f, 0.87f,
          TAPS(-200, 32, -300, 29), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1000, -1700, -1000, 0.56f, 0.46f, 0.91f,
          TAPS(-100, 12, -100, 28), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1100, -1800, -1000, 1.22f, 0.62f, 0.91f,
          TAPS(-100, 12, -600, 24), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1100, -2000, -1000, 1.79f, 0.4f, 0.79f,
          TAPS(-200, 20, -1000, 36), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 1, -1100, -1800, -1000, 1.45f, 0.5f, 0.87f,
          TAPS(-300, 12, -700, 24), NO_ECHO, NO_MODULATION, WOOD_RESPONSE },
        { CustomRoom, 7.5f, 0.65f, -1700, -2200, -1000, 1.79f, 0.35f, 0.79f,
          TAPS(-700, 63, -2300, 32), NO_ECHO, NO_MODULATION, WOOD_RESPONSE }
    }
};

#undef STATION_HALL

// The Original group follows the EAX 3 listener environment IDs. I3DL2
// provides the first 23 room profiles. The EAX variants also set size,
// modulation, echo and the decay limit. Some reverb levels differ.
#define PROFILE(id, size, diffusion, high, decay, ratio, early, firstDelay, late, lastDelay, echo, depth, mod, swing, limit) \
    { id, size, diffusion, -1000, high, 0, decay, ratio, 1, early, firstDelay, {0,0,0}, \
      late, lastDelay, {0,0,0}, echo, depth, mod, swing, -5, 5000, 250, 0, \
      ScaleRoom | ((limit) ? LimitHighFrequencyDecay : 0) }

#define ROOM(id, size, high, decay, ratio, early, firstDelay, late, lastDelay, limit) \
    PROFILE(id, size, 1, high, decay, ratio, early, firstDelay, late, lastDelay, .25f, 0, .25f, 0, limit)
const char* EAX30_ORIGINAL_PRESET_NAMES[] = {
    "Generic", "Padded Cell", "Room", "Bathroom", "Living Room", "Stone Room", "Auditorium",
    "Concert Hall", "Cave", "Arena", "Hangar", "Carpetted Hallway", "Hallway", "Stone Corridor",
    "Alley", "Forest", "City", "Mountains", "Quarry", "Plain", "Parking Lot", "Sewer Pipe",
    "Underwater", "Drugged", "Dizzy", "Psychotic"
};

EAXLISTENERPROPERTIES EAX30_ORIGINAL_PRESETS[] = {
    ROOM( 0,  7.5f,  -100,  1.49f, .83f, -2602, .007f,   200, .011f, true),
    ROOM( 1,  1.4f, -6000,   .17f, .10f, -1204, .001f,   207, .002f, true),
    ROOM( 2,  1.9f,  -454,   .40f, .83f, -1646, .002f,    53, .003f, true),
    ROOM( 3,  1.4f, -1200,  1.49f, .54f,  -370, .007f,  1030, .011f, true),
    ROOM( 4,  2.5f, -6000,   .50f, .10f, -1376, .003f, -1104, .004f, true),
    ROOM( 5, 11.6f,  -300,  2.31f, .64f,  -711, .012f,    83, .017f, true),
    ROOM( 6, 21.6f,  -476,  4.32f, .59f,  -789, .020f,  -289, .030f, true),
    ROOM( 7, 19.6f,  -500,  3.92f, .70f, -1230, .020f,    -2, .029f, true),
    ROOM( 8, 14.6f,     0,  2.91f, 1.3f,  -602, .015f,  -302, .022f, false),
    ROOM( 9, 36.2f,  -698,  7.24f, .33f, -1166, .020f,    16, .030f, true),
    ROOM(10, 50.3f, -1000, 10.05f, .23f,  -602, .020f,   198, .030f, true),
    ROOM(11,  1.9f, -4000,   .30f, .10f, -1831, .002f, -1630, .030f, true),
    ROOM(12,  1.8f,  -300,  1.49f, .59f, -1219, .007f,   441, .011f, true),
    ROOM(13, 13.5f,  -237,  2.70f, .79f, -1214, .013f,   395, .020f, true),

    PROFILE(14,  7.5f, .30f,  -270, 1.49f, .86f, -1204, .007f,    -4, .011f, .125f, .95f, .25f, 0, true),
    PROFILE(15, 38.0f, .30f, -3300, 1.49f, .54f, -2560, .162f,  -229, .088f, .125f,    1, .25f, 0, true),
    PROFILE(16,  7.5f, .50f,  -800, 1.49f, .67f, -2273, .007f, -1691, .011f, .250f,    0, .25f, 0, true),
    PROFILE(17,   100, .27f, -2500, 1.49f, .21f, -2780, .300f, -1434, .100f, .250f,    1, .25f, 0, false),
    PROFILE(18, 17.5f,    1, -1000, 1.49f, .83f,-10000, .061f,   500, .025f, .125f,  .7f, .25f, 0, true),
    PROFILE(19, 42.5f, .21f, -2000, 1.49f, .50f, -2466, .179f, -1926, .100f, .250f,    1, .25f, 0, true),
    ROOM(20,  8.3f,     0,  1.65f, 1.5f, -1363, .008f, -1153, .012f, false),
    PROFILE(21,  1.7f, .80f, -1000, 2.81f, .14f,   429, .014f, 1023, .021f, .25f, 0,  .25f,     0, true),
    PROFILE(22,  1.8f,    1, -4000, 1.49f, .10f,  -449, .007f, 1700, .011f, .25f, 0, 1.18f, .348f, true),
    PROFILE(23,  1.9f, .50f,     0, 8.39f,1.39f,  -115, .002f,  985, .030f, .25f, 0,  .25f,     1, false),
    PROFILE(24,  1.8f, .60f,  -400,17.23f, .56f, -1713, .020f, -613, .030f, .25f, 1,  .81f,  .31f, false),
    PROFILE(25,  1.0f, .50f,  -151, 7.56f, .91f,  -626, .020f,  774, .030f, .25f, 0, 4.00f,     1, false)
};

#undef ROOM
#undef PROFILE

const char* EAX30_SPORTS_PRESET_NAMES[] = {
    "Empty Stadium", "Full Stadium", "Stadium Tannoy", "Squash Court",
    "Small Swimming Pool", "Large Swimming Pool", "Gymnasium"
};

EAXLISTENERPROPERTIES EAX30_SPORTS_PRESETS[] = {
    { CustomRoom, 7.2f, 1, -1300,  -700,  -200, 6.26f, 0.51f, 1.1f,
      TAPS(-2400, 183, -1100, 38), NO_ECHO, NO_MODULATION, RESPONSE(-5, 5000, 250, 0x20) },
    { CustomRoom, 7.2f, 1, -1300, -2300,  -200, 5.25f, 0.17f, 0.8f,
      TAPS(-2000, 188, -1300, 38), NO_ECHO, NO_MODULATION, RESPONSE(-5, 5000, 250, 0x20) },
    { CustomRoom, 3, 0.78f,  -900,  -500,  -600, 2.53f, 0.88f, 0.68f,
      TAPS(-1100, 230, -600, 63), PULSE(250, 0.2f), NO_MODULATION, RESPONSE(0, 5000, 250, 0x20) },
    { CustomRoom, 7.5f, 0.75f, -1100, -1000,  -200, 2.22f, 0.91f, 1.16f,
      TAPS(-700, 7, -300, 11), PULSE(126, 0.19f), NO_MODULATION, RESPONSE(0, 7176.9f, 211.2f, 0x20) },
    { CustomRoom, 36.2f, 0.7f, -1400,  -200,  -100, 2.76f, 1.25f, 1.14f,
      TAPS(-400, 20, -300, 30), PULSE(179, 0.15f), PULSE(895, 0.19f), RESPONSE(-5, 5000, 250, 0x00) },
    { CustomRoom, 36.2f, 0.82f, -1200,  -200,     0, 5.49f, 1.31f, 1.14f,
      TAPS(-700, 39, -800, 49), PULSE(222, 0.55f), PULSE(1159, 0.21f), RESPONSE(-5, 5000, 250, 0x00) },
    { CustomRoom, 7.5f, 0.81f, -1200,  -700,  -100, 3.14f, 1.06f, 1.35f,
      TAPS(-800, 29, -700, 45), PULSE(146, 0.14f), NO_MODULATION, RESPONSE(0, 7176.9f, 211.2f, 0x20) }
};

const char* EAX30_PREFAB_PRESET_NAMES[] = {
    "Workshop", "School Room", "Practise Room", "Outhouse", "Caravan"
};

EAXLISTENERPROPERTIES EAX30_PREFAB_PRESETS[] = {
    { CustomRoom, 1.9f, 1, -1000, -1700,  -800, 0.76f, 1, 1,
      TAPS(0, 12, -200, 12), NO_ECHO, NO_MODULATION, RESPONSE(-5, 5000, 250, 0x00) },
    { CustomRoom, 1.86f, 0.69f, -1100,  -400,  -600, 0.98f, 0.45f, 0.18f,
      TAPS(300, 17, 0, 15), PULSE(95, 0.14f), NO_MODULATION, RESPONSE(0, 7176.9f, 211.2f, 0x20) },
    { CustomRoom, 1.86f, 0.87f, -1000,  -800,  -600, 1.12f, 0.56f, 0.18f,
      TAPS(200, 10, -200, 11), PULSE(95, 0.14f), NO_MODULATION, RESPONSE(0, 7176.9f, 211.2f, 0x20) },
    { CustomRoom, 80.3f, 0.82f, -1100, -1900, -1600, 1.38f, 0.38f, 0.35f,
      TAPS(-100, 24, -800, 44), PULSE(121, 0.17f), NO_MODULATION, RESPONSE(0, 2854.4f, 107.5f, 0x00) },
    { CustomRoom, 8.3f, 1, -1000, -2100, -1800, 0.43f, 1.5f, 1,
      TAPS(0, 12, 400, 12), NO_ECHO, NO_MODULATION, RESPONSE(-5, 5000, 250, 0x1f) }
};

const char* EAX30_DOMESNPIPES_PRESET_NAMES[] = {
    "Domed Tomb", "Saint Paul's Dome", "Small Pipe", "Long Thin Pipe", "Large Pipe", "Resonant Pipe"
};

EAXLISTENERPROPERTIES EAX30_DOMESNPIPES_PRESETS[] = {
    { CustomRoom, 51.8f, 0.79f, -1000,  -900, -1300, 4.18f, 0.21f, 0.1f,
      TAPS(-825, 30, -125, 22), PULSE(177, 0.19f), NO_MODULATION, RESPONSE(-5, 2854.4f, 20, 0x00) },
    { CustomRoom, 50.3f, 0.87f, -1000,  -900, -1300, 10.48f, 0.19f, 0.1f,
      TAPS(-1500, 90, -500, 42), PULSE(250, 0.12f), NO_MODULATION, RESPONSE(-5, 2854.4f, 20, 0x3f) },
    { CustomRoom, 50.3f, 1, -1000,  -900, -1300, 5.04f, 0.1f, 0.1f,
      TAPS(-600, 32, 400, 15), NO_ECHO, NO_MODULATION, RESPONSE(-5, 2854.4f, 20, 0x3f) },
    { CustomRoom, 1.6f, 0.91f, -1200,  -700, -1100, 9.21f, 0.18f, 0.1f,
      TAPS(-300, 10, -1000, 22), NO_ECHO, NO_MODULATION, RESPONSE(-5, 2854.4f, 20, 0x00) },
    { CustomRoom, 50.3f, 1, -1000,  -900, -1300, 8.45f, 0.1f, 0.1f,
      TAPS(-800, 46, 0, 32), NO_ECHO, NO_MODULATION, RESPONSE(-5, 2854.4f, 20, 0x3f) },
    { CustomRoom, 1.3f, 0.91f, -1200,  -700, -1100, 6.81f, 0.18f, 0.1f,
      TAPS(-300, 10, -700, 22), NO_ECHO, NO_MODULATION, RESPONSE(-5, 2854.4f, 20, 0x00) }
};

const char* EAX30_OUTDOORS_PRESET_NAMES[] = {
    "Backyard", "Rolling Plains", "Deep Canyon", "Creek", "Valley"
};

EAXLISTENERPROPERTIES EAX30_OUTDOORS_PRESETS[] = {
    { CustomRoom, 80.3f, 0.45f, -1100, -1200,  -600, 1.12f, 0.34f, 0.46f,
      TAPS(-1100, 49, -1300, 23), PULSE(218, 0.34f), NO_MODULATION, RESPONSE(-5, 4399.1f, 242.9f, 0x00) },
    { CustomRoom, 80.3f, 0, -1100, -3900,  -400, 2.13f, 0.21f, 0.46f,
      TAPS(-2000, 300, -1500, 19), PULSE(250, 1), NO_MODULATION, RESPONSE(-5, 4399.1f, 242.9f, 0x00) },
    { CustomRoom, 80.3f, 0.74f, -1100, -1500,  -400, 3.89f, 0.21f, 0.46f,
      TAPS(-2000, 193, -1100, 19), PULSE(250, 1), NO_MODULATION, RESPONSE(-5, 4399.1f, 242.9f, 0x00) },
    { CustomRoom, 80.3f, 0.35f, -1100, -1500,  -600, 2.13f, 0.21f, 0.46f,
      TAPS(-1700, 115, -1100, 31), PULSE(218, 0.34f), NO_MODULATION, RESPONSE(-5, 4399.1f, 242.9f, 0x00) },
    { CustomRoom, 80.3f, 0.28f, -1100, -3100, -1600, 2.88f, 0.26f, 0.35f,
      TAPS(-3200, 163, -1000, 100), PULSE(250, 0.34f), NO_MODULATION, RESPONSE(0, 2854.4f, 107.5f, 0x00) }
};

const char* EAX30_MOOD_PRESET_NAMES[] = {
    "Heaven", "Hell", "Memory"
};

EAXLISTENERPROPERTIES EAX30_MOOD_PRESETS[] = {
    { CustomRoom, 19.6f, 0.94f, -1000,  -200,  -700, 5.04f, 1.12f, 0.56f,
      TAPS(-1230, 20, -200, 29), PULSE(250, 0.08f), PULSE(2742, 0.05f), RESPONSE(-2, 5000, 250, 0x3f) },
    { CustomRoom, 100, 0.57f, -1000,  -900,  -700, 3.57f, 0.49f, 2,
      TAPS(-10000, 20, 100, 30), PULSE(110, 0.04f), PULSE(2109, 0.52f), RESPONSE(-5, 5000, 139.5f, 0x40) },
    { CustomRoom, 8, 0.85f, -1000,  -400,  -900, 4.06f, 0.82f, 0.56f,
      TAPS(-2800, 0, -500, 0), NO_ECHO, PULSE(474, 0.45f), RESPONSE(-2, 5000, 250, 0x00) }
};

const char* EAX30_DRIVING_PRESET_NAMES[] = {
    "Race Commentator", "Pit Garage", "In-car (Stripped out racer)", "In-car (Sportscar)",
    "In-car (Luxury)", "Full Grandstand", "Empty Grandstand", "Tunnel"
};

EAXLISTENERPROPERTIES EAX30_DRIVING_PRESETS[] = {
    { CustomRoom, 3, 0,  -900,  -500,  -600, 2.42f, 0.88f, 0.68f,
      TAPS(-1400, 93, -1200, 17), PULSE(250, 1), NO_MODULATION, RESPONSE(0, 5000, 250, 0x20) },
    { CustomRoom, 1.9f, 0.59f, -1400,  -300,  -500, 1.72f, 0.93f, 0.87f,
      TAPS(-500, 0, 0, 16), PULSE(250, 0.11f), NO_MODULATION, RESPONSE(-5, 5000, 250, 0x00) },
    { CustomRoom, 1.1f, 0.8f,  -700,     0,  -200, 0.17f, 2, 0.41f,
      TAPS(500, 7, -500, 15), NO_ECHO, NO_MODULATION, RESPONSE(0, 10268.2f, 251, 0x20) },
    { CustomRoom, 1.1f, 0.8f,  -900,  -400,     0, 0.17f, 0.75f, 0.41f,
      TAPS(0, 10, -600, 0), NO_ECHO, NO_MODULATION, RESPONSE(0, 10268.2f, 251, 0x20) },
    { CustomRoom, 1.6f, 1,  -800, -2000,  -600, 0.13f, 0.41f, 0.46f,
      TAPS(-200, 10, 300, 10), NO_ECHO, NO_MODULATION, RESPONSE(0, 10268.2f, 251, 0x20) },
    { CustomRoom, 8.3f, 1, -1100, -1100,  -400, 3.01f, 1.37f, 1.28f,
      TAPS(-900, 90, -1700, 49), NO_ECHO, NO_MODULATION, RESPONSE(-5, 10420.2f, 250, 0x1f) },
    { CustomRoom, 8.3f, 1,  -700,     0,  -200, 4.62f, 1.75f, 1.4f,
      TAPS(-1363, 90, -1900, 49), NO_ECHO, NO_MODULATION, RESPONSE(-5, 10420.2f, 250, 0x1f) },
    { CustomRoom, 3.1f, 0.81f,  -900,  -800,  -100, 3.42f, 0.94f, 1.31f,
      TAPS(-300, 51, -500, 47), PULSE(214, 0.05f), NO_MODULATION, RESPONSE(0, 5000, 155.3f, 0x20) }
};

const char* EAX30_CITY_PRESET_NAMES[] = {
    "City Streets", "Subway", "Museum", "Library", "Underpass", "Abandoned City"
};

EAXLISTENERPROPERTIES EAX30_CITY_PRESETS[] = {
    { CustomRoom, 3, 0.78f, -1100,  -300,  -100, 1.79f, 1.12f, 0.91f,
      TAPS(-1700, 46, -2800, 28), PULSE(250, 0.2f), NO_MODULATION, RESPONSE(0, 5000, 250, 0x20) },
    { CustomRoom, 3, 0.74f, -1100,  -300,  -100, 3.01f, 1.23f, 0.91f,
      TAPS(-700, 46, -1000, 28), PULSE(125, 0.21f), NO_MODULATION, RESPONSE(0, 5000, 250, 0x20) },
    { CustomRoom, 80.3f, 0.82f, -1100, -1500, -1500, 3.28f, 1.4f, 0.57f,
      TAPS(-1600, 39, -600, 34), PULSE(130, 0.17f), NO_MODULATION, RESPONSE(0, 2854.4f, 107.5f, 0x00) },
    { CustomRoom, 80.3f, 0.82f, -1100, -1100, -2100, 2.76f, 0.89f, 0.41f,
      TAPS(-1100, 29, -500, 20), PULSE(130, 0.17f), NO_MODULATION, RESPONSE(0, 2854.4f, 107.5f, 0x00) },
    { CustomRoom, 3, 0.82f, -1500,  -700,  -100, 3.57f, 1.12f, 0.91f,
      TAPS(-1500, 59, -1100, 37), PULSE(250, 0.14f), NO_MODULATION, RESPONSE(0, 5000, 250, 0x20) },
    { CustomRoom, 3, 0.69f, -1100,  -200,  -100, 3.28f, 1.17f, 0.91f,
      TAPS(-1400, 44, -2400, 24), PULSE(250, 0.2f), NO_MODULATION, RESPONSE(0, 5000, 250, 0x20) }
};

const char* EAX30_MISC_PRESET_NAMES[] = {
    "Dusty Box Room", "Chapel", "Small Water Room"
};

EAXLISTENERPROPERTIES EAX30_MISC_PRESETS[] = {
    { CustomRoom, 1.8f, 0.56f, -1100,  -200,  -300, 1.79f, 0.38f, 0.21f,
      TAPS(-600, 2, 200, 6), PULSE(202, 0.05f), NO_MODULATION, RESPONSE(-3, 13046, 163.3f, 0x20) },
    { CustomRoom, 19.6f, 0.84f, -1000,  -500,     0, 4.62f, 0.64f, 1.23f,
      TAPS(-700, 32, -800, 49), NO_ECHO, PULSE(250, 0.11f), RESPONSE(-5, 5000, 250, 0x3f) },
    { CustomRoom, 36.2f, 0.7f, -1200,  -698,     0, 1.51f, 1.25f, 1.14f,
      TAPS(-100, 20, 200, 30), PULSE(179, 0.15f), PULSE(895, 0.19f), RESPONSE(-5, 5000, 250, 0x00) }
};

#undef WOOD_RESPONSE
#undef STATION_RESPONSE
#undef ICE_RESPONSE
#undef FACTORY_RESPONSE
#undef CASTLE_RESPONSE
#undef RESPONSE
#undef NO_MODULATION
#undef NO_ECHO
#undef PULSE
#undef TAPS

#ifndef REH2_SYSINPUTHAPTICS_H
#define REH2_SYSINPUTHAPTICS_H

#include "engine/timetype.h"

class ZSysInputDeviceBase;

// Method names and virtual order from PS2 sysinputhaptics.cpp. Fields,
// access and enum labels provisional. No virtual destructor in this table.
#pragma pack(push, 1)
class ZHapticsBase
{
public:
    ZHapticsBase();
    explicit ZHapticsBase(ZSysInputDeviceBase* device);
    virtual void Init(void*);
    virtual void Update(void*);
    virtual bool StartEffect(unsigned int effect, float delay, float scale);
    virtual void StopEffects();
    virtual void EvaluateEffectInfo();
    virtual void CalcEffectResult();
    virtual int GetEffectID(const char* name);
    virtual bool HapticsEnabled();
    void AllowPauseRumble(bool allow) { m_allowPause = allow; }

private:
    void Cleanup();
    void UpdateEffectLowBump(int index);
    void UpdateEffectMediumBump(int index);
    void UpdateEffectHighBump(int index);
    void UpdateEffectLowRumble(int index);
    void UpdateEffectHighRumble(int index);
    void UpdateEffectHighLowBump(int index);
    void UpdateEffectLowLowRumble(int index);
    void UpdateEffectVeryLowBump(int index);
    void UpdateEffectHighToLowRumble(int index);

    enum
    {
        LowBump = 1, MediumBump, HighBump, LowRumble, HighRumble,
        HighLowBump, LowLowRumble, VeryLowBump, HighToLowRumble
    };
    struct Effect
    {
        unsigned int id;
        TIMETYPE start;
        float duration;
        float scale;
        float left;
        float right;
    };

    ZSysInputDeviceBase* m_device;
    Effect m_effects[5];
    int m_count;
    float m_end;
    float m_left;
    float m_right;
    bool m_allowPause;
};
#pragma pack(pop)

#endif

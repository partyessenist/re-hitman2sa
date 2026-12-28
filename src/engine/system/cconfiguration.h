#ifndef REH2_CCONFIGURATION_H
#define REH2_CCONFIGURATION_H

#include "engine/zstdlib/zstring.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/strreftab.h"

struct SInput;

#pragma pack(push, 1)
// PS2 unit 1750, type 449. Windows packs all three bool fields to one byte.
struct SActionOverride
{
    MYSTR sActionName;
    int dwButtonIncl[4];
    int dwButtonExcl[4];
    bool bUseOriginalActivation;
    int iActionActivation;
    bool bGroup;
    bool bSequence;
    char* pInclActionsNodes;
    char* pExclActionsNodes;
    char* szActionMap;
};

class CConfiguration
{
public:
    CConfiguration();
    // The slot order is known. Return types of unresolved methods are provisional.
    virtual bool SaveKeys();
    virtual const char* ExtractKeyNameFromNode(int node);
    virtual const char* ExtractDeviceNameFromNode(unsigned int node);
    virtual SInput* ExtractInputFromNode(unsigned int node);
    virtual void FromString(const MYSTR& text);
    virtual void ToString(MYSTR& text);
    virtual void ApplyKeys();
    virtual void ApplySound();
    virtual void ApplyDisplay();
    virtual int AddKeyMapping(SActionOverride* action);
    virtual int AddKeyMapping(const char* name, bool original, int activation,
                              int first, int second, int third, int fourth);
    virtual int AddGroupMapping(SActionOverride* action);
    virtual void RemoveAllKeyMappings();
    virtual void RemoveKeyMapping(const char* name);
    virtual SActionOverride* GetKeyMapping(const char* name, const SActionOverride* after) const;
    virtual void ReadIniSettings();
    virtual bool WriteIniSettings();
    virtual bool WriteIniSettings(const char* path);
    virtual STRREFTAB* GetGenericOptions() { return &m_options; }
    virtual char* GetGenericOption(const char* name);
    virtual float GetGenericFloat(const char* name, float defaultValue);
    virtual int GetGenericInt(const char* name, int defaultValue);
    virtual void SetGenericOption(const char* name, const char* value);
    virtual void RemoveOption(const char* name);
    virtual void Load();

    bool Save();
    void Apply();

    template<class T>
    void SetGenericOptionValue(const char* name, T value)
    {
        MYSTR text;
        text = value;
        SetGenericOption(name, text);
        g_pSysInterface->SetOption(name, text);
    }

    // Inline accessor names inferred from the volume setters.
    int GetSfxVolume() const { return m_sfxVolume; }
    int GetMusicVolume() const { return m_musicVolume; }
    int GetSpeechVolume() const { return m_speechVolume; }
    void SetSfxVolume(int volume);
    void SetMusicVolume(int volume);
    void SetSpeechVolume(int volume);
    void SetIntroMusicVolume(int volume);
    void SetMouseSpeed(float speed);
    void SetUseMouse(bool use);
    void SetInvertMouse(bool invert);
    // Provisional accessor name from MouseConVect1.
    float GetMouseSpeed() const { return m_mouseSpeed; }
    bool GetUseMouse() const { return m_useMouse; }
    bool GetInvertMouse() const { return m_invertMouse; }

protected:
    MYSTR m_newline;
    LINKREFTAB m_mappings;
    STRREFTAB m_options;
    STRREFTAB m_removed;
    float m_mouseSpeed;
    int m_sfxVolume;
    int m_musicVolume;
    int m_speechVolume;
    int m_introMusicVolume;
    bool m_useMouse;
    bool m_invertMouse;
    bool m_flag;
};
#pragma pack(pop)
#endif

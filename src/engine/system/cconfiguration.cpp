#include "engine/system/cconfiguration.h"
#include "engine/system/uprintf.h"
#include "engine/system/inputbinding.h"
#include "engine/system/configreader.h"
#include "engine/audio/audio.h"
#include "engine/system/actions.h"
#include "engine/system/actionactivation.h"
#include "engine/system/sysinput.h"
#include "engine/system/sysfile.h"
#include "engine/zstdlib/zmath.h"
#include <new>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

CConfiguration::CConfiguration()
    // The table already includes the first word of the record.
    : m_mappings(8, (sizeof(SActionOverride) - 1) / 4), m_options(32, 1), m_removed(32, 0)
{
    m_mouseSpeed = 1.0f;
    m_invertMouse = false;
    m_newline = "\n";
    m_sfxVolume = 80;
    m_musicVolume = 40;
    m_speechVolume = 80;
    m_introMusicVolume = 60;
}

static inline int BoundedOption(char*& value, int limit)
{
    return atoi(value) < 0 ? 0 : atoi(value) > limit ? limit : atoi(value);
}

void CConfiguration::Load()
{
    m_sfxVolume = 80;
    m_musicVolume = 40;
    m_speechVolume = 80;
    m_introMusicVolume = 60;
    m_mouseSpeed = 1.0f;
    m_useMouse = !g_pSysInterface->m_useGameController;
    m_invertMouse = false;
    CConfigReader reader(this, g_pSysInterface->ConvertFileName(g_pSysInterface->m_configFile));
    if (!reader.Read())
        REH2_UPRINTF("Unable to read key config file %s", g_pSysInterface->m_configFile.operator char*());

    char* value;
    if (g_pSysInterface->GetOption("SoundEffectsVolume", &value))
        m_sfxVolume = BoundedOption(value, 100);
    if (g_pSysInterface->GetOption("MusicVolume", &value))
        m_musicVolume = BoundedOption(value, 100);
    if (g_pSysInterface->GetOption("IntroMusicVolume", &value))
        m_introMusicVolume = BoundedOption(value, 100);
    if (g_pSysInterface->GetOption("SpeechVolume", &value))
        m_speechVolume = BoundedOption(value, 100);
    if (g_pSysInterface->GetOption("MouseSpeed", &value))
        m_mouseSpeed = atof(value) < 0.1f ? 0.1f : atof(value) > 70.0f ? 70.0f : atof(value);
    if (g_pSysInterface->GetOption("InvertMouse", &value))
        m_invertMouse = BoundedOption(value, 1) != 0;
    if (g_pSysInterface->GetOption("UseMouse", &value))
        m_useMouse = BoundedOption(value, 1) != 0;
    if (g_pSysInterface->GetOption("EnableCheats", 0))
    {
        g_pSysInterface->m_enableCheats = true;
        SetGenericOptionValue("EnableCheats", 1);
    }
}

int CConfiguration::AddKeyMapping(SActionOverride* action)
{
    int count = 0;
    bool found = false;
    REFTAB* mappings = &m_mappings;
    if (mappings)
    {
        RefRun run;
        mappings->RunInitNxtRef(&run);
        SActionOverride* entry;
        while ((entry = reinterpret_cast<SActionOverride*>(mappings->RunNxtRefPtr(&run))) != 0)
        {
            if (!stricmp(entry->sActionName, action->sActionName) &&
                ((!action->szActionMap && !entry->szActionMap) ||
                 (action->szActionMap && entry->szActionMap && !stricmp(action->szActionMap, entry->szActionMap))))
            {
                ++count;
                if (action->dwButtonIncl[0] == entry->dwButtonIncl[0] &&
                    action->dwButtonIncl[1] == entry->dwButtonIncl[1] &&
                    action->dwButtonIncl[2] == entry->dwButtonIncl[2] &&
                    action->dwButtonIncl[3] == entry->dwButtonIncl[3] &&
                    action->iActionActivation == entry->iActionActivation)
                    found = true;
                else
                    mappings->RunDelRef(&run);
            }
        }
    }
    if (!found)
    {
        SActionOverride* entry = new (mappings->Add(0) - 1) SActionOverride;
        entry->bUseOriginalActivation = action->bUseOriginalActivation;
        entry->iActionActivation = action->iActionActivation;
        entry->bGroup = action->bGroup;
        entry->bSequence = action->bSequence;
        for (int i = 0; i < 4; ++i)
        {
            entry->dwButtonIncl[i] = action->dwButtonIncl[i];
            entry->dwButtonExcl[i] = action->dwButtonExcl[i];
        }
        if (action->pInclActionsNodes)
            entry->pInclActionsNodes = action->pInclActionsNodes;
        else
            entry->pInclActionsNodes = 0;
        if (action->pExclActionsNodes)
            entry->pExclActionsNodes = action->pExclActionsNodes;
        else
            entry->pExclActionsNodes = 0;
        entry->sActionName = action->sActionName;
        if (action->szActionMap)
        {
            entry->szActionMap = new char[strlen(action->szActionMap) + 1];
            strcpy(entry->szActionMap, action->szActionMap);
        }
        else
            entry->szActionMap = 0;
        ++count;
    }
    return count;
}

int CConfiguration::AddKeyMapping(const char* name, bool original, int activation,
                                  int first, int second, int third, int fourth)
{
    SActionOverride action;
    action.sActionName = name;
    action.bUseOriginalActivation = original;
    action.iActionActivation = activation;
    action.dwButtonIncl[0] = first;
    action.dwButtonIncl[1] = second;
    action.dwButtonIncl[2] = third;
    action.dwButtonIncl[3] = fourth;
    action.bSequence = false;
    action.bGroup = false;
    action.szActionMap = 0;
    action.pInclActionsNodes = 0;
    action.pExclActionsNodes = 0;
    for (int i = 0; i < 4; ++i)
        action.dwButtonExcl[i] = -1;
    return AddKeyMapping(&action);
}

int CConfiguration::AddGroupMapping(SActionOverride* action)
{
    int count = 0;
    bool found = false;
    REFTAB* mappings = &m_mappings;
    if (mappings)
    {
        RefRun run;
        mappings->RunInitNxtRef(&run);
        SActionOverride* entry;
        while ((entry = reinterpret_cast<SActionOverride*>(mappings->RunNxtRefPtr(&run))) != 0)
        {
            if (!stricmp(entry->sActionName, action->sActionName))
            {
                ++count;
                if (action->bGroup && !stricmp(entry->pInclActionsNodes, action->pInclActionsNodes))
                    found = true;
                else
                    mappings->RunDelRef(&run);
            }
        }
    }
    if (!found)
    {
        SActionOverride* entry = new (mappings->Add(0) - 1) SActionOverride;
        entry->bUseOriginalActivation = action->bUseOriginalActivation;
        entry->iActionActivation = ActionActivation::None;
        entry->bSequence = false;
        entry->bGroup = true;
        for (int i = 0; i < 4; ++i)
        {
            entry->dwButtonIncl[i] = 0;
            entry->dwButtonExcl[i] = 0;
        }
        entry->pInclActionsNodes = action->pInclActionsNodes;
        entry->pExclActionsNodes = 0;
        entry->sActionName = action->sActionName;
        ++count;
    }
    return count;
}

SActionOverride* CConfiguration::GetKeyMapping(const char* name, const SActionOverride* after) const
{
    bool found = !after;
    REFTAB* mappings = const_cast<LINKREFTAB*>(&m_mappings);
    if (mappings)
    {
        RefRun run;
        mappings->RunInitNxtRef(&run);
        SActionOverride* action;
        while ((action = reinterpret_cast<SActionOverride*>(mappings->RunNxtRefPtr(&run))) != 0)
        {
            if (!striwcmp(action->sActionName, name))
            {
                if (found)
                    return action;
                found = after == action;
            }
        }
    }
    return 0;
}

void CConfiguration::RemoveKeyMapping(const char* name)
{
    REFTAB* mappings = &m_mappings;
    if (mappings)
    {
        RefRun run;
        mappings->RunInitNxtRef(&run);
        SActionOverride* action;
        while ((action = reinterpret_cast<SActionOverride*>(mappings->RunNxtRefPtr(&run))) != 0)
        {
            if (!stricmp(action->sActionName, name))
            {
                // Windows tests the map pointer after unlinking in this overload.
                action->~SActionOverride();
                mappings->RunDelRef(&run);
                if (action->szActionMap)
                    delete[] action->szActionMap;
            }
        }
    }
}

void CConfiguration::RemoveAllKeyMappings()
{
    REFTAB* mappings = &m_mappings;
    if (mappings)
    {
        RefRun run;
        mappings->RunInitNxtRef(&run);
        SActionOverride* action;
        while ((action = reinterpret_cast<SActionOverride*>(mappings->RunNxtRefPtr(&run))) != 0)
        {
            if (action->szActionMap)
                delete[] action->szActionMap;
            action->~SActionOverride();
            mappings->RunDelRef(&run);
        }
    }
}

bool CConfiguration::Save()
{
    bool saved = SaveKeys();
    saved &= WriteIniSettings();
    return saved;
}

static inline void PadMappingColumn(char*& cursor, const char* text, int width)
{
    int padding = width - strlen(text);
    if (padding > 0)
    {
        padding = static_cast<int>(float_ceil(padding * 0.25f - (1.0f / 8192.0f)));
        if (padding)
        {
            memset(cursor, '\t', padding);
            cursor += padding;
        }
    }
}

bool CConfiguration::SaveKeys()
{
    if (g_pSysInput->HasP5())
        return true;
    if (g_pSysInterface->m_disableOptions)
        return true;
    if (!g_pSysInterface->m_configFile.Length())
        return false;

    char* buffer = new char[10000];
    char* cursor = buffer;
    *cursor = 0;
    const char* activation[] = {
        "None", "Hold", "Tap", "Release", "FastTap", "DoubleClick", "HoldDown", "ClickHold", "Press"
    };
    cursor += sprintf(cursor, "<%s", "Settings");
    cursor += sprintf(cursor, ">\n");
    cursor += sprintf(cursor, "<%s", "Controls");
    cursor += sprintf(cursor, ">\n");
    REFTAB* mappings = &m_mappings;
    if (mappings)
    {
        RefRun run;
        mappings->RunInitNxtRef(&run);
        SActionOverride* action;
        while ((action = reinterpret_cast<SActionOverride*>(mappings->RunNxtRefPtr(&run))) != 0)
        {
            cursor += sprintf(cursor, "<%s", "Mapping");
            cursor += sprintf(cursor, "\t%s=\"%s\"", "Action", static_cast<char*>(action->sActionName));
            PadMappingColumn(cursor, action->sActionName, 19);
            cursor += sprintf(cursor, "\t%s=\"%s\"", "Activation", activation[action->iActionActivation]);
            cursor += sprintf(cursor, ">\n");
            for (int i = 0; i < 4; ++i)
            {
                if (action->dwButtonIncl[i] != -1)
                {
                    cursor += sprintf(cursor, "<%s", "Key\t");
                    const char* name = ExtractKeyNameFromNode(action->dwButtonIncl[i]);
                    cursor += sprintf(cursor, "\t%s=\"%s\"", "SCode", name);
                    PadMappingColumn(cursor, name, 20);
                    cursor += sprintf(cursor, "\t%s=\"%s\"", "Device", ExtractDeviceNameFromNode(action->dwButtonIncl[i]));
                    cursor += sprintf(cursor, "/>\n");
                }
            }
            for (i = 0; i < 4; ++i)
            {
                if (action->dwButtonExcl[i] != -1)
                {
                    cursor += sprintf(cursor, "<%s", "NotKey");
                    cursor += sprintf(cursor, "\t%s=\"%s\"", "SCode", ExtractKeyNameFromNode(action->dwButtonExcl[i]));
                    cursor += sprintf(cursor, "\t%s=\"%s\"", "Device", ExtractDeviceNameFromNode(action->dwButtonExcl[i]));
                    cursor += sprintf(cursor, "/>\n");
                }
            }
            if (action->pInclActionsNodes)
            {
                cursor += sprintf(cursor, "<%s", "Action");
                cursor += sprintf(cursor, "\t%s=\"%s\"", "String", action->pInclActionsNodes);
                cursor += sprintf(cursor, "/>\n");
            }
            if (action->pExclActionsNodes)
            {
                cursor += sprintf(cursor, "<%s", "NotAction");
                cursor += sprintf(cursor, "\t%s=\"%s\"", "String", action->pExclActionsNodes);
                cursor += sprintf(cursor, "/>\n");
            }
            cursor += sprintf(cursor, "</%s>\n", "Mapping");
            *cursor++ = '\n';
        }
    }
    cursor += sprintf(cursor, "</%s>\n", "Controls");
    cursor += sprintf(cursor, "</%s>\n", "Settings");
    REH2_UPRINTF("Saving config file %s",
                 g_pSysInterface->ConvertFileName(g_pSysInterface->m_configFile).operator char*());
    void* file = g_pSysFile->Create(g_pSysInterface->ConvertFileName(g_pSysInterface->m_configFile));
    if (file)
    {
        g_pSysFile->WriteTo(file, buffer, cursor - buffer);
        g_pSysFile->Close(file);
        delete[] buffer;
        return true;
    }
    delete[] buffer;
    return false;
}

#define REH2_FLOAT_CEIL
#include "engine/zstdlib/zmath_rounding.h"

const char* CConfiguration::ExtractKeyNameFromNode(int node)
{
    SInput* input = ExtractInputFromNode(node);
    return input ? input->pName : "Unknown";
}

const char* CConfiguration::ExtractDeviceNameFromNode(unsigned int node)
{
    unsigned int device = BindingDevice(node);
    if (device == InputBinding::Keyboard)
        return "Keyboard";
    if (device == InputBinding::Mouse)
        return "Mouse";
    if (device == InputBinding::GameController)
        return "GameController";
    SInput* input = ExtractInputFromNode(node);
    SInputList* lists = g_pSysInterface->m_inputLists;
    if (input >= lists[0].pInputList && input < lists[0].pInputList + lists[0].lLen)
        return "Keyboard";
    if (input >= lists[1].pInputList && input < lists[1].pInputList + lists[1].lLen)
        return "Mouse";
    if (input >= lists[2].pInputList && input < lists[2].pInputList + lists[2].lLen)
        return "GameController";
    return "Unknown";
}

SInput* CConfiguration::ExtractInputFromNode(unsigned int node)
{
    // The Windows path assumes a recognized device or a valid global node.
    SInput* list;
    int count;
    unsigned int device = BindingDevice(node);
    if (device == InputBinding::Keyboard)
    {
        list = g_pSysInterface->m_inputLists[0].pInputList;
        count = g_pSysInterface->m_inputLists[0].lLen;
    }
    else if (device == InputBinding::Mouse)
    {
        list = g_pSysInterface->m_inputLists[1].pInputList;
        count = g_pSysInterface->m_inputLists[1].lLen;
    }
    else if (device == InputBinding::GameController)
    {
        list = g_pSysInterface->m_inputLists[2].pInputList;
        count = g_pSysInterface->m_inputLists[2].lLen;
    }
    else if (device == InputBinding::RawNode)
    {
        int index = BindingIndex(node);
        for (unsigned int i = 0; i < 3; ++i)
        {
            SInputList* entry = &g_pSysInterface->m_inputLists[i];
            if (entry->lNodeOffset <= index && entry->lNodeOffset + entry->lLen > index)
                return &entry->pInputList[index - entry->lNodeOffset];
        }
    }

    for (int i = 0; i < count; ++i)
        if (i == BindingIndex(node))
            return &list[i];
    return 0;
}

void CConfiguration::Apply()
{
    Load();
    ApplyKeys();
    ApplySound();
    ApplyDisplay();
    if (g_pSysInterface->m_enableP5)
        static_cast<ZSysInputWin*>(g_pSysInput)->InitP5();
}

void CConfiguration::ApplyKeys()
{
    g_pSysInterface->m_actions->OverrideActions(&m_mappings);
}

void CConfiguration::ApplySound()
{
    if (g_pSysInterface->m_sound)
    {
        g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Effects,
            m_sfxVolume, SoundGroup::Table);
        g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Music,
            m_musicVolume, SoundGroup::Table);
        g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Speech,
            m_speechVolume, SoundGroup::Table);
        g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::IntroMusic,
            m_introMusicVolume, SoundGroup::Table);
    }
}

void CConfiguration::ApplyDisplay()
{
}

float CConfiguration::GetGenericFloat(const char* name, float defaultValue)
{
    char* value = GetGenericOption(name);
    if (value)
        return atof(value);
    return defaultValue;
}

int CConfiguration::GetGenericInt(const char* name, int defaultValue)
{
    char* value = GetGenericOption(name);
    if (value)
        return atoi(value);
    return defaultValue;
}

char* CConfiguration::GetGenericOption(const char* name)
{
    unsigned int* option = m_options.FindStr(name);
    if (option)
        return *reinterpret_cast<MYSTR*>(option[1]);
    char* value;
    g_pSysInterface->GetOption(name, &value);
    return value;
}

void CConfiguration::SetGenericOption(const char* name, const char* value)
{
    m_removed.RemoveStr(name);
    unsigned int* option = m_options.FindStr(name);
    if (!option)
    {
        option = m_options.AddStr(name);
        *option = reinterpret_cast<unsigned int>(new MYSTR);
    }
    else
        ++option;
    *reinterpret_cast<MYSTR*>(*option) = value;
}

void CConfiguration::ReadIniSettings()
{
}

bool CConfiguration::WriteIniSettings()
{
    return WriteIniSettings(g_pSysInterface->m_iniFile);
}

struct IniOption
{
    char* key;
    char* value;
};

static inline int FormatIniOption(char* line, const IniOption* entries, int i)
{
    if (entries[i].value)
        return sprintf(line, "%s %s\r\n", entries[i].key, entries[i].value);
    return sprintf(line, "%s\r\n", entries[i].key);
}

bool CConfiguration::WriteIniSettings(const char* path)
{
    if (g_pSysInterface->m_disableOptions)
        return true;
    if (g_pSysFile->Exists(path, false))
    {
        int size = g_pSysFile->GetSize(path, false);
        char* buffer = new char[size + 1];
        char* cursor = buffer;
        g_pSysFile->Load(path, buffer, size, 0, false);
        buffer[size] = 0;
        void* file = g_pSysFile->Create(path);

        IniOption* entries = new IniOption[m_options.Count() + 1];
        REFTAB* options = &m_options;
        int count = 0;
        RefRun optionRun;
        if (options)
        {
            options->RunInitNxtRef(&optionRun);
            unsigned int* entry;
            while ((entry = options->RunNxtRefPtr(&optionRun)) != 0)
            {
                entries[count].key = reinterpret_cast<char*>(entry[0]);
                entries[count].value = *reinterpret_cast<MYSTR*>(entry[1]);
                ++count;
            }
        }
        entries[count].key = 0;
        entries[count].value = 0;

        char line[256];
        char* next;
        for (; cursor && *cursor; cursor = next)
        {
            next = strchr(cursor, '\n');
            if (!next)
                next = strchr(cursor, '\r');
            if (next)
                ++next;
            else
                next = cursor + strlen(cursor);

            bool skip = false;
            REFTAB* removed = &m_removed;
            if (removed)
            {
                RefRun run;
                removed->RunInitNxtRef(&run);
                char* name = reinterpret_cast<char*>(removed->RunNxtRef(&run));
                while (run._RunPtr)
                {
                    if (!memicmp(cursor, name, strlen(name)))
                    {
                        skip = true;
                        break;
                    }
                    name = reinterpret_cast<char*>(removed->RunNxtRef(&run));
                }
            }
            if (skip)
                continue;
            int i;
            for (i = 0; entries[i].key; ++i)
            {
                if (!memicmp(cursor, entries[i].key, strlen(entries[i].key)))
                {
                    skip = true;
                    if (entries[i].value)
                    {
                        int length = FormatIniOption(line, entries, i);
                        g_pSysFile->WriteTo(file, line, length);
                        entries[i].value = 0;
                        break;
                    }
                }
            }
            if (!skip)
            {
                g_pSysFile->WriteTo(file, cursor, next - cursor);
                if (next[-1] != '\n')
                    g_pSysFile->WriteTo(file, m_newline, m_newline.Length());
            }
        }
        for (int i = 0; entries[i].key; ++i)
        {
            if (entries[i].value)
            {
                int length = FormatIniOption(line, entries, i);
                g_pSysFile->WriteTo(file, line, length);
                entries[i].value = 0;
            }
        }
        g_pSysFile->Close(file);
        delete[] entries;
        delete[] buffer;
        return true;
    }
    return false;
}

void CConfiguration::RemoveOption(const char* name)
{
    m_removed.AddStr(name);
    m_options.RemoveStr(name);
    g_pSysInterface->RemoveOption(name);
}

void CConfiguration::SetMouseSpeed(float speed)
{
    if (speed != m_mouseSpeed)
    {
        m_mouseSpeed = speed;
        SetGenericOptionValue("MouseSpeed", speed);
    }
}

void CConfiguration::SetUseMouse(bool use)
{
    if (m_useMouse != use)
    {
        m_useMouse = use;
        SetGenericOptionValue("UseMouse", use);
    }
}

void CConfiguration::SetInvertMouse(bool invert)
{
    if (m_invertMouse != invert)
    {
        m_invertMouse = invert;
        SetGenericOptionValue("InvertMouse", invert);
    }
}

void CConfiguration::SetSfxVolume(int volume)
{
    if (m_sfxVolume != volume)
    {
        m_sfxVolume = volume;
        SetGenericOptionValue("SoundEffectsVolume", volume);
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Effects,
                m_sfxVolume, SoundGroup::Table);
    }
}

void CConfiguration::SetMusicVolume(int volume)
{
    if (m_musicVolume != volume)
    {
        m_musicVolume = volume;
        SetGenericOptionValue("MusicVolume", volume);
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Music,
                m_musicVolume, SoundGroup::Table);
    }
}

void CConfiguration::SetSpeechVolume(int volume)
{
    if (m_speechVolume != volume)
    {
        m_speechVolume = volume;
        SetGenericOptionValue("SpeechVolume", volume);
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::Speech,
                m_speechVolume, SoundGroup::Table);
    }
}

void CConfiguration::SetIntroMusicVolume(int volume)
{
    // SLUS 0x3a05ec tests speech before updating the intro group.
    if (m_speechVolume != volume)
    {
        m_introMusicVolume = volume;
        SetGenericOptionValue("IntroMusicVolume", volume);
        if (g_pSysInterface->m_sound)
            g_pSysInterface->m_sound->SetGroupVolume(SoundGroup::IntroMusic,
                m_introMusicVolume, SoundGroup::Table);
    }
}

void CConfiguration::FromString(const MYSTR& text)
{
    // The release build still converts the original string before copying it.
    char* cursor = text;
    MYSTR copy(text);
    cursor = copy;
    while (*cursor)
    {
        char* key = cursor;
        char* value = 0;
        char* end = cursor;
        while (*end != ';' && *end)
        {
            if (*end == '=')
            {
                *end = 0;
                value = end + 1;
            }
            ++end;
        }
        *end = 0;
        cursor = end + 1;
        if (!memcmp(key, "strCC", 5) && value)
            SetGenericOptionValue(key + 5, atoi(value));
        else if (!memcmp(key, "strCr", 5))
            RemoveOption(key + 5);
    }
}

void CConfiguration::ToString(MYSTR& text)
{
    REFTAB* removed = &m_removed;
    if (removed)
    {
        RefRun run;
        removed->RunInitNxtRef(&run);
        unsigned int* entry;
        while ((entry = removed->RunNxtRefPtr(&run)) != 0)
        {
            text += "strCr";
            text += reinterpret_cast<char*>(entry[0]);
            text += ";";
        }
    }

    REFTAB* options = &m_options;
    if (options)
    {
        RefRun run;
        options->RunInitNxtRef(&run);
        unsigned int* entry;
        while ((entry = options->RunNxtRefPtr(&run)) != 0)
        {
            text += "strCC";
            text += reinterpret_cast<char*>(entry[0]);
            text += "=";
            MYSTR value(*reinterpret_cast<MYSTR*>(entry[1]));
            text += value;
            text += ";";
        }
    }
    // The conversion remains after the final append, with no printed output.
    text.operator char*();
}

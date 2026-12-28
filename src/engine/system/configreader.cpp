#include "engine/system/configreader.h"
#include "engine/system/uprintf.h"
#include "engine/system/sysfile.h"
#include "engine/system/actions.h"
#include "engine/system/actionactivation.h"
#include "engine/system/sysinput.h"
#include <stdlib.h>
#include <string.h>

CConfigReader::CConfigReader(CConfiguration* config, const char* filename)
    : SimpleXML(true), m_config(config), m_filename(filename)
{
    m_numExcluded = 0;
    m_numIncluded = 0;
}

inline void CConfigReader::ClearButtons()
{
    for (int i = 0; i < 4; ++i)
    {
        m_mapping.dwButtonIncl[i] = -1;
        m_mapping.dwButtonExcl[i] = -1;
    }
}

bool CConfigReader::Read()
{
    m_mapping.iActionActivation = ActionActivation::None;
    m_mapping.bGroup = false;
    m_mapping.bSequence = false;
    ClearButtons();
    m_mapping.pInclActionsNodes = 0;
    m_mapping.pExclActionsNodes = 0;
    m_mapping.szActionMap = 0;
    m_state = Outside;
    m_actionMap = "";
    int length = g_pSysFile->GetSize(m_filename, false);
    if (length <= 0)
        return false;
    char* buffer = new char[length];
    g_pSysFile->Load(m_filename, buffer, length, 0, false);
    bool success = XML_Parse(buffer, length, 1) != 0;
    delete[] buffer;
    if (!success)
        REH2_UPRINTF("Error in config file %s line %d (code %d)",
                     m_filename.operator char*(), XML_GetCurrentLineNumber(), XML_GetErrorCode());
    return success;
}

inline void CConfigReader::ReadKey(const char** attributes, int* buttons, int& count)
{
    short device = 0;
    const char* code = GetAttr(attributes, "SCode");
    const char* tag = GetAttr(attributes, "Device");
    if (tag)
        device = ExtractDeviceHiword(tag);
    if (code)
    {
        int key = ExtractKeyFromName(code);
        if (key != -1)
            device = 0x42;
        else
            key = atoi(code);
        if (count < 4)
        {
            buttons[count] = (device << 16) + key;
            ++count;
        }
        else
            REH2_UPRINTF("ERROR: Too many keys defined for action %s", m_mapping.sActionName.operator char*());
    }
}

inline void CConfigReader::ReadAction(const char** attributes, char*& nodes)
{
    const char* value = GetAttr(attributes, "String");
    if (value)
    {
        nodes = new char[strlen(value) + 1];
        strcpy(nodes, value);
    }
    else
        REH2_UPRINTF("ERROR.configfile.cpp: Wrong argument %s", m_mapping.sActionName.operator char*());
}

inline void CConfigReader::ReadP5Option(const char** attributes, const char* tag, const char* option)
{
    const char* value = GetAttr(attributes, tag);
    if (value)
        g_pSysInput->SetP5Option(option, (float)atof(value));
}

void CConfigReader::startElement(const char* name, const char** attributes)
{
    switch (m_state)
    {
    case Outside:
        if (!strcmp(name, "Controls"))
            m_state = Controls;
        else if (!strcmp(name, "Display"))
            m_state = Display;
        else if (strcmp(name, "Settings"))
            PrintParseError("Unknown start tag");
        break;

    case Controls:
        if (!strcmp(name, "Mapping"))
        {
            ClearButtons();
            m_mapping.sActionName = GetAttr(attributes, "Action");
            m_mapping.bGroup = false;
            m_mapping.bSequence = false;
            const char* activation = GetAttr(attributes, "Activation");
            if (activation)
            {
                m_mapping.bUseOriginalActivation = false;
                ExtractMappingActivation(activation);
            }
            else
                m_mapping.bUseOriginalActivation = true;
            m_state = Mapping;
        }
        else if (!strcmp(name, "Group"))
        {
            ClearButtons();
            m_mapping.sActionName = GetAttr(attributes, "Name");
            m_mapping.bGroup = true;
            m_mapping.bSequence = false;
            m_state = Group;
            m_names = "";
        }
        else if (!strcmp(name, "Sequence"))
        {
            ClearButtons();
            m_mapping.sActionName = GetAttr(attributes, "Name");
            m_mapping.bGroup = false;
            m_mapping.bSequence = true;
            m_state = Sequence;
            m_names = "";
        }
        else if (!strcmp(name, "Device"))
        {
            const char* device = GetAttr(attributes, "Name");
            const char* enable = GetAttr(attributes, "Enable");
            bool valid = false;
            bool active = false;
            if (!stricmp(enable, "true"))
            {
                active = true;
                valid = true;
            }
            else if (!stricmp(enable, "false"))
                valid = true;

            if (!stricmp(device, "GameControl") && valid)
                g_pSysInterface->m_useGameController = active;
            if (!stricmp(device, "Mouse") && valid)
                g_pSysInterface->m_useDirectInputMouse = active;
            // Windows tests whether the Enable value was recognized here.
            if (!strcmp(device, "P5Device"))
            {
                if (valid)
                    g_pSysInterface->m_enableP5 = true;
                else
                    g_pSysInterface->m_enableP5 = false;
            }
            if (!stricmp(device, "Keyboard") && valid)
                g_pSysInterface->m_useDirectInputKeyboard = active;
            if (valid)
                g_pSysInput->ActivateDevices();
            m_state = Device;
        }
        else if (!strcmp(name, "P5Setting"))
        {
            ReadP5Option(attributes, "P5MenuSlowLR", "MENU_SLOW_LR");
            ReadP5Option(attributes, "P5MenuSlowUD", "MENU_SLOW_UD");
            ReadP5Option(attributes, "P5ZoomSlow", "ZOOM_SLOW");
            ReadP5Option(attributes, "P5BendSensitivity0", "BENDSENSITIVITY0");
            ReadP5Option(attributes, "P5BendSensitivity1", "BENDSENSITIVITY1");
            ReadP5Option(attributes, "P5BendSensitivity2", "BENDSENSITIVITY2");
            ReadP5Option(attributes, "P5BendSensitivity3", "BENDSENSITIVITY3");
            ReadP5Option(attributes, "P5BendSensitivity4", "BENDSENSITIVITY4");
            ReadP5Option(attributes, "P5Acceleration", "ACCELERATION");
            m_state = P5Setting;
        }
        else if (!strcmp(name, "ActionMap"))
        {
            const char* map = GetAttr(attributes, "Name");
            if (map)
                m_actionMap = map;
            else
                m_actionMap = "";
            m_mapping.szActionMap = m_actionMap;
            m_state = Controls;
        }
        else
            PrintParseError("Invalid start tag inside Controls section");
        break;

    case Mapping:
        if (!strcmp(name, "Key"))
        {
            // Windows clears both slots at this index before testing the count.
            m_mapping.dwButtonIncl[m_numIncluded] = -1;
            m_mapping.dwButtonExcl[m_numIncluded] = -1;
            ReadKey(attributes, m_mapping.dwButtonIncl, m_numIncluded);
            m_state = Key;
        }
        else if (!strcmp(name, "NotKey"))
        {
            ReadKey(attributes, m_mapping.dwButtonExcl, m_numExcluded);
            m_state = Key;
        }
        else if (!strcmp(name, "Action"))
        {
            ReadAction(attributes, m_mapping.pInclActionsNodes);
            m_state = Key;
        }
        else if (!strcmp(name, "NotAction"))
        {
            ReadAction(attributes, m_mapping.pExclActionsNodes);
            m_state = Key;
        }
        else
            PrintParseError("Unexpected start tag inside Controls section");
        break;

    case Group:
        if (!strcmp(name, "Action"))
        {
            const char* member = GetAttr(attributes, "Name");
            if (m_names.Length() > 0)
                m_names += "+";
            m_names += member;
            m_state = GroupAction;
        }
        break;

    case Sequence:
        if (!strcmp(name, "Keys"))
        {
            m_names = GetAttr(attributes, "SCode");
            m_state = Keys;
        }
        break;

    case Key:
        PrintParseError("Invalid start tag inside Key section");
        break;
    case Keys:
        PrintParseError("Invalid start tag inside Keys section");
        break;
    case Sound:
    case Display:
        PrintParseError("Unexpected start tag inside Sound section");
        break;
    }
}

// Closing a Mapping expands these stores. Group and Sequence closures
// call the separate ResetMappingStruct method.
#define RESET_MAPPING_FIELDS(entry) \
    { \
        (entry).bUseOriginalActivation = false; \
        (entry).iActionActivation = ActionActivation::None; \
        (entry).bGroup = false; \
        (entry).bSequence = false; \
        for (int i = 0; i < 4; ++i) \
        { \
            (entry).dwButtonIncl[i] = -1; \
            (entry).dwButtonExcl[i] = -1; \
        } \
        m_numExcluded = 0; \
        m_numIncluded = 0; \
        (entry).pInclActionsNodes = 0; \
        (entry).pExclActionsNodes = 0; \
    }

void CConfigReader::endElement(const char* name)
{
    switch (m_state)
    {
    case Outside:
        if (strcmp(name, "Settings"))
            PrintParseError("Unexpected </> token outside all sections");
        break;

    case Controls:
        if (!strcmp(name, "ActionMap"))
        {
            m_actionMap = "";
            m_mapping.szActionMap = 0;
            m_state = Controls;
        }
        else if (strcmp(name, "Controls"))
            PrintParseError("Misplaced end token");
        else
            m_state = Outside;
        break;

    case Mapping:
        if (!strcmp(name, "Mapping"))
        {
            if (m_mapping.sActionName.Length())
                m_config->AddKeyMapping(&m_mapping);
            RESET_MAPPING_FIELDS(m_mapping);
            m_state = Controls;
        }
        else
            PrintParseError("Misplaced end token");
        break;

    case Group:
        if (!strcmp(name, "Group"))
        {
            if (m_mapping.sActionName.Length() > 0 && m_names.Length() > 0 && m_mapping.bGroup == true)
            {
                m_mapping.pInclActionsNodes = new char[m_names.Length() + 1];
                strcpy(m_mapping.pInclActionsNodes, m_names);
                m_config->AddGroupMapping(&m_mapping);
            }
            ResetMappingStruct(&m_mapping);
            m_state = Controls;
        }
        else
            PrintParseError("Misplaced end token");
        break;

    case Sequence:
        if (!strcmp(name, "Sequence"))
        {
            if (m_mapping.sActionName.Length() > 0 && m_names.Length() > 0 && m_mapping.bSequence == true)
            {
                m_mapping.pInclActionsNodes = new char[m_names.Length() + 1];
                strcpy(m_mapping.pInclActionsNodes, m_names);
                m_config->AddKeyMapping(&m_mapping);
            }
            ResetMappingStruct(&m_mapping);
            m_state = Controls;
        }
        else
            PrintParseError("Misplaced end token");
        break;

    case Mouse:
        if (!strcmp(name, "Mouse"))
            m_state = Controls;
        else
            PrintParseError("Misplaced end token");
        break;

    case Device:
    case P5Setting:
        m_state = Controls;
        break;

    case GroupAction:
        if (!strcmp(name, "Action"))
            m_state = Group;
        break;

    case Key:
        if (!strcmp(name, "Key") || !strcmp(name, "NotKey") ||
            !strcmp(name, "Action") || !strcmp(name, "NotAction"))
            m_state = Mapping;
        else
            PrintParseError("Misplaced end token");
        break;

    case Keys:
        if (!strcmp(name, "Keys"))
            m_state = Sequence;
        else
            PrintParseError("Misplaced end token");
        break;

    case Sound:
        m_state = Outside;
        break;
    case Display:
        m_state = Outside;
        break;
    }
}

void CConfigReader::PrintParseError(const char* message)
{
    REH2_UPRINTF("Error in config file %s, line %d : %s",
                 m_filename.operator char*(), XML_GetCurrentLineNumber(), message);
}

void CConfigReader::ResetMappingStruct(SActionOverride* action)
{
    RESET_MAPPING_FIELDS(*action);
}

#undef RESET_MAPPING_FIELDS

void CConfigReader::ExtractMappingActivation(const char* activation)
{
    m_mapping.bUseOriginalActivation = false;
    m_mapping.iActionActivation = ActionActivation::None;
    m_mapping.bGroup = false;
    m_mapping.bSequence = false;
    if (!stricmp(activation, "Tap"))
        m_mapping.iActionActivation = ActionActivation::Tap;
    else if (!stricmp(activation, "Press"))
        m_mapping.iActionActivation = ActionActivation::Press;
    else if (!stricmp(activation, "Release"))
        m_mapping.iActionActivation = ActionActivation::Release;
    else if (!stricmp(activation, "DoubleTap"))
        m_mapping.iActionActivation = ActionActivation::DoubleTap;
    else if (!stricmp(activation, "Hold"))
        m_mapping.iActionActivation = ActionActivation::Hold;
    else if (!stricmp(activation, "HoldDown"))
        m_mapping.iActionActivation = ActionActivation::HoldDown;
    else if (!stricmp(activation, "ClickHold"))
        m_mapping.iActionActivation = ActionActivation::ClickHold;
    else if (!stricmp(activation, "FastTap"))
        m_mapping.iActionActivation = ActionActivation::FastTap;
    else if (!stricmp(activation, "None"))
        m_mapping.bUseOriginalActivation = true;
}

short CConfigReader::ExtractDeviceHiword(const char* name)
{
    if (!stricmp(name, "Keyboard"))
        return 0;
    if (!stricmp(name, "Mouse"))
        return 1;
    if (!stricmp(name, "Gamecontrol"))
        return 2;
    return -1;
}

int CConfigReader::ExtractKeyFromName(const char* name)
{
    SInputList* lists = g_pSysInterface->m_inputLists;
    for (int i = 0; lists[i].pInputList; ++i)
    {
        SInput* list = lists[i].pInputList;
        for (int j = 0; list[j].pName; ++j)
            if (!stricmp(list[j].pName, name))
                return lists[i].lNodeOffset + j;
    }
    return -1;
}

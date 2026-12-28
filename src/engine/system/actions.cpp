#include "actionmapdefinition.h"
#include "engine/system/cconfiguration.h"
#include "engine/system/inputbinding.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/fastlookup.h"
#include "engine/zstdlib/consolecommand.h"
#include "sysinterface.h"
#include "_wintel/scankey.h"
#include "engine/timetype_math.inl"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zstdlib/zmath_inline.h"
#include <stdlib.h>
#include "engine/system/sysmemnew.h"
#include <string.h>
#include "engine/system/sysinput.h"
#include "engine/drawing/renderbase.h"

inline SNodeStruct* SNodeStruct::NextNode()
{
    return pNext;
}

inline SNodeStruct* SInputNode::AddNode()
{
    SNodeStruct* node = m_pOwner->CreateNode();
    node->pNext = m_pFirstNode;
    m_pFirstNode = node;
    return node;
}

// Both map and system queries decode an ID as a pointer to the base subobject.
static inline char ActionValue(unsigned int id)
{
    ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(id);
    if (base && base->IsActive())
    {
        if (base->IsBaseType(ZInputActionBase::ACTION))
            return static_cast<ZInputAction*>(base->GetParentClass())->m_value;
        if (base->IsBaseType(ZInputActionBase::GROUP))
            return static_cast<ZInputActionGroup*>(base->GetParentClass())->GetActionValue();
    }
    return 0;
}

SInputActionDefinition ZActionMapActionsDebugOptions[] = {
    {"ToggleDebug", ActionActivation::Tap, "K_APOSTROPH", "0", 0, 0, ActionOption::AllowDuringDebug},
    {0}
};

REH2_ACTION_MAP(DebugOptions, false)

// Provisional Windows actionlist command class.
class CActionListCommand : public CConsoleCommand
{
public:
    CActionListCommand(char* name, char* help, ZInputActions* input);
    virtual void Execute(char* value);

private:
    ZInputActions* m_input;
};

static CActionListCommand* g_actionList;
static CConsoleCommandVar* g_actionShow;

CActionListCommand::CActionListCommand(char* name, char* help, ZInputActions* input)
    : CConsoleCommand(name, help)
{
    m_input = input;
}

// The release build still constructs the description but emits no output.
void CActionListCommand::Execute(char* value)
{
    MYSTR description;
    REFTAB* table = m_input->m_maps;
    if (table)
    {
        RefRun maps;
        table->RunInitNxtRef(&maps);
        ZActionMap* map = reinterpret_cast<ZActionMap*>(m_input->m_maps->RunNxtRef(&maps));
        while (maps._RunPtr)
        {
            map->IsActive();
            if (map->m_actions)
            {
                RefRun actions;
                map->m_actions->RunInitNxtRef(&actions);
                ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(map->m_actions->RunNxtRef(&actions));
                while (actions._RunPtr)
                {
                    description = base->m_pName;
                    if (base->IsBaseType(ZInputActionBase::GROUP))
                        description += "(GROUP)";
                    if (!base->m_bActive)
                        description += "(-A)";
                    description += " ";
                    int length = strlen(description);
                    for (int i = length; i < 25; ++i)
                        description += " ";

                    if (base->IsBaseType(ZInputActionBase::ACTION))
                    {
                        ZInputAction* action = static_cast<ZInputAction*>(base->GetParentClass());
                        bool first = true;
                        if (action->m_nodeIndices)
                        {
                            RefRun nodes;
                            REH2_FOR_EACH_REF(action->m_nodeIndices, nodes, node)
                            {
                                if (!first)
                                    description += ", ";
                                else
                                    first = false;
                                description += action->GetKeyName(node);
                            }
                        }
                        if (action->m_debugKey)
                            description += "(debugkey)";
                        description += action->m_activation == ActionActivation::Hold ? "(hold)" : "";
                        description += action->m_activation == ActionActivation::Tap ? "(tap)" : "";
                        description += action->m_activation == ActionActivation::ClickHold ? "(taphold)" : "";
                        description += action->m_activation == ActionActivation::DoubleTap ? "(doubletap)" : "";
                        description += action->m_activation == ActionActivation::Release ? "(release)" : "";
                        description += action->m_activation == ActionActivation::FastTap ? "(fasttap)" : "";
                    }
                    else if (base->IsBaseType(ZInputActionBase::GROUP))
                    {
                        ZInputActionGroup* group = static_cast<ZInputActionGroup*>(base->GetParentClass());
                        bool first = true;
                        if (group->m_pActions)
                        {
                            RefRun members;
                            group->m_pActions->RunInitNxtRef(&members);
                            char* name = reinterpret_cast<char*>(group->m_pActions->RunNxtRef(&members));
                            while (members._RunPtr)
                            {
                                if (!first)
                                    description += ", ";
                                else
                                    first = false;
                                description += name;
                                name = reinterpret_cast<char*>(group->m_pActions->RunNxtRef(&members));
                            }
                        }
                    }
                    else if (base->IsBaseType(ZInputActionBase::SEQUENCE))
                        description += "(sequence)";
                    if (base->IsBaseType(ZInputActionBase::ACTION) &&
                        static_cast<ZInputAction*>(base)->m_lockStack > 0)
                        description += "(locked)";
                    base = reinterpret_cast<ZInputActionBase*>(map->m_actions->RunNxtRef(&actions));
                }
            }
            map = reinterpret_cast<ZActionMap*>(m_input->m_maps->RunNxtRef(&maps));
        }
    }
}

SInputNode::~SInputNode()
{
}

ZInputActions::ZInputActions()
{
    InitInputLists();
    m_nodeCount = CalcNrInputNodes();
    m_poolCount = 0;
    m_values = new char[m_nodeCount];
    memset(m_values, 0, m_nodeCount);
    m_nodes = new SInputNode[m_nodeCount];
    for (unsigned int i = 0; i != m_nodeCount; ++i)
    {
        m_nodes[i].m_pOwner = this;
        m_nodes[i].m_cValue = 0;
    }
    m_maps = new REFTAB(4, 0);
    m_actionCount = 0;
    for (int j = 0; j < 512; ++j)
    {
        SNodeStruct& node = m_pool[j];
        node.pActionBase = 0;
        node.bWantOnOff = false;
        node.pNext = 0;
    }
    m_changedCount = 0;
    m_unknown_1330 = 0;
    m_previousDeltaZ = g_pSysInterface->m_mousePosition[2];
    m_unknown_132c = 0;
    m_lookup = new CFastLookup2(32);
    m_disableCount = 0;
    m_currentMap = 0;
    m_overrides = 0;
    m_actionShow = 0.0f;
    m_previousWheel = 0.0f;
    m_list = new REFTAB(10, 0);
    m_undefinedActions = 0;

    if (!g_actionList)
    {
        g_actionList = new CActionListCommand("actionlist", "Lists all of the defined actions", this);
        g_pSysInterface->RegisterCommand(g_actionList);
        g_actionShow = new CConsoleCommandVar("actionshow",
            "When set, all actions which are activated at a given frame is displayed/printed", &m_actionShow);
        g_pSysInterface->RegisterCommand(g_actionShow);
    }
    else
    {
        g_pSysMem->AddLink(g_actionList);
        g_pSysMem->AddLink(g_actionShow);
    }
    AddActionMap(&ZActionMapDebugOptionsInstance, "DebugOptions", 0);
}

ZInputActions::~ZInputActions()
{
    g_pSysInterface->m_actions->RemoveActionMap("DebugOptions");
    RemoveOverrideList();
    RemoveActionMaps();
    delete m_maps;
    delete[] m_nodes;
    if (m_values)
        delete[] m_values;
    delete m_lookup;
    delete m_list;

    if (g_actionList && g_pSysMem->SubLink(g_actionList))
    {
        if (g_pSysInterface)
            g_pSysInterface->UnregisterCommand(g_actionList);
        delete g_actionList;
        g_actionList = 0;
    }
    if (g_actionShow && g_pSysMem->SubLink(g_actionShow))
    {
        if (g_pSysInterface)
            g_pSysInterface->UnregisterCommand(g_actionShow);
        delete g_actionShow;
        g_actionShow = 0;
        m_actionShow = 0.0f;
    }
}

void ZInputActions::ActivateMap(const char* name)
{
    ZActionMap* map = GetActionMap(name);
    if (map)
        map->ActivateMap();
}

void ZInputActions::DeActivateMap(const char* name)
{
    ZActionMap* map = GetActionMap(name);
    if (map)
        map->DeActivateMap();
}

bool ZInputActions::GetActionMapStatus(const char* name)
{
    ZActionMap* map = GetActionMap(name);
    if (!map)
        return false;
    return map->IsActive();
}

void ZInputActions::ResetActionMap(const char* name)
{
    ZActionMap* map = GetActionMap(name);
    if (map)
        map->Reset();
}

void ZInputActions::ActivateAction(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    if (base)
    {
        base->m_bActive = true;
        if (base->IsBaseType(ZInputActionBase::ACTION))
            static_cast<ZInputAction*>(base->GetParentClass())->m_evaluated = false;
    }
}

void ZInputActions::DeactivateAction(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    if (base)
        base->m_bActive = false;
}

void ZInputActions::ResetAction(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    if (base)
        static_cast<ZInputAction*>(base->GetParentClass())->Reset();
}

void ZInputActions::OverrideActions(REFTAB* overrides)
{
    if (overrides)
    {
        RefRun run;
        overrides->RunInitNxtRef(&run);
        SActionOverride* entry;
        while ((entry = reinterpret_cast<SActionOverride*>(overrides->RunNxtRefPtr(&run))) != 0)
            OverrideAction(entry);
    }
}

static inline unsigned short BindingValue(int code)
{
    return static_cast<unsigned short>(BindingIndex(code));
}

void ZInputActions::OverrideAction(SActionOverride* action)
{
    SActionOverride* entry = 0;
    if (!m_overrides)
        // The override table reserves a whole extra word beyond the
        // packed record, unlike CConfiguration's mapping table.
        m_overrides = new REFTAB(32, (sizeof(SActionOverride) + sizeof(REF) - 1) / sizeof(REF));
    else
    {
        RefRun run;
        m_overrides->RunInitNxtRef(&run);
        SActionOverride* current;
        while ((current = reinterpret_cast<SActionOverride*>(m_overrides->RunNxtRefPtr(&run))) != 0)
        {
            if (current->sActionName == action->sActionName && current->szActionMap == action->szActionMap)
            {
                entry = current;
                break;
            }
        }
    }
    if (!entry)
        // Add returns the payload. This allocation also uses the leading reference word.
        entry = ConstructorCall(reinterpret_cast<SActionOverride*>(m_overrides->Add(0) - 1));
    entry->bUseOriginalActivation = action->bUseOriginalActivation;
    entry->iActionActivation = action->iActionActivation;
    entry->bGroup = action->bGroup;
    entry->bSequence = action->bSequence;
    entry->pInclActionsNodes = action->pInclActionsNodes;
    entry->pExclActionsNodes = action->pExclActionsNodes;
    entry->szActionMap = action->szActionMap;
    if (!action->bGroup && !action->bSequence)
    {
        SInputList* list;
        int i;
        for (i = 0; i < 4; ++i)
        {
            if (action->dwButtonIncl[i] == -1)
                break;
            if (BindingDevice(action->dwButtonIncl[i]) == InputBinding::RawNode)
                entry->dwButtonIncl[i] = BindingValue(action->dwButtonIncl[i]);
            else
            {
                if (BindingDevice(action->dwButtonIncl[i]) == InputBinding::Keyboard)
                    list = GetInputList(KeysInputList);
                else if (BindingDevice(action->dwButtonIncl[i]) == InputBinding::Mouse)
                    list = GetInputList(MouseInputList);
                else if (BindingDevice(action->dwButtonIncl[i]) == InputBinding::GameController)
                    list = GetInputList(GameControllerInputList);
                else
                    return;
                entry->dwButtonIncl[i] = list->GetNodeNr(BindingValue(action->dwButtonIncl[i]));
            }
        }
        for (; i < 4; ++i)
            entry->dwButtonIncl[i] = -1;
        // The exclusion loop tests and writes the inclusive slot for raw node IDs.
        // Unlike the first loop it also falls through on unknown device codes.
        for (i = 0; i < 4; ++i)
        {
            if (action->dwButtonExcl[i] == -1)
                break;
            if (BindingDevice(action->dwButtonIncl[i]) == InputBinding::RawNode)
                entry->dwButtonIncl[i] = BindingValue(action->dwButtonIncl[i]);
            else
            {
                if (BindingDevice(action->dwButtonExcl[i]) == InputBinding::Keyboard)
                    list = GetInputList(KeysInputList);
                else if (BindingDevice(action->dwButtonExcl[i]) == InputBinding::Mouse)
                    list = GetInputList(MouseInputList);
                else if (BindingDevice(action->dwButtonExcl[i]) == InputBinding::GameController)
                    list = GetInputList(GameControllerInputList);
                entry->dwButtonExcl[i] = list->GetNodeNr(BindingValue(action->dwButtonExcl[i]));
            }
        }
        for (; i < 4; ++i)
            entry->dwButtonExcl[i] = -1;
    }
    entry->sActionName = action->sActionName;
    ZInputActionBase* base = GetActionBase(entry->sActionName);
    if (base && base->IsBaseType(ZInputActionBase::ACTION))
        static_cast<ZInputAction*>(base->GetParentClass())->ReInitialize(entry);
}

SActionOverride* ZInputActions::FindOverridden(const char* action, const char* map)
{
    if (m_overrides)
    {
        RefRun run;
        m_overrides->RunInitNxtRef(&run);
        SActionOverride* entry;
        while ((entry = reinterpret_cast<SActionOverride*>(m_overrides->RunNxtRefPtr(&run))) != 0)
        {
            if (!stricmp(entry->sActionName, action) &&
                (!entry->szActionMap || !stricmp(map, entry->szActionMap)))
                return entry;
        }
    }
    return 0;
}

void ZInputActions::RemoveOverrideList()
{
    if (m_overrides)
    {
        RefRun run;
        m_overrides->RunInitNxtRef(&run);
        SActionOverride* entry;
        while ((entry = reinterpret_cast<SActionOverride*>(m_overrides->RunNxtRefPtr(&run))) != 0)
            entry->sActionName = "";
        delete m_overrides;
        m_overrides = 0;
    }
}

void ZInputActions::AddActionMap(ZActionMapDefinition* definition, const char* name, REFTAB* overrides)
{
    ZActionMap* map = GetActionMap(definition);
    if (map)
    {
        ++map->m_references;
        return;
    }
    // This Windows path passes a null override list to the constructor.
    map = new ZActionMap(this, definition, name, 0);
    m_maps->Add(reinterpret_cast<unsigned int>(map));
}

void ZInputActions::RemoveActionMap(ZActionMap* map)
{
    if (--map->m_references == 0)
    {
        m_maps->Remove(reinterpret_cast<unsigned int>(map));
        delete map;
    }
}

void ZInputActions::RemoveActionMap(ZActionMapDefinition* definition)
{
    ZActionMap* map = GetActionMap(definition);
    if (map)
        RemoveActionMap(map);
}

void ZInputActions::RemoveActionMap(const char* name)
{
    ZActionMap* map = GetActionMap(name);
    if (map)
        RemoveActionMap(map);
}

void ZInputActions::RemoveActionMaps()
{
    if (m_maps)
    {
        RefRun run;
        m_maps->RunInitNxtRef(&run);
        ZActionMap* map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        while (run._RunPtr)
        {
            m_maps->RunDelRef(&run);
            delete map;
            map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        }
    }
}

void ZInputActions::HandleDebugOptions()
{
    if (g_pSysInterface->m_debug < 1.0f)
        return;

    if (g_pSysInterface->m_actions->CheckAction("ToggleDebug", 0))
        g_pSysInterface->m_debugInputMode = !g_pSysInterface->m_debugInputMode;
    // SLUS 3b1c58 and 3b1c78 also dispatch the same GetTextSizeY slot.
    if (g_pSysInterface->m_debugInputMode)
        g_pSysInterface->m_currentRender->GetTextSizeY();
    else
        g_pSysInterface->m_currentRender->GetTextSizeY();
}

void ZInputActions::ReadKeyMap()
{
    SInputList* list = GetInputList(KeysInputList);
    int offset = list->lNodeOffset;
    int count = list->lLen;
    for (int i = 0; i != count; ++offset, ++i)
    {
        int key = list->pInputList[i].lVal;
        key = ConvertScanCode(key);
        if (g_pSysInterface->m_scanKeys[key].flags.bKeyDown)
            m_values[offset] = 127;
        else
            m_values[offset] = 0;
        if (g_pSysInterface->m_scanKeys[key].flags.bKeyDownTapActions)
        {
            m_values[offset] = 127;
            g_pSysInterface->m_scanKeys[key].flags.bKeyDownTapActions = false;
        }
    }
}

inline int ZInputActions::ConvertScanCode(int code)
{
    int i = 0;
    if (!g_pSysInterface->m_useDirectInputKeyboard && InputConvertionList[i].lTo <= code)
    {
        for (; InputConvertionList[i].lTo; ++i)
            if (InputConvertionList[i].lTo == code)
                return InputConvertionList[i].lFrom;
    }
    return code;
}

void ZInputActions::ReadMouse()
{
    if (!g_pSysInput)
        return;
    ResetMouseWheelNodes();
    if (!g_pSysInterface->m_useDirectInputMouse)
    {
        RedirectOpenGLMouseButtons();
        return;
    }
    SMouse* mouse = g_pSysInput->GetMouseInput(0);
    if (!mouse)
        return;
    int offset = GetInputList(MouseInputList)->lNodeOffset;
    if (mouse->m_bMouseButtons[0])
        m_values[offset + 0] = 127;
    else
        m_values[offset + 0] = 0;
    if (mouse->m_bMouseButtons[1])
        m_values[offset + 1] = 127;
    else
        m_values[offset + 1] = 0;
    if (mouse->m_bMouseButtons[2])
        m_values[offset + 2] = 127;
    else
        m_values[offset + 2] = 0;

    m_values[offset + 5] = 0;
    m_values[offset + 6] = 0;
    if (0.0f < mouse->m_iMouseWheel)
        m_values[offset + 5] = (char)(mouse->m_iMouseWheel / (int)g_pSysInterface->m_wheelUnitsPerStep);
    else if (mouse->m_iMouseWheel < 0.0f)
        m_values[offset + 6] = (char)-(mouse->m_iMouseWheel / (int)g_pSysInterface->m_wheelUnitsPerStep);

    if (mouse->m_iMouseY > 0.0001220703125f)
        m_values[offset + 7] = (char)mouse->m_iMouseY;
    else
        m_values[offset + 7] = 0;
    if (mouse->m_iMouseY < -0.0001220703125f)
        m_values[offset + 8] = (char)mouse->m_iMouseY;
    else
        m_values[offset + 8] = 0;
    if (mouse->m_iMouseX > 0.0001220703125f)
        m_values[offset + 9] = (char)mouse->m_iMouseX;
    else
        m_values[offset + 9] = 0;
    if (mouse->m_iMouseX < -0.0001220703125f)
        m_values[offset + 10] = (char)mouse->m_iMouseX;
    else
        m_values[offset + 10] = 0;
}

void ZInputActions::ResetMouseWheelNodes()
{
    int offset = GetInputList(MouseInputList)->lNodeOffset;
    ResetNodeState(&m_nodes[offset + 5]);
    ResetNodeState(&m_nodes[offset + 6]);
}

void ZInputActions::ResetNodeState(SInputNode* node)
{
    if (!node->m_bOnOff)
        return;
    node->m_bOnOff = false;
    node->m_cValue = 0;
    for (SNodeStruct* p = node->m_pFirstNode; p; p = p->NextNode())
    {
        if (p->pActionBase->IsBaseType(ZInputActionBase::ACTION))
        {
            ZInputAction* action = (ZInputAction*)p->pActionBase->GetParentClass();
            if (action->m_flagsA & 0x10)
                UnReact(action);
            action->m_value = 0;
            action->m_matchingNodes = 0;
            action->m_flagsA &= ~0x30;
        }
    }
}

void ZInputActions::RedirectOpenGLMouseButtons()
{
    int offset = GetInputList(MouseInputList)->lNodeOffset;
    if (g_pSysInterface->m_scanKeys[LeftButtonScan].flags.bKeyDown)
        m_values[offset + 0] = 127;
    else
        m_values[offset + 0] = 0;
    if (g_pSysInterface->m_scanKeys[RightButtonScan].flags.bKeyDown)
        m_values[offset + 1] = 127;
    else
        m_values[offset + 1] = 0;
    if (g_pSysInterface->m_scanKeys[MiddleButtonScan].flags.bKeyDown)
        m_values[offset + 2] = 127;
    else
        m_values[offset + 2] = 0;

    m_values[offset + 5] = 0;
    m_values[offset + 6] = 0;
    float wheel = m_previousWheel - g_pSysInterface->m_mousePosition[2];
    if (wheel > 1.0f)
        m_values[offset + 6] = (char)(wheel / (int)g_pSysInterface->m_wheelUnitsPerStep);
    else if (wheel < -1.0f)
        m_values[offset + 5] = (char)-(wheel / (int)g_pSysInterface->m_wheelUnitsPerStep);
    m_previousWheel = g_pSysInterface->m_mousePosition[2];
}

void ZInputActions::ReadGameController(unsigned int index, SInput* input)
{
    if (!g_pSysInput || !g_pSysInput->GetGameControllerInput(index))
        return;

    SInputList* list = GetInputList(input);
    int offset = list->lNodeOffset;
    for (int i = offset; i < offset + list->lLen; ++i)
        m_values[i] = 0;
    ZSysInputDeviceBase* device = g_pSysInput->GetDevice(ZSysInputDeviceBase::GAMECONTROL, index);
    if (!device)
        return;

    float axis;
    device->GetStatus(0x10001, &axis);
    if (axis > 0.0001220703125f)
        m_values[offset + 1] = (char)(axis * 127.0f);
    else if (axis < -0.0001220703125f)
        m_values[offset + 0] = (char)(axis * -127.0f);
    device->GetStatus(0x10000, &axis);
    if (axis > 0.0001220703125f)
        m_values[offset + 3] = (char)(axis * 127.0f);
    else if (axis < -0.0001220703125f)
        m_values[offset + 2] = (char)(axis * -127.0f);
    device->GetStatus(0x10004, &axis);
    if (axis > 0.0001220703125f)
        m_values[offset + 5] = (char)(axis * 127.0f);
    else if (axis < -0.0001220703125f)
        m_values[offset + 4] = (char)(axis * -127.0f);
    device->GetStatus(0x10003, &axis);
    if (axis > 0.0001220703125f)
        m_values[offset + 7] = (char)(axis * 127.0f);
    else if (axis < -0.0001220703125f)
        m_values[offset + 6] = (char)(axis * -127.0f);

    for (i = 0; i < 16; ++i)
    {
        float button;
        device->GetStatus(0x20000 + i, &button);
        m_values[offset + i + 8] = (char)(button * 127.0f);
    }
}

void ZInputActions::ReadP5()
{
    if (!g_pSysInterface->m_enableP5 || !g_pSysInput->HasP5())
        return;
    int offset = GetInputList(g_p5Inputs)->lNodeOffset;
    P5InputData* data = g_pSysInput->GetP5Input();
    if (!data)
        return;

    // The P5 input definitions omit sensitivity bytes and the frame counter.
    m_values[offset + 0] = (char)data->position[0];
    m_values[offset + 1] = (char)data->position[1];
    m_values[offset + 2] = (char)data->position[2];
    m_values[offset + 3] = (char)data->delta[0];
    m_values[offset + 4] = (char)data->delta[1];
    m_values[offset + 5] = (char)data->delta[2];
    m_values[offset + 6] = (char)data->yawAbs;
    m_values[offset + 7] = (char)data->pitchAbs;
    m_values[offset + 8] = (char)data->rollAbs;
    m_values[offset + 9] = (char)data->yawRel;
    m_values[offset + 10] = (char)data->pitchRel;
    m_values[offset + 11] = (char)data->rollRel;
    m_values[offset + 12] = (char)data->pressed[0];
    m_values[offset + 13] = (char)data->pressed[1];
    m_values[offset + 14] = (char)data->pressed[2];
    m_values[offset + 15] = (char)data->pressed[3];
    m_values[offset + 16] = (char)data->pressed[4];
    m_values[offset + 17] = (char)data->bent[0];
    m_values[offset + 18] = (char)data->bent[1];
    m_values[offset + 19] = (char)data->bent[2];
    m_values[offset + 20] = (char)data->bent[3];
    m_values[offset + 21] = (char)data->bent[4];
    m_values[offset + 22] = (char)data->buttons[0];
    m_values[offset + 23] = (char)data->buttons[1];
    m_values[offset + 24] = (char)data->buttons[2];
    m_values[offset + 25] = (char)data->buttons[3];
    m_values[offset + 26] = (char)data->clutch;
    m_values[offset + 27] = (char)data->leanLeft;
    m_values[offset + 28] = (char)data->leanRight;
    m_values[offset + 29] = (char)data->leanLeftShoot;
    m_values[offset + 30] = (char)data->leanRightShoot;
    m_values[offset + 31] = (char)data->menuUp;
    m_values[offset + 32] = (char)data->menuDown;
    m_values[offset + 33] = (char)data->menuLeft;
    m_values[offset + 34] = (char)data->menuRight;
    m_values[offset + 35] = (char)data->zoomIn;
    m_values[offset + 36] = (char)data->zoomOut;
    m_values[offset + 37] = (char)data->menuMode;
    m_values[offset + 38] = (char)data->yawLeft;
    m_values[offset + 39] = (char)data->yawRight;
    m_values[offset + 40] = (char)data->pitchUp;
    m_values[offset + 41] = (char)data->pitchDown;
    m_values[offset + 42] = (char)data->action[0];
    m_values[offset + 43] = (char)data->action[1];
    m_values[offset + 44] = (char)data->exclusiveClick[0];
    m_values[offset + 45] = (char)data->exclusiveClick[1];
    m_values[offset + 46] = (char)data->exclusiveClick[2];
    m_values[offset + 47] = (char)data->exclusiveClick[3];
    m_values[offset + 48] = (char)data->exclusiveClick[4];
}

void ZInputActions::Update()
{
    for (unsigned int previous = 0; previous != m_changedCount; ++previous)
    {
        ZInputAction* action = m_changed[previous];
        action->m_wasDown = action->m_down;
        action->m_evaluated = false;
    }
    m_changedCount = 0;
    ReadKeyMap();
    ReadMouse();
    ReadGameController(0, GameControllerInputList);
    ReadGameController(1, GameControllerInputList2);
    ReadGameController(2, GameControllerInputList3);
    ReadGameController(3, GameControllerInputList4);
    ReadP5();

    for (unsigned int i = 0; i != m_nodeCount; ++i)
    {
        char value = m_values[i];
        bool& state = m_nodes[i].m_bOnOff;
        bool on = value != 0;
        if (state != on)
        {
            state = on;
            m_nodes[i].m_cValue = value;
            for (SNodeStruct* p = m_nodes[i].m_pFirstNode; p; p = p->NextNode())
            {
                ZInputActionBase* base = p->pActionBase;
                if (base->IsBaseType(ZInputActionBase::ACTION))
                {
                    ZInputAction* action = static_cast<ZInputAction*>(base->GetParentClass());
                    action->m_value = value;
                    if (p->bWantOnOff == on)
                        ++action->m_matchingNodes;
                    else
                        --action->m_matchingNodes;
                    for (unsigned int j = 0; j != m_changedCount; ++j)
                        if (m_changed[j] == action)
                            break;
                    if (j == m_changedCount)
                        m_changed[m_changedCount++] = action;
                }
                if (base->IsBaseType(ZInputActionBase::SEQUENCE))
                    static_cast<ZInputActionSequence*>(base->GetParentClass())->UpdateSequence(i, value != 0);
            }
        }
        // A node can change magnitude without changing its on/off state.
        if (m_nodes[i].m_cValue != value)
        {
            for (SNodeStruct* p = m_nodes[i].m_pFirstNode; p; p = p->NextNode())
            {
                if (p->pActionBase->IsBaseType(ZInputActionBase::ACTION))
                    static_cast<ZInputAction*>(p->pActionBase->GetParentClass())->m_value = value;
            }
        }
    }

    for (unsigned int k = 0; k != m_changedCount; ++k)
    {
        ZInputAction* action = m_changed[k];
        if (action->m_totalNodes == action->m_matchingNodes)
        {
            if (!action->m_wasDown)
                React(action);
        }
        else if (action->m_wasDown)
            UnReact(action);
    }
    HandleDebugOptions();
}

ZActionMap* ZInputActions::GetActionMap(const char* name)
{
    if (name && m_maps)
    {
        RefRun run;
        m_maps->RunInitNxtRef(&run);
        ZActionMap* map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (map->Name() && !stricmp(name, map->Name()))
                return map;
            map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        }
    }
    return 0;
}

ZActionMap* ZInputActions::GetActionMap(ZActionMapDefinition* definition)
{
    if (m_maps)
    {
        RefRun run;
        m_maps->RunInitNxtRef(&run);
        ZActionMap* map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (map->m_definition == definition)
                return map;
            map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        }
    }
    return 0;
}

ZInputActionBase* ZInputActions::GetActionBase(const char* name)
{
    ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_lookup->GetLowerCase(name));
    if (base)
    {
        if (base->IsBaseType(ZInputActionBase::ACTION))
            m_currentMap = static_cast<ZActionMap*>(base->m_pOwner);
        else if (base->IsBaseType(ZInputActionBase::GROUP))
            m_currentMap = static_cast<ZActionMap*>(base->m_pOwner);
    }
    return base;
}

inline SInput* ZInputActions::GetInputList(char* name)
{
    for (int i = 0; InputLists[i].pInputList; ++i)
        if (!stricmp(InputLists[i].pInputListName, name))
            return InputLists[i].pInputList;
    return 0;
}

SInput* ZInputActions::GetInputList(int index) const
{
    for (int i = 0; InputLists[i].pInputList; ++i)
        if (i == index)
            return InputLists[i].pInputList;
    return 0;
}

void ZInputActions::InitInputLists()
{
    int offset = 0;
    for (int i = 0; InputLists[i].pInputList; ++i)
    {
        InputLists[i].lNodeOffset = offset;
        offset += InputLists[i].lLen;
    }
}

int ZInputActions::CalcNrInputNodes()
{
    int count = 0;
    for (int i = 0; InputLists[i].pInputList; ++i)
        count += InputLists[i].lLen;
    return count;
}

SInputList* ZInputActions::GetInputList(SInput* input)
{
    for (int i = 0; InputLists[i].pInputList; ++i)
        if (input == InputLists[i].pInputList)
            return &InputLists[i];
    return 0;
}

int ZInputActions::GetInputVal(char* name)
{
    for (int i = 0; InputLists[i].pInputList; ++i)
    {
        SInput* list = InputLists[i].pInputList;
        for (int j = 0; list[j].pName; ++j)
            if (!stricmp(list[j].pName, name))
                return list[j].lVal;
    }
    return -1;
}

int ZInputActions::GetInputNode(const char* name)
{
    for (int i = 0; InputLists[i].pInputList; ++i)
    {
        SInput* list = InputLists[i].pInputList;
        for (int j = 0; list[j].pName; ++j)
            if (!stricmp(list[j].pName, name))
                return InputLists[i].lNodeOffset + j;
    }
    return -1;
}

bool ZInputActions::CheckActionDigital(const char* name, void* caller)
{
    if (!CheckAction(name, caller))
        return false;
    return abs(GetActionValue(name)) > 64 ? true : false;
}

float ZInputActions::CheckActionAnalog(const char* name, void* caller)
{
    if (!CheckAction(name, caller))
        return 0.0f;
    return GetActionValue(name) * (1.0f / 127.0f);
}

float ZInputActions::CheckActionAnalog(unsigned int id, void* caller)
{
    if (!CheckAction(id, caller))
        return 0.0f;
    return GetActionValue(id) * (1.0f / 127.0f);
}

bool ZInputActions::CheckAction(const char* name, void* caller)
{
    ZInputActionBase* base = GetActionBase(name);
    return CheckAction(reinterpret_cast<unsigned int>(base), 0);
}

bool ZInputActions::CheckAction(ZInputActionGroup* group, void* caller)
{
    if (!group->IsActive())
        return false;
    return group->CheckGroup();
}

bool ZInputActions::CheckActionCheat(const char* name, void* caller)
{
    if (!g_pSysInterface->m_enableCheats)
        return false;
    ZInputActionBase* base = GetActionBase(name);
    return CheckAction(reinterpret_cast<unsigned int>(base), 0);
}

bool ZInputActions::CheckActionCheat(unsigned int id, void* caller)
{
    if (!g_pSysInterface->m_enableCheats)
        return false;
    return CheckAction(id, 0);
}

unsigned int ZInputActions::GetActionID(const char* name)
{
    return reinterpret_cast<unsigned int>(GetActionBase(name));
}

#pragma optimize("y", off)
// The null-caller paths in these two overloads save the return address
// directly in the argument slot. Both require the frame pointer.
#define ACTION_CALLER() \
    __asm push dword ptr [ebp + 4] \
    __asm pop caller

bool ZInputActions::CheckAction(unsigned int id, void* caller)
{
    bool result = false;
    ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(id);
    if (base)
    {
        if (!caller)
        {
            ACTION_CALLER()
        }
        if (base->IsBaseType(ZInputActionBase::ACTION))
        {
            ZInputAction* action = static_cast<ZInputAction*>(base->GetParentClass());
            if (action->m_unbound)
                return false;
            if (!action->IsActive())
                return false;
            result = CheckAction(action, caller);
        }
        else if (base->IsBaseType(ZInputActionBase::GROUP))
        {
            ZInputActionGroup* group = static_cast<ZInputActionGroup*>(base->GetParentClass());
            result = CheckAction(group, caller);
        }
        else if (base->IsBaseType(ZInputActionBase::SEQUENCE))
        {
            ZInputActionSequence* sequence = static_cast<ZInputActionSequence*>(base->GetParentClass());
            result = sequence->CheckSequence();
        }
    }
    return result;
}

bool ZInputActions::CheckAction(ZInputAction* action, void* caller)
{
    if (!caller)
    {
        ACTION_CALLER()
    }
    if (!action)
        return false;
    if (m_disableCount)
        return false;
    return action->CheckAction();
}

#undef ACTION_CALLER

#pragma optimize("", on)

void ZInputActions::PrintActionDebugInfo(char* name)
{
    GetActionBase(name);
}

char ZInputActions::GetActionValue(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    return GetActionValue(reinterpret_cast<unsigned int>(base));
}

char ZInputActions::GetActionValue(unsigned int id)
{
    return ActionValue(id);
}

void ZInputActions::React(ZInputAction* action)
{
    if (!(action->m_flagsA & 0x10) && action->m_bActive)
    {
        action->m_flagsA = (action->m_flagsA & ~0x40) | 0x10;
        action->m_pressed[1] = action->m_pressed[0];
        action->m_pressed[0] = g_pSysInterface->m_time;
    }
}

void ZInputActions::UnReact(ZInputAction* action)
{
    if ((action->m_flagsA & 0x10) && action->m_bActive)
    {
        action->m_flagsA &= ~0x50;
        action->m_released[1] = action->m_released[0];
        action->m_released[0] = g_pSysInterface->m_time;
    }
}

inline void ZInputActions::ActionUndefinedWarning(const char* name)
{
    if (!name)
        return;

    if (!m_undefinedActions)
        m_undefinedActions = new REFTAB(10, 0);
    if (m_undefinedActions)
    {
        RefRun it;
        REH2_FOR_EACH_REF(m_undefinedActions, it, ref)
        {
            if (!stricmp(name, reinterpret_cast<const char*>(ref)))
                return;
        }
    }
    m_undefinedActions->Add(reinterpret_cast<REF>(name));
}

void ZInputActions::EnableActions()
{
    --m_disableCount;
}

void ZInputActions::DisableActions()
{
    ++m_disableCount;
}

void ZInputActions::MakeActionExclusiveOwnerOfNodes(const char* name, bool value)
{
    ZInputActionBase* base = GetActionBase(name);
    if (base->IsBaseType(ZInputActionBase::ACTION))
    {
        ZInputAction* action = static_cast<ZInputAction*>(base->GetParentClass());
        action->MakeActionExclusiveOwnerOfNodes(value);
    }
    else if (base->IsBaseType(ZInputActionBase::GROUP))
    {
        ModuleDebugBreak();
        ZInputActionGroup* group = static_cast<ZInputActionGroup*>(base->GetParentClass());
        if (group->m_pActions)
        {
            RefRun it;
            group->m_pActions->RunInitNxtRef(&it);
            for (unsigned int ref = group->m_pActions->RunNxtRef(&it); it._RunPtr;
                 ref = group->m_pActions->RunNxtRef(&it))
                GetActionBase(reinterpret_cast<const char*>(ref));
        }
    }
}

inline void ZInputActions::SetActionIgnoreLockOnSave(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    if (base && base->IsBaseType(ZInputActionBase::ACTION))
        static_cast<ZInputAction*>(base->GetParentClass())->m_ignoreLockOnSave = true;
    else
    {
        ZActionMap* map = GetActionMap(name);
        if (map)
            map->m_ignoreLockOnSave = true;
    }
}

void ZInputActions::ClearLockedNodes(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    if (base->IsBaseType(ZInputActionBase::MAP))
        static_cast<ZActionMap*>(base->GetParentClass())->ClearLockedNodes();
    else if (base->IsBaseType(ZInputActionBase::ACTION))
        static_cast<ZInputAction*>(base->GetParentClass())->m_lockStack = 0;
}

SInput* ZInputActions::NodeFromIndex(unsigned int node) const
{
    unsigned int device = BindingDevice(node);
    int index = BindingIndex(node);
    if (device == InputBinding::RawNode)
    {
        for (int i = 0; ; ++i)
        {
            SInput* list = GetInputList(i);
            if (!list)
                return 0;
            for (int j = 0; list[j].pName; ++j)
                if (index-- == 0)
                    return &list[j];
            --index;
        }
    }

    // As in ExtractInputFromNode, device-specific codes assume a recognized tag.
    SInput* list;
    if (device == InputBinding::Keyboard)
        list = g_pSysInterface->m_actions->GetInputList(0);
    else if (device == InputBinding::Mouse)
        list = g_pSysInterface->m_actions->GetInputList(1);
    else if (device == InputBinding::GameController)
        list = g_pSysInterface->m_actions->GetInputList(2);
    for (int i = 0; list[i].pName; ++i)
        if (index-- == 0)
            return &list[i];
    return 0;
}

SNodeStruct* ZInputActions::CreateNode()
{
    if (m_poolCount == 512)
        ModuleDebugBreak();
    for (int i = 0; i < 512; ++i)
    {
        SNodeStruct* node = &m_pool[i];
        if (!node->pActionBase && !node->pNext)
        {
            ++m_poolCount;
            return &m_pool[i];
        }
    }
    return 0;
}

void ZInputAction::MakeActionExclusiveOwnerOfNodes(bool value)
{
    if (!m_nodeIndices)
        return;
    RefRun it;
    REH2_FOR_EACH_REF(m_nodeIndices, it, index)
    {
        SNodeStruct* node = GetActionMap()->m_input->m_nodes[index].m_pFirstNode;
        for (; node; node = node->NextNode())
        {
            ZInputActionBase* base = node->pActionBase;
            if (base->IsBaseType(ACTION))
            {
                ZInputAction* action = static_cast<ZInputAction*>(base->GetParentClass());
                if (action != this)
                {
                    if (value)
                        action->m_lockStack = (action->m_lockStack << 1) | 1;
                    else
                        action->m_lockStack >>= 1;
                }
                else
                {
                    if (value)
                        action->m_lockStack <<= 1;
                    else
                        action->m_lockStack >>= 1;
                }
            }
        }
    }
}

void ZInputActions::GetActiveActions(REFTAB* actions)
{
    if (m_maps)
    {
        RefRun maps;
        m_maps->RunInitNxtRef(&maps);
        ZActionMap* map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&maps));
        while (maps._RunPtr)
        {
            if (map->m_actions)
            {
                RefRun run;
                map->m_actions->RunInitNxtRef(&run);
                unsigned int id = map->m_actions->RunNxtRef(&run);
                while (run._RunPtr)
                {
                    ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(id);
                    if (base->IsBaseType(ZInputActionBase::ACTION))
                    {
                        if (static_cast<ZInputAction*>(base->GetParentClass())->CheckAction())
                            actions->Add(id);
                    }
                    else if (base->IsBaseType(ZInputActionBase::GROUP))
                    {
                        if (static_cast<ZInputActionGroup*>(base->GetParentClass())->CheckGroup())
                            actions->Add(id);
                    }
                    id = map->m_actions->RunNxtRef(&run);
                }
            }
            map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&maps));
        }
    }
}

char* ZInputActions::ParseActionString(char** text)
{
    char* name = *text;
    if (*name && *name != '0')
    {
        while (**text && **text != '+')
            ++*text;
        if (**text == '+')
        {
            **text = 0;
            ++*text;
        }
        return name;
    }
    return 0;
}

bool ZInputActions::Save(ZSaveGame* save)
{
    if (m_maps)
    {
        RefRun run;
        m_maps->RunInitNxtRef(&run);
        ZActionMap* map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        while (run._RunPtr)
        {
            map->Save(save);
            map = reinterpret_cast<ZActionMap*>(m_maps->RunNxtRef(&run));
        }
    }
    SActionSaveInfo info;
    info.m_eSaveType = SActionSaveInfo::ENOTHING;
    info.m_szActionMapName[0] = 0;
    info.m_szActionName[0] = 0;
    info.m_iStatus = 0;
    save->Add(&info, sizeof(info));
    return true;
}

bool ZInputActions::Load(ZLoadGame* load)
{
    SActionSaveInfo info;
    memset(&info, 0, sizeof(info));
    load->Get(&info, sizeof(info));
    while (info.m_eSaveType != SActionSaveInfo::ENOTHING)
    {
        ZActionMap* map = GetActionMap(info.m_szActionMapName);
        if (map)
        {
            if (info.m_eSaveType == SActionSaveInfo::EMAPDISABLED)
                map->DeActivateMap();
            else if (info.m_eSaveType == SActionSaveInfo::EACTIONLOCKED)
            {
                ZInputActionBase* base = map->GetActionBase(info.m_szActionName);
                static_cast<ZInputAction*>(base->GetParentClass())->m_lockStack = info.m_iStatus;
            }
        }
        load->Get(&info, sizeof(info));
    }
    return true;
}

MYSTR ZInputActions::GetButtonName(unsigned int code) const
{
    if (code == -1)
        return "";
    int index = BindingValue(code);
    int device = BindingDevice(code);
    if (device == InputBinding::RawNode)
    {
        for (int i = 0; InputLists[i].pInputListName; ++i)
        {
            if (index < InputLists[i].lLen)
            {
                device = i;
                break;
            }
            index -= InputLists[i].lLen;
        }
    }
    SInput* input = &InputLists[device].pInputList[index];
    switch (device)
    {
    case InputBinding::Keyboard:
    {
        int key = input->lVal;
        for (SInputConvertionList* scan = InputConvertionList; scan->lFrom; ++scan)
        {
            if (key == scan->lTo)
            {
                key = scan->lFrom;
                break;
            }
        }
        if (g_pSysInterface->m_useDirectInputKeyboard && key == 0xb8)
            key = 0x138;
        return g_pSysInterface->GetKeyName(key);
    }
    case InputBinding::Mouse:
    {
        char button[32];
        g_pSysInterface->BeforeFormat()->SPrintF(button, "Button%d", index + 1);
        return g_pSysInterface->m_engine->m_pLocaleResources->GetResourceText(
            "AllLevels/Buttons/MouseButtons", button);
    }
    case InputBinding::GameController:
    case 3:
    case 4:
    case 5:
        return input->szDisplayName;
    }
    return "";
}

ZActionMap* ZInputActionBase::GetActionMap()
{
    if (m_pOwner)
    {
        if (m_pOwner->IsBaseType(MAP))
            return static_cast<ZActionMap*>(m_pOwner);
        if (m_pOwner->IsBaseType(GROUP))
            return static_cast<ZActionMap*>(m_pOwner->m_pOwner);
    }
    return 0;
}

ZInputActionGroup* ZInputActionBase::GetActionGroup()
{
    if (!m_pOwner)
        return 0;
    if (IsBaseType(GROUP))
        return static_cast<ZInputActionGroup*>(this);
    if (IsBaseType(MAP))
        return 0;
    if (IsBaseType(ACTION))
        return m_pOwner->IsBaseType(GROUP) ? static_cast<ZInputActionGroup*>(m_pOwner) : 0;
    return 0;
}

bool ZInputActionBase::IsActive()
{
    if (!m_bActive)
        return false;
    if (IsBaseType(MAP))
        return m_bActive;
    return m_bActive & m_pOwner->IsActive();
}

ZActionMap::ZActionMap(ZInputActions* input, ZActionMapDefinition* definition, const char* name, REFTAB* overrides)
    : ZInputActionBase(MAP)
{
    SetParentClass(this);
    m_isDebug = definition->IsDebug();
    m_input = input;
    m_references = 1;
    m_definition = definition;
    m_pName = 0;
    m_ignoreLockOnSave = false;
    m_bActive = true;
    int count = 0;
    m_unknown_0027 = 0;
    if (name)
    {
        m_pName = new char[strlen(name) + 1];
        strcpy(m_pName, name);
    }
    SInputActionDefinition* actions = definition->GetActionDefinitions();
    while (actions[count].pActionName)
        count++;
    m_actions = new REFTAB(8, 0);
    if (count)
    {
        input->m_actionCount += count;
        if (!overrides)
            ZActionMap::AddActionsInMap(count, actions);
        else
            ZActionMap::AddActionsInMap(count, actions, overrides);
    }
}

ZActionMap::~ZActionMap()
{
    if (m_pName)
        delete[] m_pName;
    RemoveActions();
    delete m_actions;
    if (m_input->m_currentMap == this)
        m_input->m_currentMap = 0;
}

void ZActionMap::ActivateMap()
{
    m_bActive = true;
}

void ZActionMap::DeActivateMap()
{
    m_bActive = false;
}

void ZActionMap::Reset()
{
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (base && base->IsBaseType(ACTION))
                static_cast<ZInputAction*>(base->GetParentClass())->Reset();
            base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        }
    }
}

void ZActionMap::ClearLockedNodes()
{
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (base && base->IsBaseType(ACTION))
                static_cast<ZInputAction*>(base->GetParentClass())->m_lockStack = 0;
            base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        }
    }
}

void ZActionMap::AddActionsInMap(int count, SInputActionDefinition* actions)
{
    bool changed = false;
    REFTAB* groups = new REFTAB(2, 0);
    for (int i = 0; i != count; ++i)
    {
        SInputActionDefinition* entry = &actions[i];
        SActionOverride* action = m_input->FindOverridden(entry->pActionName, m_pName);
        if (action)
        {
            if (action->bUseOriginalActivation)
                action->iActionActivation = entry->iActionActivation;
            if ((entry->iOptions & ActionOption::Group) && !action->bGroup)
            {
                changed = true;
                groups->Add(reinterpret_cast<unsigned int>(entry->pInclActionsNodes));
            }
            AddAction(action);
        }
        else
            AddAction(entry);
    }
    if (changed && groups)
    {
        RefRun run;
        groups->RunInitNxtRef(&run);
        char* names = reinterpret_cast<char*>(groups->RunNxtRef(&run));
        while (run._RunPtr)
        {
            char buffer[128];
            strcpy(buffer, names);
            char* next = buffer;
            char* name;
            while ((name = m_input->ParseActionString(&next)) != 0)
            {
                ZInputActionBase* base = m_input->GetActionBase(name);
                if (base)
                    base->m_bActive = false;
            }
            names = reinterpret_cast<char*>(groups->RunNxtRef(&run));
        }
    }
    delete groups;
}

void ZActionMap::AddActionsInMap(int count, SInputActionDefinition* actions, REFTAB* overrides)
{
    ModuleDebugBreak();
}

// Only ZInputAction has a vptr before its base. Use the adjusted base
// address for both lookups and list entries.
static inline unsigned int ActionID(ZInputActionBase* action)
{
    return reinterpret_cast<unsigned int>(action);
}

ZInputActionBase* ZActionMap::AddAction(SInputActionDefinition* action)
{
    ZInputActionBase* result = GetActionBase(action->pActionName);
    if (result)
    {
        ModuleDebugBreak();
        return 0;
    }
    if (action->iOptions & ActionOption::Group)
    {
        ZInputActionGroup* value = new ZInputActionGroup(this, action);
        m_actions->Add(ActionID(value));
        m_input->m_lookup->SetLowerCase(action->pActionName, ActionID(value));
        result = value;
    }
    else if (action->iOptions & ActionOption::Sequence)
    {
        ZInputActionSequence* value = new ZInputActionSequence(this, action);
        m_actions->Add(ActionID(value));
        m_input->m_lookup->SetLowerCase(action->pActionName, ActionID(value));
        result = value;
    }
    else
    {
        ZInputAction* value = new ZInputAction(this, action);
        m_actions->Add(ActionID(value));
        m_input->m_lookup->SetLowerCase(action->pActionName, ActionID(value));
        result = value;
    }
    return result;
}

ZInputActionBase* ZActionMap::AddAction(SActionOverride* action)
{
    ZInputActionBase* result = GetActionBase(action->sActionName);
    if (result)
        return 0;
    if (action->bGroup)
    {
        ZInputActionGroup* value = new ZInputActionGroup(this, action);
        m_actions->Add(ActionID(value));
        m_input->m_lookup->SetLowerCase(action->sActionName, ActionID(value));
        result = value;
    }
    else if (action->bSequence)
    {
        ZInputActionSequence* value = new ZInputActionSequence(this, action);
        m_actions->Add(ActionID(value));
        m_input->m_lookup->SetLowerCase(action->sActionName, ActionID(value));
        result = value;
    }
    else
    {
        ZInputAction* value = new ZInputAction(this, action);
        m_actions->Add(ActionID(value));
        m_input->m_lookup->SetLowerCase(action->sActionName, ActionID(value));
        result = value;
    }
    return result;
}

void ZActionMap::RemoveActions()
{
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            m_input->m_lookup->RemoveLowerCase(base->Name());
            if (base->IsBaseType(ACTION))
                delete static_cast<ZInputAction*>(base->GetParentClass());
            else if (base->IsBaseType(GROUP))
                delete static_cast<ZInputActionGroup*>(base->GetParentClass());
            else if (base->IsBaseType(SEQUENCE))
                delete static_cast<ZInputActionSequence*>(base->GetParentClass());
            base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        }
    }
}

ZInputActionBase* ZActionMap::GetActionBase(const char* name)
{
    if (name && m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (base && base->Name() && !strcmp(name, base->Name()))
                return base;
            base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        }
    }
    return 0;
}

unsigned int ZActionMap::GetActionID(const char* name)
{
    return reinterpret_cast<unsigned int>(GetActionBase(name));
}

bool ZActionMap::CheckAction(const char* name)
{
    bool result = false;
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (base && !stricmp(name, base->m_pName))
            {
                if (base->IsBaseType(GROUP))
                {
                    ZInputActionGroup* value = static_cast<ZInputActionGroup*>(base->GetParentClass());
                    result = m_input->CheckAction(value, 0);
                }
                else if (base->IsBaseType(ACTION))
                {
                    ZInputAction* value = static_cast<ZInputAction*>(base->GetParentClass());
                    result = m_input->CheckAction(value, 0);
                }
                break;
            }
            base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        }
    }
    return result;
}

char ZActionMap::GetActionValue(const char* name)
{
    ZInputActionBase* base = GetActionBase(name);
    return GetActionValue(reinterpret_cast<unsigned int>(base));
}

char ZActionMap::GetActionValue(unsigned int id)
{
    return ActionValue(id);
}

bool ZActionMap::Save(ZSaveGame* save)
{
    if (!m_bActive)
    {
        SActionSaveInfo info;
        info.m_eSaveType = SActionSaveInfo::EMAPDISABLED;
        strcpy(info.m_szActionMapName, Name());
        info.m_szActionName[0] = 0;
        info.m_iStatus = 0;
        save->Add(&info, sizeof(info));
    }
    if (m_ignoreLockOnSave)
    {
        m_ignoreLockOnSave = false;
        return true;
    }
    if (m_actions)
    {
        RefRun run;
        m_actions->RunInitNxtRef(&run);
        ZInputActionBase* base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (base->GetBaseType() == ACTION)
                static_cast<ZInputAction*>(base->GetParentClass())->Save(save);
            base = reinterpret_cast<ZInputActionBase*>(m_actions->RunNxtRef(&run));
        }
    }
    return true;
}

inline bool ZActionMap::Load(SActionSaveInfo*)
{
    return false;
}

// Preserve the repeated MYSTR conversion in the override path.
template<class T>
static inline void CopyActionName(char*& output, const T& name)
{
    if ((char*)name)
    {
        output = new char[strlen(name) + 1];
        strcpy(output, name);
    }
}

ZInputActionGroup::ZInputActionGroup(ZActionMap* owner, SInputActionDefinition* definition)
    : ZInputActionBase(GROUP)
{
    CopyActionName(m_pName, definition->pActionName);
    m_bActive = true;
    m_pOwner = owner;
    m_pActions = new REFTAB(2, 0);
    m_cValue = 0;
    AddActionsToGroup(definition);
}

ZInputActionGroup::ZInputActionGroup(ZActionMap* owner, SActionOverride* action)
    : ZInputActionBase(GROUP)
{
    ModuleDebugBreak();
    SetParentClass(this);
    CopyActionName(m_pName, action->sActionName);
    m_pOwner = owner;
    m_pActions = new REFTAB(2, 0);
    m_cValue = 0;
    m_bActive = true;
}

ZInputActionGroup::~ZInputActionGroup()
{
    if (m_pName)
        delete[] m_pName;
    if (m_pActions)
    {
        RefRun run;
        m_pActions->RunInitNxtRef(&run);
        char* name = reinterpret_cast<char*>(m_pActions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            if (name)
                delete[] name;
            name = reinterpret_cast<char*>(m_pActions->RunNxtRef(&run));
        }
        delete m_pActions;
    }
}

void ZInputActionGroup::AddActionsToGroup(SInputActionDefinition* definition)
{
    char buffer[128];
    char* cursor = buffer;
    if (strlen(definition->pInclActionsNodes) > sizeof(buffer))
        ModuleDebugBreak();
    strcpy(buffer, definition->pInclActionsNodes);
    char* name = GetActionMap()->m_input->ParseActionString(&cursor);
    while (name)
    {
        char* copy = new char[strlen(name) + 1];
        strcpy(copy, name);
        m_pActions->Add((unsigned int)copy);
        name = GetActionMap()->m_input->ParseActionString(&cursor);
    }
}

inline void ZInputActionGroup::AddActionsToGroup(SActionOverride* action)
{
    ZInputAction* input = new ZInputAction(this, action);
    m_pActions->Add(reinterpret_cast<unsigned int>(input));
}

bool ZInputActionGroup::CheckGroup()
{
    bool result = false;
    if (m_pActions)
    {
        RefRun run;
        m_pActions->RunInitNxtRef(&run);
        const char* name = reinterpret_cast<char*>(m_pActions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            ZInputActionBase* base = GetActionMap()->m_input->GetActionBase(name);
            if (base->IsBaseType(ACTION))
                result |= g_pSysInterface->m_actions->CheckAction(
                    static_cast<ZInputAction*>(base->GetParentClass()), 0);
            name = reinterpret_cast<char*>(m_pActions->RunNxtRef(&run));
        }
    }
    return result;
}

char ZInputActionGroup::GetActionValue()
{
    char result = 0;
    ZInputActions* input = GetActionMap()->m_input;
    if (m_pActions)
    {
        RefRun run;
        m_pActions->RunInitNxtRef(&run);
        const char* name = reinterpret_cast<char*>(m_pActions->RunNxtRef(&run));
        while (run._RunPtr)
        {
            char value = input->GetActionValue(name);
            if (value > result)
                result = value;
            name = reinterpret_cast<char*>(m_pActions->RunNxtRef(&run));
        }
    }
    return result;
}

ZInputActionSequence::ZInputActionSequence(ZActionMap* owner, SInputActionDefinition* definition)
    : ZInputActionBase(SEQUENCE)
{
    PreInitialize(owner);
    CopyActionName(m_pName, definition->pActionName);
    ParseActionSequenceString(definition->pInclActionsNodes);
}

ZInputActionSequence::ZInputActionSequence(ZActionMap* owner, SActionOverride* action)
    : ZInputActionBase(SEQUENCE)
{
    PreInitialize(owner);
    CopyActionName(m_pName, action->sActionName);
    ParseActionSequenceString(action->pInclActionsNodes);
}

ZInputActionSequence::~ZInputActionSequence()
{
    FreeSequenceNodes();
    if (m_pName)
        delete[] m_pName;
}

void ZInputActionSequence::PreInitialize(ZInputActionBase* owner)
{
    m_pOwner = owner;
    SetParentClass(this);
    m_pSequence = 0;
    m_pName = 0;
    m_iSequenceCount = 0;
    m_bOk = false;
    m_fUpdateTime = TIMETYPE();
}

void ZInputActionSequence::ParseActionSequenceString(char* text)
{
    if (text)
    {
        MYSTR buffer;
        char* name = buffer;
        strcpy(buffer, text);
        char* next = strchr(name, '>');
        while (next)
        {
            *next = 0;
            AddSequenceNode(name);
            name = next + 1;
            next = strchr(name, '>');
        }
        if (*name)
            AddSequenceNode(name);
    }
}

void ZInputActionSequence::AddSequenceNode(char* name)
{
    int node = GetActionMap()->m_input->GetInputNode(name);
    if (node == -1 || GetActionMap()->m_input->m_nodeCount <= node)
        return;
    if (!m_pSequence)
        // The stride in words equals the size of the node in bytes.
        m_pSequence = new REFTAB(2, sizeof(SSequenceNode) - 1);
    // REFTAB::Add points just beyond the four-byte reference slot.
    SSequenceNode* entry = (SSequenceNode*)(m_pSequence->Add(0) - 1);
    entry->m_iNode = node;
    entry->m_bOn = false;
    GetActionMap()->m_input->m_nodes[node].AddNode()->pActionBase = this;
}

void ZInputActionSequence::UpdateSequence(unsigned int node, bool on)
{
    if (!m_pSequence)
        return;
    if (m_iSequenceCount < m_pSequence->Count())
    {
        if (g_pSysInterface->m_time.secs == m_fUpdateTime.secs)
            return;
        m_bOk = false;
        if (g_pSysInterface->m_time.secs - m_fUpdateTime.secs > 5 * 1024)
        {
            ((SSequenceNode*)m_pSequence->GetRefPtrNr(m_iSequenceCount))->m_bOn = false;
            m_iSequenceCount = 0;
        }

        SSequenceNode* current = (SSequenceNode*)m_pSequence->GetRefPtrNr(m_iSequenceCount);
        if (current->m_iNode == node)
        {
            if (!current->m_bOn && on)
                current->m_bOn = true;
            else if (current->m_bOn && !on)
            {
                current->m_bOn = false;
                ++m_iSequenceCount;
                if (m_iSequenceCount >= m_pSequence->Count())
                {
                    m_bOk = true;
                    m_iSequenceCount = 0;
                }
            }
            else
            {
                current->m_bOn = false;
                m_iSequenceCount = 0;
            }
            m_fUpdateTime = g_pSysInterface->m_time;
        }
        else
            m_iSequenceCount = 0;
    }
    else
        m_iSequenceCount = 0;
}

bool ZInputActionSequence::CheckSequence()
{
    bool ok = m_bOk;
    m_bOk = false;
    return ok;
}

static inline bool MatchesInputNode(SNodeStruct* node, ZInputActionBase::eBaseType type, void* parent)
{
    return node->pActionBase->IsBaseType(type) && node->pActionBase->GetParentClass() == parent;
}

static inline SNodeStruct* UnlinkInputNode(SInputNode* input, SNodeStruct* prev, SNodeStruct* node)
{
    SNodeStruct* next = node->NextNode();
    if (prev)
        prev->pNext = next;
    else
        input->m_pFirstNode = next;
    return next;
}

void ZInputActionSequence::FreeSequenceNodes()
{
    if (m_pSequence)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_pSequence, run, index)
        {
            SInputNode* input = &GetActionMap()->m_input->m_nodes[index];
            SNodeStruct* prev = 0;
            SNodeStruct* node = input->m_pFirstNode;
            while (node)
            {
                if (MatchesInputNode(node, SEQUENCE, this))
                    node = UnlinkInputNode(input, prev, node);
                else
                {
                    prev = node;
                    node = node->NextNode();
                }
            }
        }
    }
    // The Windows sequence path unlinks matching nodes without returning
    // them to the action pool. FreeActionNodes also clears each record.
    if (m_pSequence)
    {
        delete m_pSequence;
        m_pSequence = 0;
    }
}

ZInputAction::ZInputAction(ZInputActionBase* owner, SInputActionDefinition* definition)
    : ZInputActionBase(ACTION)
{
    SetParentClass(this);
    m_ownsName = false;
    PreInitialize(owner);
    if (definition->pActionName)
        m_pName = definition->pActionName;
    if (!definition->pInclusive && !definition->pExclusive &&
        !definition->pInclActionsNodes && !definition->pExclActionsNodes)
    {
        m_unbound = true;
        return;
    }
    m_unbound = false;
    if (definition->iOptions & ActionOption::DebugKey)
        m_debugKey = true;
    if (definition->iOptions & ActionOption::AllowDuringDebug)
        m_allowDuringDebug = true;
    else
        m_allowDuringDebug = false;
    m_activation = definition->iActionActivation;
    if (definition->pInclActionsNodes)
        DependOnActionsNodes(definition->pInclActionsNodes, true);
    if (definition->pExclActionsNodes)
        DependOnActionsNodes(definition->pExclActionsNodes, false);
    if (definition->pInclusive)
        AddNodes(definition->pInclusive, true);
    if (definition->pExclusive)
        AddNodes(definition->pExclusive, false);
}

ZInputAction::ZInputAction(ZInputActionBase* owner, SActionOverride* action)
    : ZInputActionBase(ACTION)
{
    SetParentClass(this);
    m_ownsName = true;
    PreInitialize(owner);
    CopyActionName(m_pName, action->sActionName);
    if (action->dwButtonIncl[0] == -1 && action->dwButtonExcl[0] == -1 &&
        !action->pInclActionsNodes && !action->pExclActionsNodes)
        m_unbound = true;
    else
        m_unbound = false;
    m_allowDuringDebug = false;
    m_activation = action->iActionActivation;
    m_dependencies = 0;
    if (action->pInclActionsNodes)
        DependOnActionsNodes(action->pInclActionsNodes, true);
    if (action->pExclActionsNodes)
        DependOnActionsNodes(action->pExclActionsNodes, false);
    if (action->dwButtonIncl[0] != -1)
        AddNodes(action->dwButtonIncl, true);
    if (action->dwButtonExcl[0] != -1)
        AddNodes(action->dwButtonExcl, false);
}

ZInputAction::~ZInputAction()
{
    FreeActionDependencies();
    FreeActionNodes();
    if (m_ownsName && m_pName)
        delete[] m_pName;
}

void ZInputAction::FreeActionNodes()
{
    if (m_nodeIndices)
    {
        RefRun run;
        REH2_FOR_EACH_REF(m_nodeIndices, run, index)
        {
            SInputNode* input = &GetActionMap()->m_input->m_nodes[index];
            SNodeStruct* prev = 0;
            SNodeStruct* node = input->m_pFirstNode;
            while (node)
            {
                if (MatchesInputNode(node, ACTION, this))
                {
                    SNodeStruct* removed = node;
                    node = UnlinkInputNode(input, prev, node);
                    removed->pNext = 0;
                    removed->pActionBase = 0;
                    removed->bWantOnOff = false;
                    --GetActionMap()->m_input->m_poolCount;
                }
                else
                {
                    prev = node;
                    node = node->NextNode();
                }
            }
        }
    }
    delete m_nodeIndices;
    m_nodeIndices = 0;
}

void ZInputAction::FreeActionDependencies()
{
    if (m_dependencies)
    {
        RefRun run;
        m_dependencies->RunInitNxtRef(&run);
        SActionDependActionNodes* dependency;
        while ((dependency = reinterpret_cast<SActionDependActionNodes*>(m_dependencies->RunNxtRefPtr(&run))) != 0)
        {
            if (dependency->m_pActionName)
                delete[] dependency->m_pActionName;
        }
        delete m_dependencies;
        m_dependencies = 0;
    }
}

void ZInputAction::DependOnActionNodes(char* name, bool on)
{
    if (!m_dependencies)
        m_dependencies = new REFTAB(2, (sizeof(SActionDependActionNodes) - 1) / sizeof(REF));
    SActionDependActionNodes* dependency =
        (SActionDependActionNodes*)(m_dependencies->Add(0) - 1);
    dependency->m_pActionName = new char[strlen(name) + 1];
    strcpy(dependency->m_pActionName, name);
    dependency->m_bOnOff = on;
    dependency->m_pActionBase = 0;
}

// A leading "0" disables the whole list. Replace plus separators only for
// the call that consumes each name, then advance past any spaces.
static inline void BindActionNodes(ZInputAction* action, char* names, bool on, bool dependency)
{
    if (!names)
        return;

    char* copy = new char[strlen(names) + 1];
    strcpy(copy, names);
    int i = 0;
    while (copy[i] == ' ')
        ++i;
    if (copy[i] != '0')
    {
        char* name = copy + i;
        while (copy[i])
        {
            char* next = name;
            while (*next && *next != '+')
                next = copy + ++i;
            char separator = copy[i];
            copy[i] = 0;
            if (dependency)
                action->DependOnActionNodes(name, on);
            else
                action->AddNode(name, on);
            copy[i] = separator;
            if (separator == '+')
                ++i;
            while (copy[i] == ' ')
                ++i;
            name = copy + i;
        }
    }
    delete[] copy;
}

void ZInputAction::DependOnActionsNodes(char* names, bool on)
{
    BindActionNodes(this, names, on, true);
}

// Packed bits at +0x43. Names follow CConfigReader::ExtractMappingActivation.
enum
{
    kFastTap = 0x01,
    kRelease = 0x02,
    kDoubleTap = 0x04,
    kClickHold = 0x08,
    kHold = 0x10,
    kHoldDown = 0x20,
    kPress = 0x40,
    kPressLatched = 0x80
};

void ZInputAction::PreInitialize(ZInputActionBase* owner)
{
    m_pOwner = owner;
    m_pName = 0;
    m_totalNodes = 0;
    m_matchingNodes = 0;
    m_flagsA &= ~0x30;
    m_nodeIndices = new REFTAB(2, 0);
    m_flagsA &= ~1;
    m_dependencies = 0;
    m_released[0] = TIMETYPE(1048575);
    m_released[1] = TIMETYPE(1048575);
    m_pressed[0] = TIMETYPE(-1048575);
    m_pressed[1] = TIMETYPE(-1048575);
    m_lockStack = 0;
    m_debugKey = false;
    m_time = TIMETYPE();
    m_flagsA &= 0x3f;
    m_flagsB &= kFastTap;
    m_ignoreLockOnSave = false;
    m_activation = ActionActivation::None;
    m_unknown_001d = 0;
    m_deviceNodes = 0;
    m_bActive = true;
}

void ZInputAction::ReInitialize(SActionOverride* action)
{
    FreeActionDependencies();
    FreeActionNodes();
    m_nodeIndices = new REFTAB(2, 0);
    m_totalNodes = 0;
    m_dependencies = 0;
    m_matchingNodes = 0;
    m_lockStack = 0;
    if (!action->bUseOriginalActivation)
        m_activation = action->iActionActivation;
    if (action->dwButtonIncl[0] == -1 && action->dwButtonExcl[0] == -1 &&
        !action->pInclActionsNodes && !action->pExclActionsNodes)
        m_unbound = true;
    else
        m_unbound = false;
    m_dependencies = 0;
    if (action->pInclActionsNodes)
        DependOnActionsNodes(action->pInclActionsNodes, true);
    if (action->pExclActionsNodes)
        DependOnActionsNodes(action->pExclActionsNodes, false);
    if (action->dwButtonIncl[0] != -1)
        AddNodes(action->dwButtonIncl, true);
    if (action->dwButtonExcl[0] != -1)
        AddNodes(action->dwButtonExcl, false);
}

char* ZInputAction::GetKeyName(int index)
{
    int offset = 0;
    for (int i = 0; InputLists[i].pInputList; ++i)
    {
        if (index - offset < InputLists[i].lLen)
            return InputLists[i].pInputList[index - offset].pName;
        offset += InputLists[i].lLen;
    }
    return 0;
}

bool ZInputAction::DependOK()
{
    if (m_dependencies)
    {
        RefRun run;
        m_dependencies->RunInitNxtRef(&run);
        SActionDependActionNodes* dependency;
        while ((dependency = (SActionDependActionNodes*)m_dependencies->RunNxtRefPtr(&run)) != 0)
        {
            if (dependency->m_bOnOff)
            {
                ZInputActionBase* base = GetActionMap()->GetActionBase(dependency->m_pActionName);
                if (!base)
                    base = GetActionMap()->m_input->GetActionBase(dependency->m_pActionName);
                if (base->IsBaseType(ACTION))
                {
                    if (!static_cast<ZInputAction*>(base)->CheckAction())
                        return false;
                    if (base->IsBaseType(ACTION))
                    {
                        ZInputAction* action = (ZInputAction*)base->GetParentClass();
                        if (action && !(action->m_flagsA & 0x10))
                            return false;
                    }
                }
            }
            else
            {
                ZInputActionBase* base = GetActionMap()->GetActionBase(dependency->m_pActionName);
                if (!base)
                    base = GetActionMap()->m_input->GetActionBase(dependency->m_pActionName);
                if (base && base->IsBaseType(ACTION) && static_cast<ZInputAction*>(base)->CheckAction())
                    return false;
            }
        }
    }
    return true;
}

void ZInputAction::AddNode(int index, bool on)
{
    if (GetActionMap()->m_input->m_nodeCount > static_cast<unsigned int>(index))
    {
        SNodeStruct* node = GetActionMap()->m_input->m_nodes[index].AddNode();
        node->pActionBase = this;
        node->bWantOnOff = on;
        if (on == GetActionMap()->m_input->m_nodes[index].m_bOnOff)
            ++m_matchingNodes;
        m_nodeIndices->Add(index);
        if (m_matchingNodes != ++m_totalNodes)
            m_flagsA &= ~0x10;
    }
}

void ZInputAction::AddNode(char* name, bool on)
{
    int index = GetActionMap()->m_input->GetInputNode(name);
    if (index != -1)
        AddNode(index, on);
    else
        ModuleDebugBreak();
}

void ZInputAction::AddNodes(char* names, bool on)
{
    BindActionNodes(this, names, on, false);
}

void ZInputAction::AddNodes(int* nodes, bool on)
{
    for (int i = 0; i < 4; ++i)
    {
        if (nodes[i] == -1)
            break;
        AddNode(nodes[i], on);
    }
}

// The earlier EXE and SLUS retain this separate device-record path.
// The threshold follows SLUS. Retail retains the separate index path.
struct SDeviceNodeStuct
{
    ZSysInputDeviceBase* m_pDevice;
    unsigned int m_iDeviceNodeIndex;
    bool m_bWantOnOff;
};

inline void ZInputAction::UpdateAction()
{
    if (!m_deviceNodes)
        return;

    m_wasDown = m_down;
    m_evaluated = false;
    RefRun it;
    REH2_FOR_EACH_REF_PTR(m_deviceNodes, it, ref)
    {
        SDeviceNodeStuct* node = reinterpret_cast<SDeviceNodeStuct*>(ref);
        float value = node->m_pDevice->GetNodeValue(node->m_iDeviceNodeIndex);
        if ((fast_fabs(value) > 1.0f / 8192.0f) == node->m_bWantOnOff)
            ++m_matchingNodes;
        else
            --m_matchingNodes;
    }
}

bool ZInputAction::CheckAction()
{
    if (m_unbound)
        return false;
    if (m_debugKey)
    {
        if (!g_pSysInterface->m_engine->IsPureWorldFile())
            return false;
    }
    else
    {
        if (g_pSysInterface->m_debugInputMode && !m_allowDuringDebug)
            return false;
        if (g_pSysInterface->m_engine->IsPureWorldFile())
            return false;
    }
    if (m_lockStack & 1)
        return false;
    if (!m_bActive)
        return false;
    UpdateActionBooleans();

    if (m_activation == ActionActivation::Press)
    {
        if ((m_flagsB & kPress) && DependOK())
            return true;
        return false;
    }
    if (m_activation == ActionActivation::Tap)
    {
        if (m_justPressed && DependOK())
            return true;
        return false;
    }
    if (m_activation == ActionActivation::FastTap)
    {
        if ((m_flagsB & kFastTap) && DependOK())
            return true;
        return false;
    }
    if (m_activation == ActionActivation::Release)
    {
        if (m_flagsB & kRelease)
            return DependOK();
        return false;
    }
    if (m_activation == ActionActivation::DoubleTap)
    {
        if (m_flagsB & kDoubleTap)
            return DependOK();
        return false;
    }
    if (m_activation == ActionActivation::ClickHold && (m_flagsB & kClickHold))
        return DependOK();
    if (m_activation == ActionActivation::HoldDown)
    {
        if (m_flagsB & kHoldDown)
            return DependOK();
        return false;
    }
    if (m_activation == ActionActivation::Hold && (m_flagsB & kHold))
        return DependOK();
    if (!m_nodeIndices->Count())
        return DependOK();
    bool result = (m_activation != ActionActivation::ClickHold) & (m_activation != ActionActivation::Hold) & DependOK() & m_down;
    return result;
}

void ZInputAction::UpdateActionBooleans()
{
    float pressAge = AsSeconds(g_pSysInterface->m_time - m_pressed[0]);
    float releaseAge = AsSeconds(g_pSysInterface->m_time - m_released[0]);
    // Both builds double the press age and add one eighth of a tick to the release age.
    if (pressAge * 2.0f > 1048575.0f && releaseAge + 0.0001220703125f < 0.0f)
    {
        m_flagsA &= 0x7f;
        m_flagsB &= kClickHold;
        return;
    }
    if (m_down && pressAge > 0.15f)
    {
        if (m_pressed[0].secs - m_time.secs < 153)
            m_flagsB = (m_flagsB & ~kHoldDown) | kClickHold;
        else
            m_flagsB = (m_flagsB & ~kClickHold) | kHoldDown;
    }
    else
    {
        if (!m_down)
            m_flagsB &= ~kHoldDown;
        m_flagsB &= ~kClickHold;
    }

    if (m_down)
    {
        if (!(m_flagsB & kPressLatched))
            m_flagsB |= kPress | kPressLatched;
        else
            m_flagsB &= ~kPress;
    }
    else
        m_flagsB &= ~(kPress | kPressLatched);
    if (m_down)
        m_flagsB |= kHold;
    else
        m_flagsB &= ~kHold;

    if (m_evaluated)
    {
        if ((m_flagsB & kFastTap) && g_pSysInterface->m_time.secs != m_time.secs)
            m_flagsB &= ~kFastTap;
        return;
    }

    m_evaluated = true;
    float previousDuration = AsSeconds(m_released[1] - m_pressed[1]);
    float gap = AsSeconds(m_pressed[0] - m_released[1]);
    float duration = AsSeconds(m_released[0] - m_pressed[0]);
    if (m_down && !m_wasDown)
        m_flagsA |= 0x80;
    else
        m_flagsA &= ~0x80;
    if (!m_down && duration < 0.15f && releaseAge < 0.15f && !(m_flagsB & kFastTap))
    {
        m_flagsB |= kFastTap;
        m_time = g_pSysInterface->m_time;
    }
    else
        m_flagsB &= ~kFastTap;

    if (!m_down && duration < 0.15f && gap < 0.15f &&
        previousDuration < 0.15f && releaseAge < 0.15f)
        m_flagsB |= kDoubleTap;
    else
        m_flagsB &= ~kDoubleTap;
    if (!m_down && m_wasDown)
        m_flagsB |= kRelease;
    else
        m_flagsB &= ~kRelease;
}

void ZInputAction::Reset()
{
    m_time = TIMETYPE();
    m_flagsA &= 0x2f;
    m_flagsB &= kFastTap;
}

bool ZInputAction::Save(ZSaveGame* save)
{
    SActionSaveInfo info;
    if (!m_lockStack)
        return false;
    if (m_ignoreLockOnSave)
    {
        m_ignoreLockOnSave = false;
        return false;
    }
    info.m_eSaveType = SActionSaveInfo::EACTIONLOCKED;
    strcpy(info.m_szActionMapName, GetActionMap()->Name());
    strcpy(info.m_szActionName, Name());
    info.m_iStatus = m_lockStack;
    save->Add(&info, sizeof(info));
    return true;
}

SInputNode::SInputNode()
{
    m_pFirstNode = 0;
    m_bOnOff = false;
}

int SInputList::GetNodeNr(int value)
{
    for (int i = 0; i != lLen; ++i)
        if (pInputList[i].lVal == value)
            return lNodeOffset + i;
    return -1;
}

#ifndef REH2_ACTIONS_H
#define REH2_ACTIONS_H

#include "engine/timetype.h"

// PS2 descriptor 1751, types 457 and 464.
struct SInput
{
    char* pName;
    unsigned int lVal;
    char* szDisplayName;
};

struct SInputList
{
    int lNodeOffset;
    char* pInputListName;
    SInput* pInputList;
    int lLen;
    int GetNodeNr(int value);
};

extern SInputList InputLists[];
extern SInput KeysInputList[];
extern SInput MouseInputList[];
extern SInput GameControllerInputList[];
extern SInput GameControllerInputList2[];
extern SInput GameControllerInputList3[];
extern SInput GameControllerInputList4[];
extern SInput g_p5Inputs[]; // Windows only, name provisional.

// SLUS spelling. ConvertScanCode searches lTo and returns lFrom.
struct SInputConvertionList
{
    int lFrom;
    int lTo;
};

extern SInputConvertionList InputConvertionList[];

class REFTAB;
class ZInputActions;
class CFastLookup2;
class MYSTR;
class ZInputActionBase;
class ZInputAction;
class ZInputActionGroup;
class ZActionMap;
class ZActionMapDefinition;
class ZSaveGame;
class ZLoadGame;
struct SDeviceNodeStuct;
struct SActionOverride;
struct SInputActionDefinition
{
    char* pActionName;
    int iActionActivation;
    char* pInclusive;
    char* pExclusive;
    char* pInclActionsNodes;
    char* pExclActionsNodes;
    int iOptions;
};

// Descriptor 1751 records the names and inheritance. Use the one-byte
// Windows bool and packed offsets throughout the action hierarchy.
#pragma pack(push, 1)
struct SNodeStruct
{
    ZInputActionBase* pActionBase;
    bool bWantOnOff;
    SNodeStruct* pNext;

    SNodeStruct* NextNode();
};

struct SActionDependActionNodes
{
    char* m_pActionName;
    ZInputActionBase* m_pActionBase;
    bool m_bOnOff;
};

struct SInputNode
{
    SInputNode();
    ~SInputNode();
    SNodeStruct* AddNode();

    ZInputActions* m_pOwner;
    SNodeStruct* m_pFirstNode;
    bool m_bOnOff;
    char m_cValue;
};

struct SActionSaveInfo
{
    enum eType { ENOTHING, EACTIONLOCKED, EMAPDISABLED };
    eType m_eSaveType;
    char m_szActionMapName[124];
    char m_szActionName[124];
    int m_iStatus;
};

class ZInputActionBase
{
public:
    enum eBaseType { ACTION, GROUP, SEQUENCE, MAP };
    explicit ZInputActionBase(eBaseType type)
    {
        SetActionBaseType(type);
        m_pName = 0;
        m_pOwner = 0;
        SetParentClass(this);
    }
    void SetActionBaseType(eBaseType type) { m_eActionBaseType = type; }
    void SetParentClass(void* parent) { m_pParentClass = parent; }
    bool IsBaseType(eBaseType type) { return m_eActionBaseType == type; }
    eBaseType GetBaseType() { return m_eActionBaseType; }
    void* GetParentClass() const { return m_pParentClass; }
    char* Name() const { return m_pName; }
    ZActionMap* GetActionMap();
    ZInputActionGroup* GetActionGroup();
    bool IsActive();

private:
    eBaseType m_eActionBaseType;
    void* m_pParentClass;

public:
    char* m_pName;
    ZInputActionBase* m_pOwner;
    bool m_bActive;
};

class ZInputActionGroup : public ZInputActionBase
{
public:
    ZInputActionGroup(ZActionMap* owner, SInputActionDefinition* definition);
    ZInputActionGroup(ZActionMap* owner, SActionOverride* action);
    ~ZInputActionGroup();
    bool CheckGroup();
    char GetActionValue();

    REFTAB* m_pActions;
    char m_cValue;

private:
    void AddActionsToGroup(SInputActionDefinition* definition);
    void AddActionsToGroup(SActionOverride* action);
};

class ZInputActionSequence : public ZInputActionBase
{
public:
    ZInputActionSequence(ZActionMap* owner, SInputActionDefinition* definition);
    ZInputActionSequence(ZActionMap* owner, SActionOverride* action);
    ~ZInputActionSequence();
    void ParseActionSequenceString(char* text);
    void AddSequenceNode(char* name);
    void UpdateSequence(unsigned int node, bool on);
    bool CheckSequence();
    void PreInitialize(ZInputActionBase* owner);
    void FreeSequenceNodes();

private:
    struct SSequenceNode
    {
        unsigned int m_iNode;
        bool m_bOn;
    };

    REFTAB* m_pSequence;
    int m_iSequenceCount;
    bool m_bOk;
    TIMETYPE m_fUpdateTime;
};

// Only the observed Windows fields are named. The flag meanings and
// signatures of unimplemented slots are still provisional.
class ZInputAction : public ZInputActionBase
{
public:
    ZInputAction(ZInputActionBase* owner, SInputActionDefinition* definition);
    ZInputAction(ZInputActionBase* owner, SActionOverride* action);
    ~ZInputAction();
    void PreInitialize(ZInputActionBase* owner);
    void ReInitialize(SActionOverride* action);
    char* GetKeyName(int index);
    bool DependOK();
    void DependOnActionNodes(char* name, bool on);
    void DependOnActionsNodes(char* names, bool on);
    void FreeActionNodes();
    void FreeActionDependencies();
    void UpdateAction();
    bool CheckAction();
    void UpdateActionBooleans();
    void Reset();
    virtual void AddNode(int node, bool on);
    virtual void AddNode(char* node, bool on);
    virtual void AddNodes(char* nodes, bool on);
    virtual void AddNodes(int* nodes, bool on);
    virtual void MakeActionExclusiveOwnerOfNodes(bool value);
    virtual void SetActive(bool active) { m_bActive = active; }
    bool Save(ZSaveGame* save);

    int m_matchingNodes;
    // The low bit records the current exclusive-owner lock.
    int m_lockStack;
    int m_unknown_001d;
    REFTAB* m_deviceNodes; // SDeviceNodeStuct records, inferred from the earlier EXE and SLUS.
    REFTAB* m_nodeIndices;
    int m_totalNodes;
    // The pair of default constructors repeats separately for presses and releases.
    TIMETYPE m_released[2];
    TIMETYPE m_pressed[2];
    TIMETYPE m_time;
    char m_value;
    union
    {
        unsigned char m_flagsA;
        struct
        {
            unsigned char : 1;
            bool m_ownsName : 1;
            bool m_unbound : 1;
            bool m_allowDuringDebug : 1;
            bool m_down : 1;
            bool m_wasDown : 1;
            bool m_evaluated : 1;
            bool m_justPressed : 1;
        };
    };
    unsigned char m_flagsB;
    bool m_ignoreLockOnSave;
    int m_activation;
    int m_options;
    bool m_debugKey;
    REFTAB* m_dependencies;
};

class ZActionMapDefinition
{
public:
    virtual SInputActionDefinition* GetActionDefinitions() = 0;
    virtual bool IsDebug() = 0;
};

class ZActionMap : public ZInputActionBase
{
public:
    ZActionMap(ZInputActions* input, ZActionMapDefinition* definition, const char* name, REFTAB* overrides);
    ~ZActionMap();
    virtual void AddActionsInMap(int count, SInputActionDefinition* actions);
    virtual void AddActionsInMap(int count, SInputActionDefinition* actions, REFTAB* overrides);
    virtual ZInputActionBase* AddAction(SInputActionDefinition* action);
    virtual ZInputActionBase* AddAction(SActionOverride* action);
    virtual void RemoveActions();
    virtual ZInputActionBase* GetActionBase(const char* name);
    virtual unsigned int GetActionID(const char* name);
    virtual bool CheckAction(const char* name);
    virtual char GetActionValue(const char* name);
    virtual char GetActionValue(unsigned int id);
    virtual void ActivateMap();
    virtual void DeActivateMap();
    void Reset();
    void ClearLockedNodes();
    bool Save(ZSaveGame* save);
    bool Load(SActionSaveInfo* info);

    ZInputActions* m_input;
    ZActionMapDefinition* m_definition;
    REFTAB* m_actions;
    int m_references;
    bool m_isDebug;
    bool m_ignoreLockOnSave;
    int m_unknown_0027;
};

class ZInputActions
{
public:
    ZInputActions();
    ~ZInputActions();

    virtual void OverrideActions(REFTAB* overrides);
    virtual void OverrideAction(SActionOverride* action);
    virtual SActionOverride* FindOverridden(const char* action, const char* map);
    virtual void AddActionMap(ZActionMapDefinition* definition, const char* name, REFTAB* overrides);
    virtual void RemoveActionMap(ZActionMapDefinition* definition);
    virtual void RemoveActionMap(const char* name);
    virtual void RemoveActionMap(ZActionMap* map);
    virtual void RemoveActionMaps();
    virtual bool CheckActionDigital(const char* name, void* caller);
    virtual float CheckActionAnalog(const char* name, void* caller);
    virtual float CheckActionAnalog(unsigned int id, void* caller);
    virtual bool CheckAction(const char* name, void* caller);
    virtual bool CheckAction(ZInputAction* action, void* caller);
    virtual bool CheckAction(ZInputActionGroup* group, void* caller);
    virtual bool CheckAction(unsigned int id, void* caller);
    virtual bool CheckActionCheat(unsigned int id, void* caller);
    virtual bool CheckActionCheat(const char* name, void* caller);
    virtual unsigned int GetActionID(const char* name);
    virtual void GetActiveActions(REFTAB* actions);
    virtual void Update();
    virtual ZInputActionBase* GetActionBase(const char* name);
    virtual ZActionMap* GetActionMap(const char* name);
    virtual ZActionMap* GetActionMap(ZActionMapDefinition* definition);
    virtual int GetInputNode(const char* name);
    virtual void EnableActions();
    virtual void DisableActions();
    virtual void ActivateMap(const char* name);
    virtual void DeActivateMap(const char* name);
    virtual bool GetActionMapStatus(const char* name);
    virtual SInput* GetInputList(int index) const;
    virtual char GetActionValue(const char* name);
    virtual char GetActionValue(unsigned int id);
    virtual int ConvertScanCode(int code);
    virtual void PrintActionDebugInfo(char* name);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);

    SNodeStruct* CreateNode();
    void ResetActionMap(const char* name);
    void ActivateAction(const char* name);
    void DeactivateAction(const char* name);
    void ResetAction(const char* name);
    void MakeActionExclusiveOwnerOfNodes(const char* name, bool value);
    void SetActionIgnoreLockOnSave(const char* name);
    void ClearLockedNodes(const char* name);
    char* ParseActionString(char** text);
    void InitInputLists();
    int CalcNrInputNodes();
    int GetInputVal(char* name);
    SInput* GetInputList(char* name);
    SInputList* GetInputList(SInput* input);
    SInput* NodeFromIndex(unsigned int node) const;
    void React(ZInputAction* action);
    void UnReact(ZInputAction* action);
    void ActionUndefinedWarning(const char* name);
    void RemoveOverrideList();
    void HandleDebugOptions();
    void ReadKeyMap();
    void ReadMouse();
    void ResetMouseWheelNodes();
    void ResetNodeState(SInputNode* node);
    void RedirectOpenGLMouseButtons();
    void ReadGameController(unsigned int index, SInput* input);
    void ReadP5();
    MYSTR GetButtonName(unsigned int code) const;
    // Accessor names inferred from the Windows button assignment menu.
    unsigned int GetNodeCount() const { return m_nodeCount; }
    const char* GetNodeValues() const { return m_values; }

private:
    SInputNode* m_nodes;
    unsigned int m_actionCount;
    float m_actionShow;
    SNodeStruct m_pool[512];
    int m_poolCount;
    friend class ZInputAction;
    friend class ZInputActionSequence;
    friend struct SInputNode;
    int m_disableCount;
    unsigned int m_nodeCount;
    REFTAB* m_maps;
    unsigned int m_changedCount;
    ZInputAction* m_changed[64];
    char* m_values;
    float m_previousDeltaZ;
    int m_unknown_132c;
    int m_unknown_1330;
    float m_previousWheel;
    CFastLookup2* m_lookup;
    ZActionMap* m_currentMap;
    REFTAB* m_overrides;
    REFTAB* m_list;
    REFTAB* m_undefinedActions;
    friend class ZActionMap;
    friend class CActionListCommand;
};
#pragma pack(pop)

#endif

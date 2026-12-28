#ifndef REH2_ZGEOM_H
#define REH2_ZGEOM_H

#include "engine/ref.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath_types.h"
#include "engine/classinfo.h"

struct COLI;
struct STempStripsUniqueId;
struct SInputAction;
struct SInputActionDefinition;
class REFTAB;
class ZEventBase;

#pragma pack(push, 1)
struct Process_t;

class CSdlDataExchange;
class DBLK;

class ZGEOM;

class CHUNKFILE;

struct TextureAnim
{
    V1 _lSpeed;
    V1 _lStartTime;
    int _lFrameNr;
    char* _pName;
    REFTAB* _pTextureRefs;
};

class CEVTIMER
{
public:
    explicit CEVTIMER(ZGEOM* owner);
    REF m_rTimerEvent;
    ZGEOM* m_pGeom;
};

struct ExGeomData
{
    struct SScriptControl
    {
        struct SScriptProcess
        {
            SScriptProcess() : m_lKey(0), m_pScript(0), m_pName(0), m_pImport(0) {}
            ~SScriptProcess();

            int m_lKey;
            Process_t* m_pScript;
            char* m_pName;
            CSdlDataExchange* m_pImport;
        };

        SScriptControl() : m_iNumScriptsAttached(0), pSP(0) {}
        ~SScriptControl()
        {
            if (pSP)
            {
                delete pSP;
                pSP = 0;
            }
        }

        int m_iNumScriptsAttached;
        SScriptProcess* pSP;
    };

    ExGeomData() : m_types(0), m_events(0), chunk(0),
                   timer(0), textureAnims(0), m_flags(0), script(0) {}
    virtual void clearAttachedScripts();

    unsigned int m_types;
    REFTAB* m_events;
    CHUNKFILE* chunk;
    CEVTIMER* timer;
    REFTAB* textureAnims;
    unsigned int m_flags;
    SScriptControl* script;
};
#pragma pack(pop)

// Partial Windows layout. The transform slots agree in the ZGATE and
// ZBoid tables and the PS2 ZGEOM table. Other slots remain provisional.
#pragma pack(push, 1)
class ZGEOM
{
public:
    // Provisional editor display flags. DrawHelpers tests the matrix bit.
    enum
    {
        Displayed = 1,
        DisplayMatrix = 2,
        DisplayBounds = 4,
        Selected = 8,
        Frozen = 0x10,
        CustomDraw = 0x20,
        DisplayOptions = DisplayMatrix | DisplayBounds | Selected
    };

    ZGEOM(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base);
    static void* operator new(unsigned int size);
    static void operator delete(void* data);
    static void operator delete[](void* data);
    static void* operator new(unsigned int size, void* extra);
    static void operator delete(void* data, void* extra);
    virtual void CalcCenSize() = 0;
    virtual void CopyTextureAnims(const ZGEOM* source);
    virtual void FreeTextureAnims();
    virtual bool RequestCustomDraw();
    virtual void SaveCleanup(bool bBeforeSave);
    virtual bool Save(ZSaveGame* pSaveGame);
    virtual bool Load(ZLoadGame* pLoadGame);
    virtual void Load2();
    virtual void Load3() {}
    virtual ZGEOM* Parent() const;
    virtual void Activate(bool active);
    virtual void MakeInactive();
    virtual void MakeActive();
    virtual void DeactivateEvents(bool flag);
    virtual void ActivateEvents();
    virtual eGlobalTreeType GetBoundTreeType();
    virtual void CameraMessages(bool enable);
    virtual void CreateExData();
    virtual void FreeExData();
    virtual void CopyExData(const ZGEOM* source);
    virtual CHUNKFILE* GetChunkData(int name) const;
    virtual void RecurGetNext(const ZBaseGeom** p) const;
    virtual void SetTextureAnimFrame(const char* name, int frame);
    virtual void ResetTextureAnim(const char* name);
    virtual void AddTextureAnim(const char* name, REFTAB* frames);
    virtual bool DisableParentBoundAdjust();
    virtual void ExpandBounds(float* matrix, float* center, float* size, ZBaseGeom* geom);
    virtual void SetName(const char* name);
    virtual void SetMat(const float* matrix);
    virtual void SetPos(const float* position);
    virtual void SetMatPos(const float* matrix, const float* position);
    virtual void SetRootPos(const float* position);
    virtual void SetRootTM(const float* matrix, const float* position);
    virtual void GetRootTM(float* matrix, float* position) const;
    virtual void GetRootPoint(float* value) const;
    virtual void GetRootVect(float* value) const;
    virtual void GetLocalPoint(float* value) const;
    virtual void GetLocalVect(float* value) const;
    virtual void GetLocalMatPos(float* matrix, float* position) const;
    virtual void GetRootMatPos(float* matrix, float* position) const;
    virtual void GetLocalMat(float* matrix) const;
    virtual void GetRootMat(float* matrix) const;

    virtual void GetMatPul(float* matrix, float* start, float* end, float factor) const;
    virtual void GetPosPul(float* position, float* start, float* end, float factor) const;
    virtual bool GetMatPosPul(float* matrix, float* position, float* startMat, float* endMat,
                              float* startPos, float* endPos, float factor) const;
    virtual CEVTIMER* GetEVTimer() const;
    virtual void Display(bool OnOff);
    virtual void Select(bool OnOff);
    virtual void Hide(bool bHide);
    virtual void Reserved0C4();
    virtual void HideRecursive(bool bHide);
    virtual void Freeze(bool OnOff);
    virtual void DispBound(bool OnOff);
    virtual bool HasOwnerDraw() { return false; }
    virtual void OwnerDraw(ZBaseGeom* owner, unsigned int id, ZRender* render, ZCAMERA* camera,
        const float* matrix, const float* position, const void* data) {}
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void DrawHelpers(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void CopyEvents(const ZGEOM* source);
    virtual ZEventBase* FindEvent(const char* name) const;
    virtual ZEventBase* GetEventData(char* name);
    virtual ZEventBase* AddEvent(const char*, int);
    virtual ZEventBase* AddEventRunTime(const char*, int);
    virtual ZEventBase* EnableClassCall(unsigned int mask, int flags);
    virtual void DisableClassCall(unsigned int flags);
    virtual void SetClassTimerInterval(float interval);
    virtual void AddEventToTypeLists(ZEventBase*, int);
    virtual void RemoveEventFromTypeLists(ZEventBase*, bool);
    virtual int CallEvents(int event, void* data, int value, ZGEOM* sender);
    void ChangeEventActivity(bool active, bool flag);
    void SetEventDisabled(const char* name, int disabled);
    virtual void DisableEvent(const char* name);
    virtual void EnableEvent(const char* name);
    virtual void SendCommand(ZGEOM*, unsigned short, void*);
    virtual void SendCommand(unsigned int, unsigned short, void*);
    virtual void SendCommand(unsigned short, void*, ZGEOM*);
    virtual void SendCommandRecursive(unsigned short, void*, ZGEOM*);
    virtual void SendCommandRecursive(unsigned int, unsigned short, void*);
    virtual void EditorCommand(unsigned short command, void* data);
    virtual void SetEventsDataBlock(DBLK* block);
    virtual void FreeEvents();
    virtual void FreeEvent(ZEventBase*);
    virtual void FreeEvent(char*);
    virtual void RemoveEventFromList(ZEventBase*);
    virtual void RegisterInstance(unsigned int) {}
    virtual void ClassInit();
    virtual void ClassInit2();
    virtual void ClassDisplay();
    virtual void ClassFrameUpdate();
    virtual void ClassTimeUpdate();
    virtual int ClassCommand(unsigned short command, void* data);
    void ScriptCommand(const char* command, void* data);
    void ScriptCommand(unsigned short command, void* data);
    virtual void ClassPushPopScene(bool);
    virtual bool ChkLineColi(COLI* coli, bool flag);
    virtual bool ChkFaceLineColi(const COLI* line, const STempStripsUniqueId* id);
    virtual bool CheckPointInside(const float* point, float margin) const;
    virtual bool CheckPointInsideBound(const float* point);
    virtual bool CheckBoxInside(const float* matrix, const float* center, const float* size);
    virtual float GetPointInsideDistance(const float* point);
    virtual float GetPointBoundDistance(const float* point);
    virtual float GetAngleToObject(unsigned int ref) const;
    virtual float GetAngleToPos(float* position) const;
    virtual float GetBoundSpheresDistance(ZGEOM* other);
    virtual void Reserved18C();
    virtual void Zvmtmul(float* value) const;
    virtual void Zvmmul(float* value) const;
    virtual void PushState() {}
    virtual void PopState() {}
    virtual bool DuplicateData(ZGEOM* copy, DBLK* block);
    virtual ZGEOM* Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive);
    virtual ZGEOM* DuplicateInit(ZGROUP* parent, const float* matrix, const float* position, DBLK* block, char* name, char* type, bool recursive);
    virtual ZGEOM* DuplicateToResource(ZGROUP* parent, unsigned int id, DBLK* block, char* name, bool recursive);
    virtual ZGEOM* DuplicateToResourceInit(ZGROUP* parent, unsigned int id, const float* matrix, const float* position, DBLK* block, char* name, bool recursive);
    virtual bool InitAll();
    virtual void CopyDataBlock(DBLK* block);
    virtual void CopyData(const ZGEOM* source);
    virtual void CalcTotalNameRecur(MYSTR& name, bool full) const;
    virtual MYSTR CalcTotalName(bool full) const;
    virtual MYSTR CalcTotalNameShort(bool full) const;
    virtual bool IsDerivedFrom(unsigned int type) const;
    virtual void GetMembers(REFTAB* members, int mask);
    virtual void CheckEventInit();
    virtual void AddActionMap(SInputActionDefinition*, char*);
    virtual void RemoveActionMap(char*);
    virtual bool CheckAction(int, void*);
    virtual bool CheckAction(char*, void*);
    virtual bool CheckAction(SInputAction*, void*);
    virtual int GetActionID(char* name);
    // The Windows return type of both null getters is provisional.
    virtual SInputAction* GetActionPtr(int);
    virtual SInputAction* GetActionPtr(char*);
    virtual void PrintStatus(int indent, int flags) const;
    virtual ~ZGEOM();

    const char* m_name;
    ZBaseGeom* m_pBaseGeom;
    ZGEOMCLASSINFO* m_classInfo;
    ExGeomData* m_events;
    unsigned int m_control;
};
#pragma pack(pop)

#endif

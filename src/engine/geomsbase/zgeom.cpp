#include "engine/geomsbase/exgeomflags.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/timetype_math.inl"
#include "engine/system/module_debug.h"
#include "engine/system/uprintf.h"
#include "engine/zstdlib/chunk.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "baseevent.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/system/newwithref.h"
#include "engine/SDL_Engine/Glacier/scriptdll.h"
#include "zgroup.h"
#include "zroom.h"
#include "zparticle.h"
#include "engine/ScriptInterfaces/scriptfactory.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/drawing/zcollisionbase.h"
#include "engine/drawing/renderbasedll.h"
#include "engine/drawing/zprimcontrolbase.h"
#include "engine/zstdlib/treecommon.h"
#include "engine/zstdlib/extpolymath.h"
#include "zgeom_init.h"
#include <string.h>

__declspec(dllexport) ZGEOMCLASSINFO ZGEOM_ClassInfo("ZGEOM", sizeof(ZGEOM), 0, 0x0, 0, 0, 0);

CEVTIMER::CEVTIMER(ZGEOM* owner)
    : m_rTimerEvent(0), m_pGeom(owner)
{
}

bool ZGEOM::RequestCustomDraw()
{
    return (m_control & CustomDraw) ? true : false;
}

void ZGEOM::Activate(bool active)
{
    if (active)
        ActivateEvents();
    else
        DeactivateEvents(true);
}

void ZGEOM::MakeInactive()
{
    m_pBaseGeom->MakeInactive();
}

void ZGEOM::MakeActive()
{
    m_pBaseGeom->MakeActive();
}

inline void ZGEOM::ChangeEventActivity(bool active, bool flag)
{
    if (!m_pBaseGeom->ChkEvents())
        return;
    REFTAB* events = m_events->m_events;
    if (events)
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        for (unsigned int ref = m_events->m_events->RunNxtRef(&it); it._RunPtr;
             ref = m_events->m_events->RunNxtRef(&it))
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
            if (!event)
                m_events->m_events->RunDelRef(&it);
            else if (active)
                AddEventToTypeLists(event, event->m_priority);
            else
                RemoveEventFromTypeLists(event, flag);
        }
    }
}

void ZGEOM::DeactivateEvents(bool flag)
{
    ChangeEventActivity(false, flag);
}

void ZGEOM::ActivateEvents()
{
    ChangeEventActivity(true, false);
}

void ZGEOM::CameraMessages(bool enable)
{
    if (enable)
    {
        if (!m_events)
            CreateExData();
        m_events->m_flags |= ExGeomFlag::CameraMessages;
    }
    else if (m_events)
        m_events->m_flags &= ~ExGeomFlag::CameraMessages;
}

void ZGEOM::RecurGetNext(const ZBaseGeom** p) const
{
    *p = 0;
}

CEVTIMER* ZGEOM::GetEVTimer() const
{
    return m_events ? m_events->timer : 0;
}

ZGEOM::ZGEOM(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
{
    base->m_pExtraGeom = this;
    m_pBaseGeom = base;
    m_name = 0;
    SetName(name);
    m_classInfo = info;
    m_events = 0;
    m_control = 0;
}

ZGEOM::~ZGEOM()
{
    if (m_pBaseGeom->Control() & BaseGeomControl::Dynamic)
    {
        m_pBaseGeom->DetachFromDynamicContainer(0);
        m_pBaseGeom->FreeRoomList();
    }
    ZGROUP* parent = static_cast<ZGROUP*>(Parent());
    if (parent)
        parent->DetachGeom(m_pBaseGeom, true);
    FreeEvents();
    FreeExData();
    g_pSysInterface->m_engine->DeleteCheck(const_cast<char*>(m_name));
    m_name = 0;
    if (!(m_pBaseGeom->Control() & BaseGeomControl::Deleting))
    {
        m_pBaseGeom->SetControl(BaseGeomControl::Deleting, 0);
        delete m_pBaseGeom;
    }
}

void ZGEOM::SaveCleanup(bool)
{
}

bool ZGEOM::Save(ZSaveGame* pSaveGame)
{
    *pSaveGame << m_control;
    unsigned int flags = 0;
    if (m_events && m_events->m_flags)
        flags = m_events->m_flags;
    *pSaveGame << flags;
    return true;
}

bool ZGEOM::Load(ZLoadGame* pLoadGame)
{
    unsigned int flags;
    *pLoadGame >> m_control;
    *pLoadGame >> flags;
    if (flags)
    {
        CreateExData();
        m_events->m_flags = flags;
    }
    return true;
}

void ZGEOM::Load2()
{
    if ((m_pBaseGeom->Control() & BaseGeomControl::DynamicMask) && m_pBaseGeom->ListId())
        m_pBaseGeom->SetControl(BaseGeomControl::LightListDirty, 0);
}

void ZGEOM::SetName(const char* name)
{
    g_pSysInterface->m_engine->DeleteCheck(const_cast<char*>(m_name));
    if (g_pSysInterface->m_engine->CheckInPackBuffer(name))
        m_name = name;
    else
    {
        m_name = new char[strlen(name) + 1];
        strcpy(const_cast<char*>(m_name), name);
    }
}

CHUNKFILE* ZGEOM::GetChunkData(int name) const
{
    if (m_events && m_events->chunk)
        return m_events->chunk->FindChild(name);
    return 0;
}

void ZGEOM::CreateExData()
{
    if (!m_events)
        m_events = new ExGeomData;
}

void ZGEOM::FreeExData()
{
    if (!m_events)
        return;

    FreeTextureAnims();
    FreeEvents();
    CHUNKFILE* data = m_events->chunk;
    if (data && !g_pSysInterface->m_engine->CheckInPackBuffer(data))
        ::operator delete(data);
    if (m_events->timer)
        delete m_events->timer;
    if (m_events->script)
    {
        ExGeomData::SScriptControl::SScriptProcess* binding = m_events->script->pSP;
        if (binding && binding->m_pScript)
            static_cast<ZScriptDll*>(g_pScriptDll)->KillScript(binding->m_pScript);
        delete m_events->script;
    }
    delete m_events;
    m_events = 0;
}

void ZGEOM::CopyExData(const ZGEOM* source)
{
    FreeExData();
    if (source->m_events)
    {
        CreateExData();
        m_events->chunk = source->m_events->chunk;
        CHUNKFILE* data = m_events->chunk;
        if (data && !g_pSysInterface->m_engine->CheckInPackBuffer(data))
            g_pSysMem->AddLink(data);
        CopyEvents(source);
        CopyTextureAnims(source);
    }
}

// REFTAB::Add returns the payload. RunNxtRefPtr includes the reference word.
struct TextureAnimEntry
{
    REF ref;
    TextureAnim data;
};

struct TextureFrame
{
    REF ref;
    unsigned int time;
};

void ZGEOM::AddTextureAnim(const char* name, REFTAB* frames)
{
    if (!name)
        name = "";
    CreateExData();
    if (!m_events->textureAnims)
    {
        // Store and reload through ExGeomData before placement, as in CopyTextureAnims.
        m_events->textureAnims = AllocateWithRef<REFTAB>();
        ::new (m_events->textureAnims) REFTAB(4, sizeof(TextureAnim) / sizeof(REF));
    }
    TextureAnim* anim = reinterpret_cast<TextureAnim*>(m_events->textureAnims->Add(1));
    anim->_pName = new char[strlen(name) + 1];
    anim->_pTextureRefs = new LINKREFTAB(16, 0);
    anim->_lStartTime = AsSeconds(g_pSysInterface->m_frameTime);
    RefRun times, refs;
    unsigned int time = 1;
    if (frames)
    {
        frames->RunInitNxtRef(&times);
        TextureFrame* item;
        while ((item = reinterpret_cast<TextureFrame*>(frames->RunNxtRefPtr(&times))) != 0)
            time = item->time;
    }
    anim->_lSpeed = 25.0f / time;
    anim->_lFrameNr = -1;
    if (frames)
    {
        frames->RunInitNxtRef(&refs);
        TextureFrame* item;
        while ((item = reinterpret_cast<TextureFrame*>(frames->RunNxtRefPtr(&refs))) != 0)
            anim->_pTextureRefs->Add(item->ref);
    }
    strcpy(anim->_pName, name);
    m_events->textureAnims->Count();
}

void ZGEOM::FreeTextureAnims()
{
    REFTAB* anims = m_events->textureAnims;
    if (anims)
    {
        RefRun it;
        anims->RunInitNxtRef(&it);
        TextureAnimEntry* anim;
        while ((anim = reinterpret_cast<TextureAnimEntry*>(m_events->textureAnims->RunNxtRefPtr(&it))) != 0)
        {
            delete[] anim->data._pName;
            if (g_pSysMem->SubLink(anim->data._pTextureRefs))
                delete anim->data._pTextureRefs;
        }
        if (g_pSysMem->SubLink(m_events->textureAnims))
            delete m_events->textureAnims;
        m_events->textureAnims = 0;
    }
}

void ZGEOM::CopyTextureAnims(const ZGEOM* source)
{
    if (!m_events)
        return;

    m_events->textureAnims = 0;
    if (!source->m_events)
        return;
    m_events->textureAnims = AllocateWithRef<REFTAB>();
    ::new (m_events->textureAnims) REFTAB(4, sizeof(TextureAnim) / sizeof(REF));
    if (!source->m_events->textureAnims)
        return;
    RefRun it;
    source->m_events->textureAnims->RunInitNxtRef(&it);
    TextureAnimEntry* item;
    while ((item = reinterpret_cast<TextureAnimEntry*>(
                source->m_events->textureAnims->RunNxtRefPtr(&it))) != 0)
    {
        TextureAnim* anim = reinterpret_cast<TextureAnim*>(m_events->textureAnims->Add(1));
        anim->_pName = item->data._pName;
        anim->_pTextureRefs = item->data._pTextureRefs;
        anim->_lStartTime = AsSeconds(g_pSysInterface->m_frameTime);
        anim->_lSpeed = item->data._lSpeed;
        anim->_lFrameNr = item->data._lFrameNr;
        g_pSysMem->AddLink(anim->_pName);
        g_pSysMem->AddLink(anim->_pTextureRefs);
        if (anim->_pTextureRefs)
        {
            RefRun run;
            REH2_FOR_EACH_REF(anim->_pTextureRefs, run, ref)
            {
                if (ref)
                    g_pSysMem->AddLink(ResolveReference(ref));
            }
        }
    }
}

static inline TextureAnimEntry* FindTextureAnim(ZGEOM* geom, const char* name)
{
    if (!geom->m_events || !geom->m_events->textureAnims)
        return 0;

    RefRun it;
    geom->m_events->textureAnims->RunInitNxtRef(&it);
    TextureAnimEntry* anim;
    while ((anim = reinterpret_cast<TextureAnimEntry*>(geom->m_events->textureAnims->RunNxtRefPtr(&it))) != 0)
    {
        if (!striwcmp(anim->data._pName, name))
            return anim;
    }
    return 0;
}

void ZGEOM::ResetTextureAnim(const char* name)
{
    TextureAnimEntry* anim = FindTextureAnim(this, name);
    if (anim)
        anim->data._lStartTime = AsSeconds(g_pSysInterface->m_frameTime);
}

void ZGEOM::SetTextureAnimFrame(const char* name, int frame)
{
    TextureAnimEntry* anim = FindTextureAnim(this, name);
    if (anim)
        anim->data._lFrameNr = frame;
}

void ZGEOM::PrintStatus(int, int) const
{
}

void ZGEOM::CalcTotalNameRecur(MYSTR& name, bool full) const
{
    ZBaseGeom* parent = m_pBaseGeom->Parent();
    if (parent && (full || parent->m_pExtraGeom != g_pSysInterface->m_engine->m_pRoot))
    {
        parent->m_pExtraGeom->CalcTotalNameRecur(name, full);
        name += "\\";
    }
    name += m_name;
}

MYSTR ZGEOM::CalcTotalName(bool full) const
{
    MYSTR name;
    CalcTotalNameRecur(name, full);
    return name;
}

MYSTR ZGEOM::CalcTotalNameShort(bool full) const
{
    MYSTR name;
    CalcTotalNameRecur(name, full);
    char* slash = strrchr(name, '/');
    if (slash)
    {
        *slash = 0;
        char* path = strrchr(name, '\\');
        *slash = '/';
        MYSTR result;
        if (path)
            result = path + 1;
        else
            result = slash + 1;
        return result;
    }
    return name;
}

bool ZGEOM::ChkLineColi(COLI*, bool)
{
    return false;
}

bool ZGEOM::ChkFaceLineColi(const COLI* line, const STempStripsUniqueId* id)
{
    SExtendedImpactInfo impact;
    impact.fPercent = 1.0f;
    return g_pSysInterface->m_renderer->m_collision->CalcLineCollision(
        &impact, id, line->lp, line->ln, line->m_bBothSides, ~0u);
}

bool ZGEOM::DisableParentBoundAdjust()
{
    return false;
}

void ZGEOM::ExpandBounds(float* matrix, float* center, float* size, ZBaseGeom* geom)
{
    REFTAB* events;
    if (m_pBaseGeom->ChkEvents() && (events = m_events->m_events))
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        for (unsigned int ref = m_events->m_events->RunNxtRef(&it); it._RunPtr;
             ref = m_events->m_events->RunNxtRef(&it))
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
            event->m_event.m_reader = event->m_event.m_start;
            event->ExpandBounds(matrix, center, size, geom);
        }
    }
}

void ZGEOM::CopyDataBlock(DBLK*)
{
}

void ZGEOM::CopyData(const ZGEOM* source)
{
    CopyExData(source);
}

bool ZGEOM::DuplicateData(ZGEOM* copy, DBLK* block)
{
    if ((copy->m_classInfo->Type() & 0x7f000000) != (m_classInfo->Type() & 0x7f000000))
    {
        delete copy;
        return true;
    }
    copy->m_pBaseGeom->CopyData(m_pBaseGeom);
    if (block)
        copy->CopyDataBlock(block);
    return false;
}

static inline bool PrepareGeomCopy(ZGEOM* copy, const float* matrix, const float* position, REF& ref)
{
    if (matrix && position)
        copy->SetMatPos(matrix, position);
    ref = g_pSysInterface->m_engine->GeomPtrToRef(copy);
    return copy && !(copy->m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized);
}

// Each callback can destroy the duplicate. Recheck its reference before continuing.
static inline ZGEOM* InitGeomCopy(ZGEOM* copy, REF ref)
{
    copy->ClassInit();
    if (!g_pSysInterface->m_engine->GeomRefToPtr(ref))
        return 0;
    copy->CallEvents(EventType::Init, 0, 0, 0);
    if (!g_pSysInterface->m_engine->GeomRefToPtr(ref))
        return 0;
    copy->CallEvents(EventType::Init2, 0, 0, 0);
    if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
        return 0;
    copy->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    copy->ClassInit2();
    if (!g_pSysInterface->m_engine->GeomRefToBasePtr(ref))
        return 0;
    return copy;
}

ZGEOM* ZGEOM::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive)
{
    if (!Parent())
        return 0;
    if (!name)
        name = const_cast<char*>(m_name);
    if (!type)
        type = const_cast<char*>(m_classInfo->ClassInfoName());
    ZGEOM* copy = parent->CreateGeom(name, type, false, true);
    if (DuplicateData(copy, block))
        return 0;
    return copy;
}

ZGEOM* ZGEOM::DuplicateInit(ZGROUP* parent, const float* matrix, const float* position, DBLK* block, char* name, char* type, bool recursive)
{
    if (IsDerivedFrom(ZParticleTemplate::TypeID))
        return 0;
    ZGEOM* copy = Duplicate(parent, block, name, type, recursive);
    REF ref;
    if (PrepareGeomCopy(copy, matrix, position, ref))
        return InitGeomCopy(copy, ref);
    return 0;
}

ZGEOM* ZGEOM::DuplicateToResource(ZGROUP* parent, unsigned int id, DBLK* block, char* name, bool recursive)
{
    if (g_pSysInterface->m_engine->ResourcesDisabled())
        return Duplicate(parent, block, name, 0, recursive);
    if (!Parent())
        return 0;
    if (!name)
        name = const_cast<char*>(m_name);
    unsigned int type = m_classInfo->Type();
    ZGEOM* copy = parent->CreateResourceGeom(name, id, type, false, true);
    if (copy && DuplicateData(copy, block))
        return 0;
    return copy;
}

ZGEOM* ZGEOM::DuplicateToResourceInit(ZGROUP* parent, unsigned int id, const float* matrix, const float* position, DBLK* block, char* name, bool recursive)
{
    if (g_pSysInterface->m_engine->ResourcesDisabled())
        return DuplicateInit(parent, matrix, position, block, name, 0, recursive);
    ZGEOM* copy = DuplicateToResource(parent, id, block, name, recursive);
    REF ref;
    if (PrepareGeomCopy(copy, matrix, position, ref))
        return InitGeomCopy(copy, ref);
    return 0;
}

bool ZGEOM::InitAll()
{
    unsigned int root = g_pSysInterface->m_engine->GeomPtrToRef(this);
    if (m_classInfo->Type() & GeomType::Group)
    {
        REFTAB32 refs;
        InitGeomHierarchy(this, refs, false);
    }
    else
    {
        if (!(m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized))
            ClassInit();
        if (!g_pSysInterface->m_engine->GeomRefToPtr(root))
            return false;
        CallEvents(EventType::Init, 0, 0, 0);
        if (!g_pSysInterface->m_engine->GeomRefToPtr(root))
            return false;
        CallEvents(EventType::Init2, 0, 0, 0);
        if (!g_pSysInterface->m_engine->GeomRefToBasePtr(root))
            return false;
        if (!(m_pBaseGeom->Control() & BaseGeomControl::EventsInitialized))
        {
            m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
            ClassInit2();
        }
    }
    if (!g_pSysInterface->m_engine->GeomRefToBasePtr(root))
        return false;
    return true;
}

bool ZGEOM::CheckPointInside(const float* point, float margin) const
{
    m_pBaseGeom->CheckPointInside(point, margin);
    return false;
}

bool ZGEOM::CheckBoxInside(const float*, const float*, const float*)
{
    return false;
}

float ZGEOM::GetPointInsideDistance(const float*)
{
    return 1e38f;
}

float ZGEOM::GetPointBoundDistance(const float* point)
{
    float offset[3];
    vsub(offset, point, m_pBaseGeom->Cen());
    float x = fast_fabs(offset[0]) - m_pBaseGeom->Size()[0];
    float y = fast_fabs(offset[1]) - m_pBaseGeom->Size()[1];
    float z = fast_fabs(offset[2]) - m_pBaseGeom->Size()[2];
    if (x > y)
    {
        if (x > z)
            return x;
    }
    else if (y > z)
        return y;
    return z;
}

bool ZGEOM::CheckPointInsideBound(const float* point)
{
    if (fast_fabs(point[0]) > m_pBaseGeom->Size()[0] ||
        fast_fabs(point[1]) > m_pBaseGeom->Size()[1] ||
        fast_fabs(point[2]) > m_pBaseGeom->Size()[2])
        return false;
    return true;
}

void ZGEOM::GetRootPoint(float* value) const
{
    m_pBaseGeom->GetRootPoint(value);
}

void ZGEOM::GetLocalPoint(float* value) const
{
    m_pBaseGeom->GetLocalPoint(value);
}

void ZGEOM::GetLocalMat(float* matrix) const
{
    m_pBaseGeom->GetLocalMat(matrix);
}

void ZGEOM::GetRootMat(float* matrix) const
{
    m_pBaseGeom->GetRootMat(matrix);
}

void ZGEOM::GetRootVect(float* value) const
{
    m_pBaseGeom->GetRootVect(value);
}

void ZGEOM::GetLocalMatPos(float* matrix, float* position) const
{
    m_pBaseGeom->GetLocalMatPos(matrix, position);
}

void ZGEOM::GetRootMatPos(float* matrix, float* position) const
{
    m_pBaseGeom->GetRootMatPos(matrix, position);
}

void ZGEOM::GetLocalVect(float* value) const
{
    m_pBaseGeom->GetLocalVect(value);
}

void ZGEOM::GetRootTM(float* matrix, float* position) const
{
    m_pBaseGeom->GetRootTM(matrix, position);
}

void ZGEOM::SetRootPos(const float* position)
{
    m_pBaseGeom->SetRootPos(position);
}

void ZGEOM::SetRootTM(const float* matrix, const float* position)
{
    m_pBaseGeom->SetRootTM(matrix, position);
}

void ZGEOM::SetMat(const float* matrix)
{
    m_pBaseGeom->SetMat(matrix);
}

void ZGEOM::SetPos(const float* position)
{
    m_pBaseGeom->SetPos(position);
}

void ZGEOM::SetMatPos(const float* matrix, const float* position)
{
    m_pBaseGeom->SetMatPos(matrix, position);
}

void ZGEOM::DrawHelpers(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    m_pBaseGeom->DrawHelpers(render, camera, matrix, position, true);
}

void ZGEOM::Draw(ZRender* render, ZCAMERA* camera, const float* matrix, const float* position)
{
    m_pBaseGeom->Draw(render, camera, matrix, position, true);
}

void ZGEOM::Hide(bool bHide)
{
    m_pBaseGeom->Hide(bHide);
}

// The extra Windows slot between Hide and HideRecursive returns immediately.
void ZGEOM::Reserved0C4()
{
}

void ZGEOM::HideRecursive(bool bHide)
{
    m_pBaseGeom->HideRecursive(bHide);
}

void ZGEOM::Freeze(bool OnOff)
{
    if (OnOff)
        m_control |= Frozen;
    else
        m_control &= ~Frozen;
}

void ZGEOM::Display(bool OnOff)
{
    if (OnOff)
    {
        if (!(m_control & Displayed))
            m_control |= Displayed;
    }
    else if ((m_control & Displayed) && !(m_control & DisplayOptions))
        m_control &= ~Displayed;
}

static inline void SetDisplayFlag(unsigned int& control, unsigned int flag, bool OnOff)
{
    if (OnOff)
    {
        if (!(control & flag))
            control |= flag | ZGEOM::Displayed;
    }
    else if (control & flag)
        control &= ~flag;
}

void ZGEOM::Select(bool OnOff)
{
    SetDisplayFlag(m_control, Selected, OnOff);
}

void ZGEOM::DispBound(bool OnOff)
{
    SetDisplayFlag(m_control, DisplayBounds, OnOff);
}

void ZGEOM::CopyEvents(const ZGEOM* source)
{
    FreeEvents();
    if (m_events)
        m_events->m_types = 0;
    if (!source->m_pBaseGeom->ChkEvents())
        return;

    CreateExData();
    m_events->m_events = new REFTAB(2, 0);
    REFTAB* events = source->m_events->m_events;
    if (events)
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        while (REF* ref = source->m_events->m_events->RunNxtRefPtr(&it))
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(*ref));
            if (!event)
                source->m_events->m_events->RunDelRef(&it);
            else if (event->m_classCall)
                EnableClassCall(event->m_mask, event->m_priority);
            else
            {
                const char* name = static_cast<ZBaseConRout*>(event)->m_routInfo->ClassInfoName();
                ZEventBase* added = AddEvent(name, event->m_priority);
                added->m_event.m_start = event->m_event.m_start;
                added->m_inputIndex = event->m_inputIndex;
                void* data = added->m_event.m_start.GetDataBlock();
                if (data)
                    g_pSysMem->AddLink(data);
                added->m_event.m_reader = added->m_event.m_start;
            }
        }
    }
}

ZEventBase* ZGEOM::AddEvent(const char* name, int flags)
{
    ZBaseConRout* event = g_pSysInterface->m_engine->AllocRout(name, this, 0);
    if (!event)
        return 0;
    event->AttachToGeom(this);
    CreateExData();
    if (!m_events->m_events)
        m_events->m_events = new REFTAB(2);
    m_events->m_events->Add(ConvPtr(event));
    AddEventToTypeLists(event, flags);
    return event;
}

void ZGEOM::AddEventToTypeLists(ZEventBase* event, int)
{
    unsigned int mask = event->m_mask;
    if (m_pBaseGeom->Active() || (mask & RoutCase::InitWhenInactive))
    {
        if (mask)
        {
            CreateExData();
            unsigned int added = mask ^ (mask & m_events->m_types);
            m_events->m_types |= added;
            if ((added & EventType::TimeUpdate) && !m_events->timer)
                m_events->timer = new CEVTIMER(this);
            event->Activate(mask);
        }
    }
}

void ZGEOM::RemoveEventFromTypeLists(ZEventBase* event, bool flag)
{
    if (m_events && m_events->m_events)
        event->Deactivate(event->m_mask, flag);
}

ZEventBase* ZGEOM::EnableClassCall(unsigned int mask, int flags)
{
    mask &= EventType::TimeUpdate | EventType::FrameUpdate | RoutCase::UpdateWhenPaused;
    CreateExData();
    ZEventBase* event = 0;
    if (m_events->m_events)
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF(m_events->m_events, it, ref)
            {
                ZEventBase* candidate = static_cast<ZEventBase*>(ResolveReference(ref));
                if (!candidate)
                    m_events->m_events->RunDelRef(&it);
                else if (candidate->m_classCall)
                {
                    event = candidate;
                    break;
                }
            }
        }
    }
    else
        m_events->m_events = new REFTAB(2);
    if (!event)
    {
        event = g_pSysInterface->m_engine->AllocGeomCallEvent(this);
        event->m_mask = mask;
        m_events->m_events->Add(ConvPtr(event));
    }
    else
    {
        event->m_time = g_pSysInterface->m_frameTime;
        event->m_mask |= mask;
    }
    event->m_priority = flags;
    AddEventToTypeLists(event, flags);
    if ((mask & EventType::TimeUpdate) && m_events->timer)
        m_events->timer->m_rTimerEvent = ConvPtr(event);
    return event;
}

void ZGEOM::DisableClassCall(unsigned int mask)
{
    if (m_events)
    {
        mask &= EventType::TimeUpdate | EventType::FrameUpdate | EventType::PushPopScene;
        if (m_events->m_events)
        {
            // Deleting an event may change the live list. Traverse a snapshot.
            REFTAB32 events;
            RefRun it;
            if (m_events->m_events)
            {
                REH2_FOR_EACH_REF(m_events->m_events, it, ref)
                    events.Add(ref);
            }
            REH2_FOR_EACH_REF(&events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                if (event && event->m_classCall && (event->m_mask & mask))
                {
                    event->Deactivate(mask, false);
                    event->m_mask &= ~mask;
                    event->Delete(this);
                }
            }
        }
    }
}

void ZGEOM::SetClassTimerInterval(float interval)
{
    if (m_pBaseGeom->ChkEvents())
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF(m_events->m_events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                if (event && event->m_classCall && (event->m_mask & EventType::TimeUpdate))
                {
                    event->m_interval = interval;
                    return;
                }
            }
        }
    }
    // The Windows build still constructs the diagnostic name on failure.
    CalcTotalName(true);
}

ZEventBase* ZGEOM::AddEventRunTime(const char* name, int flags)
{
    ZEventBase* event = AddEvent(name, flags);
    if (!event)
        return 0;
    event->m_flags |= EventFlag::AddedAtRunTime;
    return event;
}

void ZGEOM::SetEventsDataBlock(DBLK* block)
{
    REFTAB* events;
    if (m_pBaseGeom->ChkEvents() && (events = m_events->m_events))
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        while (REF* ref = m_events->m_events->RunNxtRefPtr(&it))
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(*ref));
            if (!event)
                continue;
            if (block->GetType() == DataTag::End)
                break;
            char* start = (char*)block->GetDataBlockPtr();
            block->NextBlock();
            int size = (char*)block->GetDataBlockPtr() - start;
            if (size)
            {
                char* data = new char[size];
                memcpy(data, start, size);
                event->m_event.m_start.SetDataBlock(data);
                ZGeomBuffer* buffer = g_pSysInterface->m_engine->m_pGeomBuffer;
                if (buffer && buffer->m_eventData)
                {
                    event->m_inputIndex = buffer->m_eventData->Count() + 1;
                    g_pSysInterface->m_engine->m_pGeomBuffer->m_eventData->Add((unsigned int)data);
                }
            }
        }
    }
}

ZEventBase* ZGEOM::FindEvent(const char* name) const
{
    if (m_pBaseGeom->ChkEvents())
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF(m_events->m_events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                if (event && event->m_name && !striwcmp(event->m_name, name))
                    return event;
            }
        }
    }
    return 0;
}

ZEventBase* ZGEOM::GetEventData(char* name)
{
    return FindEvent(name);
}

static inline void ClearClassTimerEvent(ZGEOM* owner, const ZEventBase* event)
{
    if ((event->m_mask & EventType::TimeUpdate) && event->m_classCall &&
        owner->m_events && owner->m_events->timer)
        owner->m_events->timer->m_rTimerEvent = 0;
}

void ZGEOM::RemoveEventFromList(ZEventBase* target)
{
    if (m_pBaseGeom->ChkEvents())
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF(m_events->m_events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                if (event == target)
                {
                    ClearClassTimerEvent(this, event);
                    m_events->m_events->RunDelRef(&it);
                }
            }
        }
        if (!m_events->m_events->Count())
            FreeEvents();
    }
}

void ZGEOM::FreeEvent(ZEventBase* target)
{
    if (m_pBaseGeom->ChkEvents())
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF(m_events->m_events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                if (event == target)
                {
                    if ((event->m_flags & EventFlag::InitCalled) &&
                        (m_events->m_types & (EventType::Init | EventType::End)))
                        target->Call(EventType::End, 0, 0);
                    ClearClassTimerEvent(this, event);
                    event->Delete(this);
                    break;
                }
            }
        }
        if (!m_events->m_events->Count())
            FreeEvents();
    }
}

void ZGEOM::FreeEvent(char* name)
{
    ZEventBase* event = FindEvent(name);
    if (event)
        FreeEvent(event);
}

inline void ZGEOM::SetEventDisabled(const char* name, int disabled)
{
    if (m_pBaseGeom->ChkEvents())
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF_PTR(m_events->m_events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(*ref));
                if (!event)
                    m_events->m_events->RunDelRef(&it);
                else if (!striwcmp(event->m_name, name))
                    event->m_disabled = disabled;
            }
        }
    }
}

void ZGEOM::DisableEvent(const char* name)
{
    SetEventDisabled(name, 1);
}

void ZGEOM::EnableEvent(const char* name)
{
    SetEventDisabled(name, 0);
}

int ZGEOM::CallEvents(int type, void* data, int value, ZGEOM* sender)
{
    if (!m_pBaseGeom->ChkEvents())
        return 1;

    // Remove stale slots before the snapshot. A preceding callback may
    // also invalidate a reference, so resolve it again before dispatch.
    REFTAB32 events;
    RefRun it;
    if (m_events->m_events)
    {
        REH2_FOR_EACH_REF(m_events->m_events, it, ref)
        {
            ZEventBase* candidate = static_cast<ZEventBase*>(ResolveReference(ref));
            if (!candidate)
                m_events->m_events->RunDelRef(&it);
            else
                events.Add(ref);
        }
    }

    REH2_FOR_EACH_REF(&events, it, id)
    {
        ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(id));
        if (!event)
            continue;
        if ((type & EventType::Init) && (event->m_flags & EventFlag::InitCalled))
            continue;
        if ((type & EventType::Init2) && (event->m_flags & EventFlag::Init2Called))
            continue;
        if (type == EventType::End && !(event->m_flags & EventFlag::InitCalled))
            continue;
        if (!(event->m_flags & EventFlag::InitCalled) &&
            (event->m_mask & EventType::Init) && type != EventType::Init)
        {
            // Both diagnostic name temporaries survive to the end of the expression.
            (char*)CalcTotalName(true), sender ? (char*)sender->CalcTotalName(true) : 0;
            continue;
        }
        if (event->m_classCall)
            continue;
        if (!(type & event->m_mask) && type != EventType::End && type != EventType::Command)
            continue;
        // Both platforms repeat the initialization check after filtering by type.
        if (!(event->m_flags & EventFlag::InitCalled) &&
            (event->m_mask & EventType::Init) && type != EventType::Init)
        {
            (char*)CalcTotalName(true);
            continue;
        }

        void* oldData = event->m_event.m_data;
        int oldValue = event->m_event.m_value;
        unsigned int oldCommand = event->m_event.m_command;
        int oldType = event->m_event.m_type;
        event->m_event.m_data = data;
        event->m_event.m_value = value;
        event->m_event.m_command = (unsigned short)value;
        event->m_event.m_type = type;
        event->m_event.m_reader = event->m_event.m_start;

        unsigned int owner = g_pSysInterface->m_engine->GeomPtrToRef(this);
        event->DoEvent(&event->m_event);
        if (!g_pSysInterface->m_engine->GeomRefToBasePtr(owner))
            return 0;
        if (type & EventType::Init)
            event->m_flags |= EventFlag::InitCalled;
        if (type & EventType::Init2)
            event->m_flags |= EventFlag::Init2Called;
        if (event->m_flags & EventFlag::RemoveRequested)
        {
            event->m_event.m_type = EventType::End;
            event->DoEvent(&event->m_event);
            event->m_flags |= EventFlag::EndForRemoval;
            event->Delete(this);
        }
        else
        {
            event->m_event.m_data = oldData;
            event->m_event.m_value = oldValue;
            event->m_event.m_command = (unsigned short)oldCommand;
            event->m_event.m_type = oldType;
        }
    }
    if (type == EventType::Init)
        m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    return 1;
}

void ZGEOM::CheckEventInit()
{
    m_pBaseGeom->SetControl(0, BaseGeomControl::EventsInitialized);
    if (m_pBaseGeom->ChkEvents())
    {
        RefRun it;
        if (m_events->m_events)
        {
            REH2_FOR_EACH_REF(m_events->m_events, it, ref)
            {
                ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
                if (event && (event->m_mask & EventType::Init) && !(event->m_flags & EventFlag::InitCalled))
                    return;
            }
        }
    }
    m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
}

void ZGEOM::FreeEvents()
{
    if (m_pBaseGeom->ChkEvents())
    {
        if (m_events && m_events->timer)
        {
            delete m_events->timer;
            m_events->timer = 0;
        }
        if (m_events->m_events)
        {
            while (m_events && m_events->m_events && m_events->m_events->Count())
            {
                ZEventBase* event = static_cast<ZEventBase*>(
                    ResolveReference(m_events->m_events->GetRefNr(0)));
                if (event)
                    event->Delete(this);
            }
            delete m_events->m_events;
            m_events->m_events = 0;
        }
    }
}

void ZGEOM::SendCommand(ZGEOM* target, unsigned short command, void* data)
{
    target->ClassCommand(command, data);
    target->CallEvents(EventType::Command, data, command, this);
}

void ZGEOM::SendCommand(unsigned int ref, unsigned short command, void* data)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (target)
        SendCommand(target, command, data);
}

void ZGEOM::SendCommand(unsigned short command, void* data, ZGEOM* sender)
{
    ClassCommand(command, data);
    CallEvents(EventType::Command, data, command, sender);
}

void ZGEOM::SendCommandRecursive(unsigned short command, void* data, ZGEOM* sender)
{
    SendCommand(command, data, sender);
}

void ZGEOM::SendCommandRecursive(unsigned int ref, unsigned short command, void* data)
{
    ZGEOM* target = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (target)
        target->SendCommandRecursive(command, data, this);
}

void ZGEOM::EditorCommand(unsigned short command, void* data)
{
    REFTAB* events;
    if (m_pBaseGeom->ChkEvents() && (events = m_events->m_events))
    {
        RefRun it;
        events->RunInitNxtRef(&it);
        for (unsigned int ref = m_events->m_events->RunNxtRef(&it); it._RunPtr;
             ref = m_events->m_events->RunNxtRef(&it))
        {
            ZEventBase* event = static_cast<ZEventBase*>(ResolveReference(ref));
            if (event)
                event->EditorCommand(command, data);
        }
    }
}

void ZGEOM::GetPosPul(float* position, float* start, float* end, float factor) const
{
    vpul(position, start, end, factor);
}

void ZGEOM::GetMatPul(float* matrix, float* start, float* end, float factor) const
{
    mpul(matrix, start, end, factor);
}

bool ZGEOM::GetMatPosPul(float* matrix, float* position, float* startMat, float* endMat,
                         float* startPos, float* endPos, float factor) const
{
    if (!memcmp(startMat, endMat, 6 * sizeof(float)) && !memcmp(startPos, endPos, 3 * sizeof(float)))
        return false;
    GetMatPul(matrix, startMat, endMat, factor);
    GetPosPul(position, startPos, endPos, factor);
    return true;
}

void ZGEOM::ClassInit()
{
}

void ZGEOM::ClassInit2()
{
    if (!g_pScriptDll || !m_events || !m_events->script)
        return;

    unsigned int color = g_pSysMem->SetMemColor(0x8f0fff);
    ExGeomData::SScriptControl* script = m_events->script;
    ExGeomData::SScriptControl::SScriptProcess* binding = script->pSP;
    static_cast<ZScriptInterfaceDll*>(g_pScriptIfDll)->BindNativeObjectRefToNDE(
        g_pSysInterface->m_engine->GeomPtrToRef(this), "Geom_If", "<ThisGeomRef>", binding->m_pImport);
    binding->m_pScript = static_cast<ZScriptDll*>(g_pScriptDll)->AddScript(binding->m_pName, binding->m_pImport,
                                               g_pSysInterface->m_engine->GeomPtrToRef(this));
    if (binding->m_pScript)
        static_cast<ZScriptDll*>(g_pScriptDll)->ForkProcess(binding->m_pScript);
    else
    {
        REH2_UPRINTF("Script load for %s failed (maybe missing .ppo file?)", (char*)CalcTotalName(true));
        script->pSP = 0;
    }
    delete[] binding->m_pName;
    binding->m_pName = 0;
    static_cast<ZScriptDll*>(g_pScriptDll)->ConsumeDataExchange(binding->m_pImport);
    binding->m_pImport = 0;
    g_pSysMem->SetMemColor(color);
}

void ZGEOM::ClassFrameUpdate()
{
}

void ZGEOM::ClassTimeUpdate()
{
}

void ZGEOM::ClassPushPopScene(bool)
{
}

int ZGEOM::ClassCommand(unsigned short command, void* data)
{
    ScriptCommand(command, data);
    return 0;
}

void ZGEOM::ScriptCommand(const char* command, void* data)
{
    if (m_events && m_events->script)
        static_cast<ZScriptDll*>(g_pScriptDll)->SendEvent(
            m_events->script->pSP->m_pScript, command, data);
}

void ZGEOM::ScriptCommand(unsigned short command, void* data)
{
    if (m_events && m_events->script)
        static_cast<ZScriptDll*>(g_pScriptDll)->SendEvent(
            m_events->script->pSP->m_pScript, command, data);
}

void ZGEOM::ClassDisplay()
{
}

void ZGEOM::AddActionMap(SInputActionDefinition*, char*)
{
}

void ZGEOM::RemoveActionMap(char*)
{
}

bool ZGEOM::CheckAction(int, void*)
{
    return false;
}

bool ZGEOM::CheckAction(char*, void*)
{
    return false;
}

bool ZGEOM::CheckAction(SInputAction*, void*)
{
    return false;
}

int ZGEOM::GetActionID(char* name)
{
    return -1;
}

SInputAction* ZGEOM::GetActionPtr(int)
{
    return 0;
}

SInputAction* ZGEOM::GetActionPtr(char*)
{
    return 0;
}

void ZGEOM::Zvmmul(float* value) const
{
    m_pBaseGeom->Zvmmul(value);
}

void ZGEOM::Reserved18C()
{
}

void ZGEOM::Zvmtmul(float* value) const
{
    m_pBaseGeom->Zvmtmul(value);
}

bool ZGEOM::IsDerivedFrom(unsigned int type) const
{
    return ZGEOMCLASSINFO::IsDerivedFrom(m_classInfo, type);
}

void ZGEOM::GetMembers(REFTAB* members, int mask)
{
    if (m_classInfo->Type() & mask)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(this);
        if (!members->Exists(ref))
            members->Add(g_pSysInterface->m_engine->GeomPtrToRef(this));
    }
}

ExGeomData::SScriptControl::SScriptProcess::~SScriptProcess()
{
    if (g_pScriptDll && m_pImport)
        static_cast<ZScriptDll*>(g_pScriptDll)->ConsumeDataExchange(m_pImport);
}

void ExGeomData::clearAttachedScripts()
{
    script->pSP->m_pScript = 0;
    delete script;
    script = 0;
}

static inline float AngleToPosition(const ZGEOM* geom, float* position, float* origin)
{
    vnorm(position);
    float matrix[9];
    geom->GetRootTM(matrix, origin);
    vcpy(origin, matrix);
    vneg(origin);
    float sign = 1.0f;
    if (vdot(matrix + 6, position) > 0.0f)
        sign = -1.0f;
    return sign * ACOS(vdot(position, origin)) * (180.0f / 3.14159265f);
}

float ZGEOM::GetAngleToObject(unsigned int ref) const
{
    ZBaseGeom* other = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    if (!other)
        return 0.0f;
    float origin[3], position[3];
    vcpy(origin, m_pBaseGeom->Cen());
    GetRootPoint(origin);
    vcpy(position, other->Cen());
    other->GetRootPoint(position);
    vsub(position, origin);
    position[1] = 0.0f;
    return AngleToPosition(this, position, origin);
}

float ZGEOM::GetAngleToPos(float* position) const
{
    float origin[3];
    vcpy(origin, m_pBaseGeom->Cen());
    GetRootPoint(origin);
    vsub(position, origin);
    position[1] = 0.0f;
    return AngleToPosition(this, position, origin);
}

float ZGEOM::GetBoundSpheresDistance(ZGEOM* other)
{
    float first[3] = { 0.0f, 0.0f, 0.0f };
    float second[3] = { 0.0f, 0.0f, 0.0f };
    GetRootPoint(first);
    other->GetRootPoint(second);
    float r2 = other->m_pBaseGeom->GetRadius();
    float r1 = m_pBaseGeom->GetRadius();
    return vdist(first, second) - (r1 + r2);
}

ZGEOM* ZGEOM::Parent() const
{
    if (m_pBaseGeom->Parent())
        return m_pBaseGeom->ParentGroup();
    return 0;
}

eGlobalTreeType ZGEOM::GetBoundTreeType()
{
    return GT_None;
}

void* ZGEOM::operator new(unsigned int size)
{
    ZGEOM* geom = g_pSysInterface->m_engine->m_pGeomBuffer->AllocExtraGeom(size, 0);
    if (!geom)
        ModuleDebugBreak();
    return geom;
}

void ZGEOM::operator delete(void* data)
{
    g_pSysInterface->m_engine->m_pGeomBuffer->FreeGeom(static_cast<ZGEOM*>(data));
}

// The earlier PC and SLUS both trap here like placement delete. Release
// callers use scalar or placement delete, with no distinct array body.
inline void ZGEOM::operator delete[](void*)
{
    ModuleDebugBreak();
}

void* ZGEOM::operator new(unsigned int size, void* extra)
{
    return g_pSysInterface->m_engine->m_pGeomBuffer->AllocExtraGeom(size, static_cast<ZGEOM*>(extra));
}

void ZGEOM::operator delete(void*, void*)
{
    ModuleDebugBreak();
}

char* ZGeomParameters =
    "double Position[3]={0,0,0};"
    "double Matrix[3][3]={0,0,1,0,1,0,1,0,0};"
    "char* Routs;"
    "bool bInactive=false;"
    "enum BoundingBox={STATIC,DYNAMIC,DYNAMICAUTOASSSIGN};"
    "Script ZGeomScript;";

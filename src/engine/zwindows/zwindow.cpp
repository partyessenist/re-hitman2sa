#include "engine/zwindows/zwindow.h"
#include "engine/zwindows/winsys_inline.h"
#include "engine/zwindows/winevents.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"

__declspec(dllexport) ZGEOMCLASSINFO ZWINDOW_ClassInfo("ZWINDOW", sizeof(ZWINDOW), "ZWINGROUP", ZWINDOW::TypeID, 0, 0,
    ZGEOMAllocator<ZWINDOW>::AllocOne);

ZWINDOW::ZWINDOW(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINGROUP(info, name, base)
{
    m_defaultFocus = 0;
}

ZWINDOW::~ZWINDOW()
{
}

void ZWINDOW::CopyDataBlock(DBLK* block)
{
    ZWINGROUP::CopyDataBlock(block);
    block->Get(&m_defaultFocus, 1);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_systemRef, 1);
    block->NextBlock();
}

void ZWINDOW::CopyData(const ZGEOM* source)
{
    ZWINGROUP::CopyData(source);
}

ZGEOM* ZWINDOW::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool)
{
    return ZGROUP::Duplicate(parent, block, name, type, false);
}

static inline void SetWindowDefaultFocus(ZWINDOW* window)
{
    ZWINGROUP* focus = window->GetDefaultFocus();
    if (focus)
        window->GetSystem()->SetFocusedControl(focus);
}

static inline void ReleaseWindowFocus(ZWINDOW* window, bool move)
{
    ZWINGROUP* focus = window->GetSystem()->GetFocusedControl();
    for (ZGEOM* geom = focus; geom; geom = geom->Parent())
        if (geom == window)
        {
            window->GetSystem()->ReleaseFocusedControl(focus, move);
            break;
        }
}

void ZWINDOW::ClassInit2()
{
    ZGEOM::ClassInit2();
    if (!GetSystem())
    {
        delete this;
        return;
    }
    ZGEOM* parent = Parent();
    if (parent->m_classInfo->Type() != ZWINGROUP::TypeID)
        GetSystem()->AttachGeom(this, false, true);
    if (!(m_pBaseGeom->Control() & BaseGeomControl::Hidden))
        SetWindowDefaultFocus(this);
}

void ZWINDOW::Hide(bool hide)
{
    ZGEOM::Hide(hide);
    if (!hide)
        SetWindowDefaultFocus(this);
    else
        ReleaseWindowFocus(this, true);
}

bool ZWINDOW::WndMessage(ZWMEVENT* event)
{
    switch (event->message)
    {
    case ZWM_WINDOW_OPEN:
        return OnWindowOpen(event->first.value, event->second.value != 0);
    case ZWM_WINDOW_CLOSE:
        return OnWindowClose(event->first.value, event->second.value != 0);
    }
    return false;
}

bool ZWINDOW::OnWindowOpen(unsigned int, bool)
{
    Hide(false);
    return false;
}

bool ZWINDOW::OnWindowClose(unsigned int, bool)
{
    ReleaseWindowFocus(this, false);
    Hide(true);
    return false;
}

ZWINDOWS* ZWINDOW::GetSystem()
{
    if (m_systemRef)
        return static_cast<ZWINDOWS*>(g_pSysInterface->m_engine->GeomRefToPtr(m_systemRef));
    return SceneWindowSystem();
}

#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgroup_inline.h"
#include "engine/zwindows/zcontrol.h"
#include "engine/zwindows/controlstate_inline.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/control_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath.h"
#include "engine/system/sysmemnew.h"

__declspec(dllexport) ZGEOMCLASSINFO ZCONTROL_ClassInfo("ZCONTROL", sizeof(ZCONTROL), "ZWINGROUP", ZCONTROL::TypeID, 0, 0,
    ZGEOMAllocator<ZCONTROL>::AllocOne);

ZCONTROL::ZCONTROL(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINGROUP(info, name, base)
{
    m_id = 0;
    m_colorText = false;
    m_state = 0;
    m_graphics = 0;
    m_flags = 0;
    m_owner = 0;
    m_unknown_0064 = 0;
    m_notify = true;
    m_colors.normal = 0xff990000;
    m_colors.hover = 0xffff0000;
    m_colors.focused = 0xff009900;
    m_colors.pushed = 0xff00ff00;
    m_colors.disabled = 0xff666666;
    m_colors.checked = 0xff66ff66;
}

void ZCONTROL::CopyDataBlock(DBLK* block)
{
    ZWINGROUP::CopyDataBlock(block);
    int visible, disabled;
    block->Get(&visible, 1);
    block->Get(&disabled, 1);
    block->Get(&m_id, 1);
    if (block->GetType() == DataTag::GeomRef)
    {
        block->Get(&m_focus[0], 1);
        block->Get(&m_focus[1], 1);
        block->Get(&m_focus[2], 1);
        block->Get(&m_focus[3], 1);
    }
    block->NextBlock();
    if (visible)
        m_flags |= ControlFlag::Visible;
    if (disabled)
        m_flags |= ControlFlag::Disabled;
    m_state = ControlState::Normal;
}

void ZCONTROL::CopyData(const ZGEOM* source)
{
    ZWINGROUP::CopyData(source);
    const ZCONTROL* control = static_cast<const ZCONTROL*>(source);
    m_flags = control->m_flags;
    m_state = control->m_state;
}

ZGEOM* ZCONTROL::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive)
{
    return ZGROUP::Duplicate(parent, block, name, type, recursive);
}

void ZCONTROL::ClassInit()
{
    ZWINGROUP::ClassInit();
    m_owner = g_pSysInterface->m_engine->GeomPtrToRef(Parent());
}

bool ZCONTROL::Save(ZSaveGame* save)
{
    if (!ZGROUP::Save(save))
        return false;
    *save << m_owner;
    *save << m_unknown_0064;
    *save << m_id;
    *save << m_flags;
    *save << m_state;
    *save << m_focus[0];
    *save << m_focus[1];
    *save << m_focus[2];
    *save << m_focus[3];
    *save << m_notify;
    *save << m_colorText;
    *save << m_colors.normal;
    *save << m_colors.hover;
    *save << m_colors.focused;
    *save << m_colors.pushed;
    *save << m_colors.disabled;
    *save << m_colors.checked;
    *save << m_graphics;
    return true;
}

bool ZCONTROL::Load(ZLoadGame* load)
{
    if (!ZGROUP::Load(load))
        return false;
    *load >> m_owner;
    *load >> m_unknown_0064;
    *load >> m_id;
    *load >> m_flags;
    *load >> m_state;
    *load >> m_focus[0];
    *load >> m_focus[1];
    *load >> m_focus[2];
    *load >> m_focus[3];
    *load >> m_notify;
    *load >> m_colorText;
    *load >> m_colors.normal;
    *load >> m_colors.hover;
    *load >> m_colors.focused;
    *load >> m_colors.pushed;
    *load >> m_colors.disabled;
    *load >> m_colors.checked;
    *load >> m_graphics;
    return true;
}

void ZCONTROL::ClassInit2()
{
    ZGEOM::ClassInit2();
    for (ZBaseGeom* geom = m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            m_graphics |= static_cast<ZWINOBJ*>(geom->m_pExtraGeom)->m_type;
    if (!(m_flags & ControlFlag::Visible))
        Hide(true);
    else
        Hide(false);
    if (m_flags & ControlFlag::Disabled)
        Disable();
    else
        Enable();
    unsigned int state = m_state;
    m_state = 0;
    SetState(state);
}

bool ZCONTROL::WndMessage(ZWMEVENT* event)
{
    switch (event->message)
    {
    case ZWM_COMMAND:
        return OnCommand(event->First());
    case ZWM_MOUSE_MOVE:
        {
            float point[2] = { event->X(), event->Y() };
            return OnMouseMove(point);
        }
    case ZWM_KEY_DOWN:
        return OnKeyDown(event->First()) || OnKeyPress(event->First());
    case ZWM_KEY_UP:
        return OnKeyUp(event->First());
    case ZWM_KEY_PRESS:
        return OnKeyRepeat(event->First()) || OnKeyPress(event->First());
    case ZWM_FOCUS_RECEIVED:
        return OnFocusReceived(event->First());
    case ZWM_FOCUS_LOST:
        return OnFocusLost(event->First());
    case ZWM_CLICK:
        {
            float point[2] = { event->X(), event->Y() };
            return OnClick(point, event->sender);
        }
    case ZWM_SLIDER_CHANGE:
        return OnSliderChange(event->First(), event->Second());
    case ZWM_SCROLLBAR_CHANGE:
        return OnScrollbarChange(event->First(), event->Y());
    case ZWM_FOCUS_CHANGED:
        return OnFocusChanged(event->First(), event->Second());
    case ZWM_STATE_CHANGED:
        return OnStateChanged(event->First(), event->Second());
    }
    return ZWINGROUP::WndMessage(event);
}

inline void ZCONTROL::Enable()
{
    if (m_state == ControlState::Disabled)
    {
        m_flags &= ~ControlFlag::Disabled;
        SetState(ControlState::Normal);
    }
}

inline void ZCONTROL::Disable()
{
    if (m_state != ControlState::Disabled)
    {
        m_flags |= ControlFlag::Disabled;
        SetState(ControlState::Disabled);
        ZWINDOWS* system = GetSystem();
        if (system)
            system->ReleaseFocusedControl(this, true);
    }
}

static inline void SetControlHidden(ZCONTROL* control, bool hide, bool recursive)
{
    if (hide)
    {
        if (control->GetSystem())
            control->GetSystem()->ReleaseFocusedControl(control, true);
        if (recursive)
            control->ZGEOM::HideRecursive(true);
        else
            control->ZGEOM::Hide(true);
        control->m_flags &= ~ControlFlag::Visible;
    }
    else
    {
        if (recursive)
            control->ZGEOM::HideRecursive(false);
        else
            control->ZGEOM::Hide(false);
        control->m_flags |= ControlFlag::Visible;
    }
}

inline void ZCONTROL::Hide(bool hide)
{
    SetControlHidden(this, hide, false);
}

void ZCONTROL::HideRecursive(bool hide)
{
    SetControlHidden(this, hide, true);
}

void ZCONTROL::GrabFocus()
{
    GetSystem()->SetFocusedControl(this);
}

static inline REF& FocusRef(ZCONTROL* control, EFocusMove direction)
{
    return control->m_focus[direction - FOCUS_LEFT];
}

static inline ZCONTROL* NextFocus(ZCONTROL* control, EFocusMove direction)
{
    ZCONTROL* next = static_cast<ZCONTROL*>(
        g_pSysInterface->m_engine->GeomRefToPtr(FocusRef(control, direction)));
    if (next && next != control && (next->m_flags & ControlFlag::Disabled))
        return next->GetNextFocus(direction);
    return next;
}

ZCONTROL* ZCONTROL::GetNextFocus(EFocusMove direction)
{
    ZCONTROL* next = 0;
    switch (direction)
    {
    case FOCUS_ANY:
        next = GetNextFocus(FOCUS_DOWN);
        if (!next)
            next = GetNextFocus(FOCUS_RIGHT);
        if (!next)
            next = GetNextFocus(FOCUS_UP);
        if (!next)
            next = GetNextFocus(FOCUS_LEFT);
        break;
    case FOCUS_LEFT: return NextFocus(this, FOCUS_LEFT);
    case FOCUS_RIGHT: return NextFocus(this, FOCUS_RIGHT);
    case FOCUS_UP: return NextFocus(this, FOCUS_UP);
    case FOCUS_DOWN: return NextFocus(this, FOCUS_DOWN);
    }
    return next;
}

void ZCONTROL::SetNextFocus(ZCONTROL* control, EFocusMove direction)
{
    switch (direction)
    {
    case FOCUS_LEFT:
        FocusRef(this, FOCUS_LEFT) = g_pSysInterface->m_engine->GeomPtrToRef(control);
        break;
    case FOCUS_RIGHT:
        FocusRef(this, FOCUS_RIGHT) = g_pSysInterface->m_engine->GeomPtrToRef(control);
        break;
    case FOCUS_UP:
        FocusRef(this, FOCUS_UP) = g_pSysInterface->m_engine->GeomPtrToRef(control);
        break;
    case FOCUS_DOWN:
        FocusRef(this, FOCUS_DOWN) = g_pSysInterface->m_engine->GeomPtrToRef(control);
        break;
    }
}

void ZCONTROL::HideNonStateObject(unsigned int state, ZBaseGeom* geom)
{
    if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
    {
        ZWINOBJ* object = static_cast<ZWINOBJ*>(geom->m_pExtraGeom);
        if (object->m_type & state)
            object->Hide(false);
        else
            object->Hide(true);
        if (object->m_type & ControlState::AlwaysVisible)
            object->Hide(false);
    }
}

void ZCONTROL::SetState(unsigned int state)
{
    if (m_state == state)
        return;
    GetSystem()->Notify(ZWM_STATE_CHANGED, g_pSysInterface->m_engine->GeomPtrToRef(this), state, 0);
    m_state = state;
    if (!(m_graphics & state))
        state = ControlState::Normal;
    UpdateStateGraphics(state);
}

void ZCONTROL::UpdateStateGraphics(unsigned int state)
{
    // Test the negated flag word, unlike the visibility check in the HM2 controls.
    if ((!m_flags) & 1)
        return;
    if (m_colorText)
    {
        unsigned int color = ControlFallbackColor;
        LookupControlColor(this, state, color);
        for (ZBaseGeom* geom = m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
        {
            if (geom->IsDerivedFrom(ZCHAROBJ::TypeID))
            {
                ZCHAROBJ* text = static_cast<ZCHAROBJ*>(geom->m_pExtraGeom);
                if (text->m_type != ControlState::AlwaysVisible)
                    text->SetColor(color);
            }
            else
                HideNonStateObject(state, geom);
        }
    }
    else
        for (ZBaseGeom* geom = m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
            HideNonStateObject(state, geom);
}

void ZCONTROL::MouseLeave()
{
}

void ZCONTROL::MouseEnter(bool)
{
    if (m_state != ControlState::Disabled)
    {
        GrabFocus();
        SetState(ControlState::Focused);
    }
}

void ZCONTROL::Push(bool)
{
    if (m_state != ControlState::Disabled)
    {
        SetState(ControlState::Pushed);
        GrabFocus();
        SetState(ControlState::Focused);
    }
}

void ZCONTROL::Release()
{
    if (m_state != ControlState::Disabled)
        SetState(ControlState::Normal);
}

void ZCONTROL::Click()
{
    if (m_state != ControlState::Disabled)
        GetSystem()->Notify(ZWM_COMMAND, (unsigned int)GetControlId(), 0u, ControlOwner(this));
}

inline void ZCONTROL::SetControlId(int id)
{
    m_id = id;
}

inline int ZCONTROL::GetControlId()
{
    return m_id;
}

bool ZCONTROL::OnSliderChange(unsigned int, unsigned int)
{
    return false;
}

bool ZCONTROL::OnMouseMove(float*)
{
    return false;
}

bool ZCONTROL::OnCommand(unsigned int)
{
    return false;
}

bool ZCONTROL::OnKeyPress(unsigned int key)
{
    ZCONTROL* next;
    switch (key)
    {
    case ZWK_LEFT: next = GetNextFocus(FOCUS_LEFT); break;
    case ZWK_RIGHT: next = GetNextFocus(FOCUS_RIGHT); break;
    case ZWK_UP: next = GetNextFocus(FOCUS_UP); break;
    case ZWK_DOWN: next = GetNextFocus(FOCUS_DOWN); break;
    default: return false;
    }
    if (next)
        GetSystem()->SetFocusedControl(next);
    return false;
}

bool ZCONTROL::OnKeyDown(unsigned int key)
{
    if (key == ZWK_SELECT)
    {
        Click();
        return true;
    }
    return false;
}

bool ZCONTROL::OnKeyUp(unsigned int)
{
    return false;
}

bool ZCONTROL::OnKeyRepeat(unsigned int)
{
    return false;
}

bool ZCONTROL::OnFocusReceived(unsigned int)
{
    if (!(m_flags & ControlFlag::Disabled))
        SetState(ControlState::Focused);
    return false;
}

bool ZCONTROL::OnFocusLost(unsigned int)
{
    if (!(m_flags & ControlFlag::Disabled))
        SetState(ControlState::Normal);
    return false;
}

bool ZCONTROL::OnClick(float*, unsigned int)
{
    Click();
    return true;
}

bool ZCONTROL::OnFocusChanged(unsigned int, unsigned int)
{
    return false;
}

bool ZCONTROL::OnStateChanged(REF, unsigned int)
{
    return false;
}

bool ZCONTROL::OnScrollbarChange(unsigned int, float)
{
    return false;
}

__declspec(dllexport) ZGEOMCLASSINFO ZScrollbar_ClassInfo("ZScrollbar", sizeof(ZScrollbar), "ZCONTROL", 0x100040, 0, 0,
    ZGEOMAllocator<ZScrollbar>::AllocOne);

ZScrollbar::ZScrollbar(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCONTROL(info, name, base)
{
    m_position = 0.0f;
    m_offset = 0;
    m_lastMouse[0] = 0.0f;
    m_lastMouse[1] = 0.0f;
    m_unknown_00a8 = 0;
    m_unknown_00ac = 0;
    m_slider = 0;
    m_size = 0;
    m_dragging = false;
    m_axis = 1;
}

void ZScrollbar::CopyDataBlock(DBLK* block)
{
    ZCONTROL::CopyDataBlock(block);
    unsigned int horizontal;
    block->Get(&horizontal, 1);
    block->Get(&m_size, 1);
    block->Get(&m_slider, 1);
    block->NextBlock();
    m_axis = !horizontal;
}

void ZScrollbar::ClassInit2()
{
    ZCONTROL::ClassInit2();
    SetSliderButton(m_slider);
    Update();
}

inline void ZScrollbar::CopySettingsTo(ZScrollbar* copy) const
{
    copy->m_axis = m_axis;
    copy->m_unknown_00a8 = m_unknown_00a8;
    copy->m_unknown_00ac = m_unknown_00ac;
    copy->m_slider = m_slider;
    copy->m_position = m_position;
    copy->m_size = m_size;
    copy->m_offset = m_offset;
}

ZGEOM* ZScrollbar::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, bool recursive)
{
    ZScrollbar* copy = static_cast<ZScrollbar*>(ZGROUP::Duplicate(parent, block, name, type, recursive));
    CopySettingsTo(copy);
    return copy;
}

ZGEOM* ZScrollbar::DuplicateToResource(ZGROUP* parent, unsigned int id, DBLK* block, char* name, bool recursive)
{
    ZScrollbar* copy = static_cast<ZScrollbar*>(ZGROUP::DuplicateToResource(parent, id, block, name, recursive));
    CopySettingsTo(copy);
    return copy;
}

bool ZScrollbar::OnMouseMove(float* point)
{
    if (!m_dragging)
        return false;
    // Compare in x87 registers, storing each clamped coordinate before the next test.
    point[m_axis] = (double)point[m_axis] > m_pBaseGeom->Pos()[m_axis] + m_size
        ? m_pBaseGeom->Pos()[m_axis] + m_size : point[m_axis];
    point[m_axis] = m_pBaseGeom->Pos()[m_axis] > (double)point[m_axis]
        ? m_pBaseGeom->Pos()[m_axis] : point[m_axis];
    float delta[2];
    v2sub(delta, point, m_lastMouse);
    m_lastMouse[0] = point[0];
    m_lastMouse[1] = point[1];
    UpdateBarPos(delta[m_axis]);
    float position = (1.0f / m_size) * m_position;
    GetSystem()->Notify(ZWM_SCROLLBAR_CHANGE, g_pSysInterface->m_engine->GeomPtrToRef(this), position, 0);
    return true;
}

bool ZScrollbar::OnStateChanged(REF sender, unsigned int state)
{
    if (sender == m_slider)
    {
        GetSystem()->GetMousePos(m_lastMouse);
        GetSystem()->RemoveSubscriber(ZWM_MOUSE_MOVE, 0u, this);
        if (state == ControlState::Pushed)
        {
            m_dragging = true;
            GetSystem()->AddSubscriber(ZWM_MOUSE_MOVE, 0u, this, 0.0f, true);
        }
        else
            m_dragging = false;
        return true;
    }
    return false;
}

void ZScrollbar::SetPosition(float position)
{
    if (position < 0.0f)
        position = 0.0f;
    else if (position > 1.0f)
        position = 1.0f;
    m_position = position * m_size;
    Update();
}

float ZScrollbar::GetPosition()
{
    return m_position / m_size;
}

void ZScrollbar::UpdateBarPos(float delta)
{
    if (delta != 0.0f)
    {
        m_position += delta;
        if (m_position < 0.0f)
            m_position = 0.0f;
        if (m_size < m_position)
            m_position = (float)m_size;
        Update();
    }
}

void ZScrollbar::Update()
{
    float position[3];
    ZGEOM* button = static_cast<ZGEOM*>(ResolveReference(m_slider));
    if (button)
    {
        button->m_pBaseGeom->GetPos(position);
        position[m_axis] = m_position - m_offset;
        button->SetPos(position);
    }
}

void ZScrollbar::SetBarSize(int size)
{
    m_size = size;
    Update();
}

void ZScrollbar::SetMoveAxis(int axis)
{
    m_axis = axis;
}

void ZScrollbar::SetSliderButton(REF ref)
{
    ZGEOM* button = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    if (button)
        m_offset = (int)button->m_pBaseGeom->Size()[m_axis];
    GetSystem()->RemoveSubscriber(ZWM_STATE_CHANGED, m_slider, this);
    m_slider = ref;
    SubscribeButtonState(this, m_slider);
}

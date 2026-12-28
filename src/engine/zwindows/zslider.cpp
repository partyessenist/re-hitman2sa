#include "engine/geomsbase/zgroup_inline.h"
#include "engine/geomsbase/baseevent.h"
#include "engine/zwindows/zslider.h"
#include "engine/zwindows/controlstate.h"
#include "engine/zwindows/zbutton.h"
#include "engine/zwindows/winsys.h"
#include "engine/zstdlib/reftab_run.h"
#include "engine/zwindows/label_inline.h"
#include "engine/zwindows/control_inline.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"

__declspec(dllexport) ZGEOMCLASSINFO ZSlider_ClassInfo("ZSlider", sizeof(ZSlider), "ZCONTROL", ZSlider::TypeID, 0, 0,
    ZGEOMAllocator<ZSlider>::AllocOne);

ZSlider::ZSlider(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZCONTROL(info, name, base), m_min(0), m_max(1), m_position(0),
      m_button(0), m_track(0), m_labels(4), m_dragging(false)
{
}

ZSlider::~ZSlider()
{
}

void ZSlider::CopyDataBlock(DBLK* block)
{
    ZCONTROL::CopyDataBlock(block);
    unsigned int length;
    block->Get(&m_min, 1);
    block->Get(&m_max, 1);
    block->Get(&m_steps, 1);
    block->Get(&length, 1);
    if (block->GetType() == DataTag::GeomRefTab)
        block->Get(&m_labels);
    block->NextBlock();
    m_length = (float)length;
}

void ZSlider::CopyData(const ZGEOM* source)
{
    ZCONTROL::CopyData(source);
    m_steps = static_cast<const ZSlider*>(source)->m_steps;
}

ZGEOM* ZSlider::Duplicate(ZGROUP* parent, DBLK* block, char* name, char* type, int recursive)
{
    return ZCONTROL::Duplicate(parent, block, name, type, recursive != 0);
}

void ZSlider::ClassInit()
{
    m_offset = 16;
    ZCONTROL::ClassInit();
    for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
    {
        ZGEOM* child = geom->m_pExtraGeom;
        if (child->IsDerivedFrom(ZBUTTON::TypeID))
        {
            m_button = g_pSysInterface->m_engine->GeomPtrToRef(child);
            SubscribeButtonState(this, m_button);
            break;
        }
    }
    for (geom = m_last; ForNotGroupsCheck(geom); geom = geom->GetPrev())
    {
        ZGEOM* child = geom->m_pExtraGeom;
        if (child && child->IsDerivedFrom(ZWINOBJ::TypeID) && static_cast<ZWINOBJ*>(child)->m_type == ControlState::AlwaysVisible)
        {
            ZWINOBJ* track = static_cast<ZWINOBJ*>(child);
            m_track = g_pSysInterface->m_engine->GeomPtrToRef(track);
            float size[3];
            track->m_pBaseGeom->GetSize(size);
            float buttonWidth = 0;
            if (m_button)
            {
                float extent[3];
                ZGEOM* button = g_pSysInterface->m_engine->GeomRefToPtr(m_button);
                button->m_pBaseGeom->GetSize(extent);
                buttonWidth = extent[0] * 2;
            }
            if (m_length == 0)
            {
                m_length = size[0] * 2 - buttonWidth;
                track->m_pBaseGeom->GetPos(size);
                size[0] -= buttonWidth;
                track->SetPos(size);
            }
            else
            {
                float scale[2] = { (buttonWidth + m_length) / size[0] * 0.5f, 1.0f };
                track->SetScale(scale, false);
                track->m_pBaseGeom->GetPos(size);
                size[0] -= buttonWidth * 2;
                track->SetPos(size);
            }
            break;
        }
    }
    SetSteps(m_steps);
    SetValue(0, false);
}

bool ZSlider::OnStateChanged(REF sender, unsigned int state)
{
    if (sender == m_button)
    {
        switch (state)
        {
        case ControlState::Pushed:
            {
                float point[2];
                GetSystem()->GetMousePos(point);
                m_mouseX = point[0];
                m_dragging = true;
            }
            // Fall through to the focus key subscriptions.
        case ControlState::Focused:
            GetSystem()->AddSubscriber(ZWM_KEY_DOWN | ZWM_KEY_PRESS, unsigned(ZWK_LEFT), this, 10.0f, true);
            GetSystem()->AddSubscriber(ZWM_KEY_DOWN | ZWM_KEY_PRESS, unsigned(ZWK_RIGHT), this, 10.0f, true);
            break;
        case ControlState::Normal:
            GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN | ZWM_KEY_PRESS, unsigned(ZWK_LEFT), this);
            GetSystem()->RemoveSubscriber(ZWM_KEY_DOWN | ZWM_KEY_PRESS, unsigned(ZWK_RIGHT), this);
            if (m_dragging)
            {
                m_dragging = false;
                NotifyChange();
            }
            break;
        }
    }
    return false;
}

bool ZSlider::OnMouseMove(float* point)
{
    float previous = m_position;
    UpdateSlidePos((point[0] - m_mouseX) / m_length);
    m_mouseX -= (previous - m_position) * m_length;
    return ZCONTROL::OnMouseMove(point);
}

bool ZSlider::OnKeyPress(unsigned int key)
{
    if (key == ZWK_LEFT)
    {
        UpdateSlidePos(-m_step);
        return true;
    }
    if (key == ZWK_RIGHT)
    {
        UpdateSlidePos(m_step);
        return true;
    }
    return ZCONTROL::OnKeyPress(key);
}

void ZSlider::SetSteps(int steps)
{
    m_steps = steps;
    m_step = 1.0f / (steps - 1);
}

int ZSlider::GetValue()
{
    return (int)((m_max - m_min) * m_position + m_min + 1.0f / 8192);
}

void ZSlider::UpdateSlidePos(float delta)
{
    if (delta != 0)
    {
        m_position += delta;
        if (m_position < 0)
            m_position = 0;
        if (m_position > 1)
            m_position = 1;
        Update(true);
    }
}

bool ZSlider::SetValue(int value, bool notify)
{
    if (value < m_min || value > m_max)
        return false;
    m_position = (float)(value - m_min) / (m_max - m_min);
    Update(notify);
    return true;
}

void ZSlider::Update(bool notify)
{
    float position[3];
    ZGEOM* button = g_pSysInterface->m_engine->GeomRefToPtr(m_button);
    if (button)
    {
        int x = (int)(m_length * m_position - m_offset);
        button->m_pBaseGeom->GetPos(position);
        if (position[0] != x)
        {
            position[0] = (float)x;
            button->SetPos(position);
            if (notify)
                NotifyChange();
        }
    }
}

void ZSlider::NotifyChange()
{
    GetSystem()->Notify(ZWM_SLIDER_CHANGE, g_pSysInterface->m_engine->GeomPtrToRef(this),
        (unsigned int)GetValue(), ControlOwner(this));
}

void ZSlider::SetState(unsigned int state)
{
    ZCONTROL::SetState(state);
    for (ZBaseGeom* geom = m_first; ForGroupsCheck(geom); geom = geom->Next)
    {
        ZGEOM* child = geom->m_pExtraGeom;
        if (child->IsDerivedFrom(ZCONTROL::TypeID))
            static_cast<ZCONTROL*>(child)->SetState(state);
    }
}

void ZSlider::SetExtraText(const char* text)
{
    REFTAB* labels = &m_labels;
    if (labels)
    {
        RefRun run;
        REH2_FOR_EACH_REF(labels, run, ref)
        {
            ZGEOM* object = g_pSysInterface->m_engine->GeomRefToPtr(ref);
            if (object && object->IsDerivedFrom(ZCHAROBJ::TypeID))
                SetWindowLabel(static_cast<ZCHAROBJ*>(object), text);
            else
                labels->RunDelRef(&run);
        }
    }
}

bool ZSlider::Save(ZSaveGame* save)
{
    if (!ZCONTROL::Save(save))
        return false;
    *save << m_min;
    *save << m_max;
    *save << m_steps;
    *save << m_step;
    *save << m_position;
    *save << m_length;
    *save << m_offset;
    *save << m_button;
    *save << m_track;
    *save << m_labels;
    *save << m_mouseX;
    return true;
}

bool ZSlider::Load(ZLoadGame* load)
{
    if (!ZCONTROL::Load(load))
        return false;
    *load >> m_min;
    *load >> m_max;
    *load >> m_steps;
    *load >> m_step;
    *load >> m_position;
    *load >> m_length;
    *load >> m_offset;
    *load >> m_button;
    *load >> m_track;
    *load >> m_labels;
    *load >> m_mouseX;
    return true;
}

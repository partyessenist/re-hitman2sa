#include "hitman2/gui/gfxhandler_hitman2.h"
#include "engine/zwindows/controlstate_inline.h"
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/zpanel.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/geomresourceid.h"
#include "engine/system/sysinterface.h"
#include "engine/system/module_debug.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/geomsbase/zcamera.h"
#include "engine/zwindows/window_projection_inline.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/zwindows/wingfx_inline.h"

static const unsigned int HM2ControlGraphics = ControlState::Normal | ControlState::Pushed |
    ControlState::Focused | ControlState::Disabled | ControlState::AlwaysVisible;

__declspec(dllexport) ZGEOMCLASSINFO CGfxHandlerHitman2_ClassInfo("CGfxHandlerHitman2", sizeof(CGfxHandlerHitman2), "ZWinGfxHandler", CGfxHandlerHitman2::TypeID,
    0, 0, ZGEOMAllocator<CGfxHandlerHitman2>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO CHM2Button_ClassInfo("CHM2Button", sizeof(CHM2Button), "ZBUTTON", CHM2Button::TypeID,
    0, 0, ZGEOMAllocator<CHM2Button>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO CHM2Slider_ClassInfo("CHM2Slider", sizeof(CHM2Slider), "ZSlider", CHM2Slider::TypeID,
    0, 0, ZGEOMAllocator<CHM2Slider>::AllocOne);

__declspec(dllexport) ZGEOMCLASSINFO CHM2ButtonCustom_ClassInfo("CHM2ButtonCustom", sizeof(CHM2ButtonCustom), "CHM2Button", CHM2ButtonCustom::TypeID,
    0, 0, ZGEOMAllocator<CHM2ButtonCustom>::AllocOne);

CGfxHandlerHitman2::CGfxHandlerHitman2(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWinGfxHandler(info, name, base), m_selectButton(0)
{
}

CGfxHandlerHitman2::~CGfxHandlerHitman2()
{
}

void CGfxHandlerHitman2::CopyDataBlock(DBLK* block)
{
    ZWinGfxHandler::CopyDataBlock(block);
    block->Get(&m_selectionFrame, 1);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_selectButton, 1);
    block->NextBlock();
}

void CGfxHandlerHitman2::CopyData(const ZGEOM* source)
{
    ZWinGfxHandler::CopyData(source);
    m_selectionFrame = static_cast<const CGfxHandlerHitman2*>(source)->m_selectionFrame;
}

CHM2Button* CGfxHandlerHitman2::CreateTextButton(ZWINGROUP* parent, const char* text,
    unsigned int id, unsigned int alignment, unsigned int width, unsigned int height, int offset)
{
    CHM2Button* button = static_cast<CHM2Button*>(
        parent->CreateResourceGeom("TextButton", GeomResourceId::TextButton,
            CHM2Button::TypeID, false, true));
    if (button)
    {
        ZCHAROBJ* label = CreateText(button, text);
        label->SetType(ControlState::Text);
        button->SetDimensions(width, height, offset);
        FinishTextButton(button, label, id, alignment);
    }
    return button;
}

void CHM2Control::HM2CopyDataBlock(DBLK* block)
{
    block->Get(&m_width, 1);
    block->Get(&m_height, 1);
    block->Get(&m_offset, 1);
    block->NextBlock();
}

void CHM2Control::HM2CopyData(const CHM2Control* source)
{
    m_width = source->m_width;
    m_height = source->m_height;
}

bool CHM2Control::HM2Save(ZSaveGame* save)
{
    *save << m_width;
    *save << m_height;
    return true;
}

bool CHM2Control::HM2Load(ZLoadGame* load)
{
    *load >> m_width;
    *load >> m_height;
    return true;
}

ZFRAME* CHM2Control::GetSelectionFrame() const
{
    CGfxHandlerHitman2* handler = static_cast<CGfxHandlerHitman2*>(
        GetBaseControl()->GetSystem()->GetGfxHandler());
    unsigned int ref = handler->m_selectionFrame;
    return static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
}

unsigned int CHM2Control::GetStateColor(unsigned int state) const
{
    ZWinGfxHandler* handler = GetBaseControl()->GetSystem()->GetGfxHandler();
    unsigned int color;
    return LookupControlColor(handler, state, color) ? color : ControlFallbackColor;
}

static inline void PositionFrame(CHM2Control* owner, ZFRAME* frame)
{
    frame->SetSize(owner->m_width, owner->m_height);
    ZWINDOWS* system = owner->GetBaseControl()->GetSystem();
    // The width multiplier stays in x87 precision up to the position argument.
    double scale = system->m_widthScale;
    float left = scale * owner->m_offset;
    frame->SetPos(left, 2.0f, 0);
}

void CHM2Control::HM2UpdateStateGraphics(unsigned int state)
{
    ZCONTROL* control = GetBaseControl();
    ZFRAME* frame = GetSelectionFrame();
    if (frame)
    {
        if (state & ControlState::Focused)
        {
            control->AttachGeom(frame, false, true);
            PositionFrame(this, frame);
            frame->Hide(false);
        }
        else if (frame->Parent() == GetBaseControl())
            frame->Hide(true);
        frame->RecalcMaxMin();
    }
    unsigned int color = GetStateColor(state);
    for (ZBaseGeom* geom = control->m_first; geom; geom = geom->Next)
    {
        if (geom->IsDerivedFrom(ZCHAROBJ::TypeID))
            static_cast<ZCHAROBJ*>(geom->m_pExtraGeom)->SetColor(color);
        else
            control->HideNonStateObject(state, geom);
    }
}

ZWINOBJ* CHM2Control::GetSubObject()
{
    for (ZBaseGeom* geom = GetBaseControl()->m_first; geom; geom = geom->Next)
        if (geom->IsDerivedFrom(ZWINOBJ::TypeID))
            return static_cast<ZWINOBJ*>(geom->m_pExtraGeom);
    return 0;
}

void CHM2Control::CalcPosScale(ZCAMERA* camera, const float* matrix, const float* position,
    float (&pos)[3], float (&scale)[3], float (&axes)[9])
{
    mcpy(axes, matrix);
    vcpy(pos, position);
    float viewport[4];
    WindowViewportPosition(camera, pos, viewport);

    float objectScale[2];
    const float* src = GetSubObject()->m_scale;
    objectScale[0] = src[0];
    objectScale[1] = src[1];
    WindowViewportScale(camera, pos, viewport, objectScale, scale);
}

void CHM2Control::GetHM2MouseColi(SMouseColi* hit, float* position, float* matrix)
{
    float local[3], pos[3], scale[3], axes[9];
    vadd(local, position, GetBaseControl()->m_pBaseGeom->Pos());
    float aspect = GetBaseControl()->GetSystem()->m_widthScale;
    float width = m_width * aspect * 0.5f;
    float height = m_height * 0.5f;
    CalcPosScale(hit->camera, matrix, local, pos, scale, axes);
    float low[3], high[3];
    low[0] = pos[0] + m_offset * aspect + width;
    low[1] = pos[1] + height;
    high[0] = low[0];
    high[1] = low[1];
    low[0] -= width;
    low[1] -= height;
    high[0] += width;
    high[1] += height * 2.0f;
    if (hit->CloserHit(low, high, pos[2]))
    {
        hit->SetTarget(GetSubObject());
        vcpy(hit->position, GetBaseControl()->m_pBaseGeom->Pos());
    }
}

void CHM2Control::SetDimensions(unsigned int width, unsigned int height, int offset)
{
    m_width = width;
    m_height = height;
    m_offset = offset;
    ZFRAME* frame = GetSelectionFrame();
    if (frame)
    {
        PositionFrame(this, frame);
        frame->RecalcMaxMin();
    }
}

CHM2Button::CHM2Button(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZBUTTON(info, name, base)
{
}

void CHM2Button::CopyDataBlock(DBLK* block)
{
    ZBUTTON::CopyDataBlock(block);
    HM2CopyDataBlock(block);
}

void CHM2Button::CopyData(const ZGEOM* source)
{
    ZBUTTON::CopyData(source);
    if (source->IsDerivedFrom(CHM2Button::TypeID))
        HM2CopyData(static_cast<const CHM2Button*>(source));
}

void CHM2Button::ClassInit()
{
    ZBUTTON::ClassInit();
    m_graphics = HM2ControlGraphics;
}

// Both initializers share the Windows body at 0x534390.
void CHM2Button::ClassInit2()
{
    ZBUTTON::ClassInit2();
    m_graphics = HM2ControlGraphics;
}

void CHM2Slider::ClassInit2()
{
    ZSlider::ClassInit2();
    m_graphics = HM2ControlGraphics;
}

bool CHM2Button::Save(ZSaveGame* save)
{
    if (!ZBUTTON::Save(save))
        return false;
    return HM2Save(save);
}

bool CHM2Button::Load(ZLoadGame* load)
{
    if (!ZBUTTON::Load(load))
        return false;
    return HM2Load(load);
}

void CHM2Button::UpdateStateGraphics(unsigned int state)
{
    if (m_flags & ControlFlag::Visible)
        HM2UpdateStateGraphics(state);
}

void CHM2Button::GetMouseColi(SMouseColi* coli, float* position, float* matrix)
{
    GetHM2MouseColi(coli, position, matrix);
}

CHM2Slider::CHM2Slider(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZSlider(info, name, base)
{
}

void CHM2Slider::CopyDataBlock(DBLK* block)
{
    ZSlider::CopyDataBlock(block);
    HM2CopyDataBlock(block);
}

void CHM2Slider::CopyData(const ZGEOM* source)
{
    ZSlider::CopyData(source);
    if (source->IsDerivedFrom(CHM2Slider::TypeID))
        HM2CopyData(static_cast<const CHM2Slider*>(source));
}

void CHM2Slider::ClassInit()
{
    ZSlider::ClassInit();
    m_graphics = HM2ControlGraphics;
}

bool CHM2Slider::Save(ZSaveGame* save)
{
    if (!ZSlider::Save(save))
        return false;
    return HM2Save(save);
}

bool CHM2Slider::Load(ZLoadGame* load)
{
    if (!ZSlider::Load(load))
        return false;
    return HM2Load(load);
}

void CHM2Slider::UpdateStateGraphics(unsigned int state)
{
    if (m_flags & ControlFlag::Visible)
        HM2UpdateStateGraphics(state);
}

void CHM2Slider::GetMouseColi(SMouseColi* coli, float* position, float* matrix)
{
    ZSlider::GetMouseColi(coli, position, matrix);
    GetHM2MouseColi(coli, position, matrix);
}

CHM2ButtonCustom::CHM2ButtonCustom(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : CHM2Button(info, name, base)
{
}

ZFRAME* CHM2ButtonCustom::GetSelectionFrame() const
{
    return static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr(m_style.frame));
}

unsigned int CHM2ButtonCustom::GetStateColor(unsigned int state) const
{
    switch (state)
    {
    case ControlState::Normal:
        return m_style.normal;
    case ControlState::Pushed:
        return m_style.pushed;
    case ControlState::Hover:
        ModuleDebugBreak();
        // fall through
    case ControlState::Focused:
        return m_style.focused;
    case ControlState::Checked:
        ModuleDebugBreak();
        // fall through
    case ControlState::Disabled:
        return m_style.disabled;
    default:
        return ControlFallbackColor;
    }
}

void CHM2ButtonCustom::CopyDataBlock(DBLK* block)
{
    CHM2Button::CopyDataBlock(block);
    block->Get(&m_style.normal, 1);
    block->Get(&m_style.pushed, 1);
    block->Get(&m_style.focused, 1);
    block->Get(&m_style.disabled, 1);
    block->Get(&m_style.frame, 1);
    block->NextBlock();
}

void CHM2ButtonCustom::CopyData(const ZGEOM* source)
{
    CHM2Button::CopyData(source);
    if (source->IsDerivedFrom(CHM2ButtonCustom::TypeID))
    {
        const CHM2ButtonCustom* button = static_cast<const CHM2ButtonCustom*>(source);
        m_style.normal = button->m_style.normal;
        m_style.pushed = button->m_style.pushed;
        m_style.focused = button->m_style.focused;
        m_style.disabled = button->m_style.disabled;
        m_style.frame = button->m_style.frame;
    }
}

bool CHM2ButtonCustom::Save(ZSaveGame* save)
{
    if (!CHM2Button::Save(save))
        return false;
    save->Add(&m_style, sizeof(m_style));
    return true;
}

bool CHM2ButtonCustom::Load(ZLoadGame* load)
{
    if (!CHM2Button::Load(load))
        return false;
    load->Get(&m_style, sizeof(m_style));
    return true;
}

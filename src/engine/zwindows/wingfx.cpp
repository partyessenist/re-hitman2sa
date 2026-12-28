#include "engine/system/sysinterface.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/zwindows/controlstate.h"
#include "engine/zwindows/wingfx.h"
#include "engine/zwindows/zbutton.h"
#include "engine/zwindows/zlineobj.h"
#include "engine/zwindows/zpanel.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/enginedata/geomresourceid.h"
#include "engine/zstdlib/dblk.h"
#include "engine/zstdlib/dbtags.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zwindows/wingfx_inline.h"

__declspec(dllexport) ZGEOMCLASSINFO ZWinGfxHandler_ClassInfo("ZWinGfxHandler", sizeof(ZWinGfxHandler), "ZWINGROUP", 0x100047,
    0, 0, ZGEOMAllocator<ZWinGfxHandler>::AllocOne);

ZWinGfxHandler::ZWinGfxHandler(ZGEOMCLASSINFO* info, const char* name, ZBaseGeom* base)
    : ZWINGROUP(info, name, base)
{
}

ZWinGfxHandler::~ZWinGfxHandler()
{
}

void ZWinGfxHandler::ClassInit()
{
    ZWINGROUP::ClassInit();
    Hide(true);
}

void ZWinGfxHandler::CopyDataBlock(DBLK* block)
{
    ZWINGROUP::CopyDataBlock(block);
    block->Get(&m_horiScrollbar, 1);
    block->Get(&m_vertScrollbar, 1);
    block->Get(&m_checkButton, 1);
    block->Get(&m_frame[FrameBackLight], 1);
    if (block->GetType() == DataTag::GeomRef)
        block->Get(&m_frame[FrameBorder], 1);
    else
        m_frame[FrameBorder] = 0;
    block->Get(&m_clickSnd, 1);
    block->Get(&m_hoverSnd, 1);
    block->Get(&m_defaultFont, 1);
    block->Get(&m_colors.normal, 1);
    block->Get(&m_colors.hover, 1);
    block->Get(&m_colors.focused, 1);
    block->Get(&m_colors.pushed, 1);
    block->Get(&m_colors.disabled, 1);
    block->Get(&m_colors.checked, 1);
    block->Get(&m_yes);
    block->Get(&m_no);
    block->NextBlock();
}

static inline void CopyControlColors(ControlColors& target, const ControlColors& source)
{
    target.normal = source.normal;
    target.hover = source.hover;
    target.focused = source.focused;
    target.pushed = source.pushed;
    target.disabled = source.disabled;
    target.checked = source.checked;
}

void ZWinGfxHandler::CopyData(const ZGEOM* source)
{
    ZWINGROUP::CopyData(source);
    const ZWinGfxHandler* handler = static_cast<const ZWinGfxHandler*>(source);
    m_horiScrollbar = handler->m_horiScrollbar;
    m_vertScrollbar = handler->m_vertScrollbar;
    m_checkButton = handler->m_checkButton;
    m_frame[FrameBackLight] = handler->m_frame[FrameBackLight];
    m_frame[FrameBorder] = handler->m_frame[FrameBorder];
    m_clickSnd = handler->m_clickSnd;
    m_hoverSnd = handler->m_hoverSnd;
    m_defaultFont = handler->m_defaultFont;
    CopyControlColors(m_colors, handler->m_colors);
    m_yes = handler->m_yes;
    m_no = handler->m_no;
}

static inline void InitWindowText(ZCHAROBJ* object, ZFONT* font, const unsigned int& color)
{
    object->ClassInit();
    object->m_pBaseGeom->SetControl(BaseGeomControl::EventsInitialized, 0);
    object->SetFont(font);
    object->SetColor(color);
}

static inline void FinishWindowText(ZCHAROBJ* object, const char* text)
{
    if (*text == '%')
        object->SetText(text + 1);
    else
        object->SetText(text);
    object->ClassInit2();
}

ZCHAROBJ* ZWinGfxHandler::CreateText(ZWINGROUP* parent, const char* text)
{
    ZFONT* font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(m_defaultFont));
    if (!font)
        return 0;
    ZCHAROBJ* object = static_cast<ZCHAROBJ*>(
        parent->CreateResourceGeom("Text", GeomResourceId::Text, ZCHAROBJ::TypeID, false, true));
    if (object)
    {
        InitWindowText(object, font, m_colors.normal);
        FinishWindowText(object, text);
    }
    return object;
}

ZLINEOBJ* ZWinGfxHandler::CreateMultiLineText(ZWINGROUP* parent, const char* text, unsigned int width)
{
    ZFONT* font = static_cast<ZFONT*>(g_pSysInterface->m_engine->GeomRefToPtr(m_defaultFont));
    if (!font)
        return 0;
    ZLINEOBJ* object = static_cast<ZLINEOBJ*>(parent->CreateGeom("MultiLineText", "ZLINEOBJ", false, true));
    if (object)
    {
        InitWindowText(object, font, m_colors.normal);
        object->SetWidth(width);
        FinishWindowText(object, text);
    }
    return object;
}

ZBUTTON* ZWinGfxHandler::CreateTextButton(ZWINGROUP* parent, const char* text, unsigned int id, unsigned int alignment)
{
    ZBUTTON* button = static_cast<ZBUTTON*>(parent->CreateGeom("TextButton", "ZBUTTON", false, true));
    if (button)
    {
        // Both platforms assign the first color twice.
        button->m_colors.normal = m_colors.normal;
        CopyControlColors(button->m_colors, m_colors);
        button->m_colorText = true;
        ZCHAROBJ* label = CreateText(button, text);
        label->SetType(ControlState::Text);
        FinishTextButton(button, label, id, alignment);
    }
    return button;
}

ZFRAME* ZWinGfxHandler::CreateFrame(ZWINGROUP* parent, unsigned int width, unsigned int height, unsigned int type)
{
    ZFRAME* frame = static_cast<ZFRAME*>(g_pSysInterface->m_engine->GeomRefToPtr(
        type == FrameBackLight ? m_frame[FrameBackLight] : m_frame[FrameBorder]));
    if (frame)
    {
        float position[3] = { 0, 0, 0 };
        float matrix[9];
        mreset(matrix);
        frame = static_cast<ZFRAME*>(frame->DuplicateInit(parent, matrix, position, 0, 0, 0, false));
        frame->SetSize(width, height);
    }
    return frame;
}

// Shared reconstruction of the three local position arrays.
static inline void SetDialogPosition(ZGEOM* object, float x, float y, float z)
{
    float position[3] = { x, y, z };
    object->SetPos(position);
}

ZPANEL* ZWinGfxHandler::CreateSimpleDialog(ZWINGROUP* parent, ZCONTROL*, const char* text,
    unsigned int id, unsigned int, unsigned int width)
{
    ZPANEL* dialog = static_cast<ZPANEL*>(parent->CreateGeom("Dialog", "ZPANEL", false, true));
    if (!dialog)
        return 0;
    ZLINEOBJ* lines = CreateMultiLineText(dialog, text, width);
    if (!lines)
    {
        delete dialog;
        return 0;
    }
    unsigned int height = (unsigned int)(lines->m_pBaseGeom->Size()[1] * 2);
    ZFRAME* frame = CreateFrame(dialog, width + 20, height + 40, FrameBackLight);
    if (!frame)
    {
        delete dialog;
        return 0;
    }
    frame->SetPos(0, 0, 100);
    unsigned int w = (unsigned int)(frame->m_pBaseGeom->Size()[0] * 2);
    unsigned int h = (unsigned int)(frame->m_pBaseGeom->Size()[1] * 2);
    lines->SetPos(w / 2, h / 2 - 8, 80);
    lines->SetAlignment(WindowAlign::CenterX | WindowAlign::CenterY);
    // Both buttons use Yes and the first control ID. Only the alignment changes.
    ZBUTTON* left = CreateTextButton(dialog, m_yes, id, WindowAlign::Left | WindowAlign::Bottom);
    ZBUTTON* right = CreateTextButton(dialog, m_yes, id, WindowAlign::Right | WindowAlign::Bottom);
    // Both targets test only this combination of failed button allocations.
    if (!left && right)
    {
        delete dialog;
        return 0;
    }
    SetDialogPosition(left, w / 2 - 8, h - 12, 80);
    SetDialogPosition(right, w / 2 + 8, h - 12, 80);
    SetDialogPosition(dialog,
        ((unsigned int)(g_pSysInterface->m_displayWidth - parent->m_pBaseGeom->Pos()[0]) - w) / 2,
        ((unsigned int)(g_pSysInterface->m_displayHeight - parent->m_pBaseGeom->Pos()[1]) - h) / 2, 0);
    return dialog;
}

char* PARAMSTR_ZWINGFXHANDLER =
    "ZGEOMREF HoriScrollbar;"
    "ZGEOMREF VertScrollbar;"
    "ZGEOMREF CheckButton;"
    "ZGEOMREF Frame;"
    "ZGEOMREF Frame2;"
    "SNDREF ClickSnd;"
    "SNDREF HoverSnd;"
    "ZGEOMREF DefaultFont;"
    "COLOR NormalClr;"
    "COLOR HoverClr;"
    "COLOR FocusClr;"
    "COLOR PushClr;"
    "COLOR DisabledClr;"
    "COLOR CheckedClr;"
    "CHAR* Yes;"
    "CHAR* No;";

#define REH2_OUT_OF_LINE_BASE_CON_ROUT
#define REH2_INLINE_TIME_CONVERSION
#include "engine/zwindows/winsys.h"
#include "engine/zwindows/windowalignment.h"
#include "engine/geomsbase/zsndobj.h"
#include "engine/geomsbase/zroom.h"
#include "engine/drawing/renderbase.h"
#include "engine/zwindows/zpanel.h"
#include "engine/zwindows/wingfx.h"
#include "engine/audio/audio.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsextend/zitem.h"
#include "engine/enginedata/resourcecollection.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include <stddef.h>
#include <string.h>
#include "engine/zstdlib/ztreftab.h"
#include "hitman2/gui/selectlist_inline.h"

#include "hitman2/gui/selectlistdraw.h"

__declspec(dllexport) ZROUTCLASSINFO ZWINGROUP_SelectListDraw_ClassInfo(
    "ZWINGROUP_SelectListDraw", sizeof(CSelectListDraw), 0, "SelectListDraw", "ZWINGROUP",
    0, EventType::Init | EventType::Init2 | EventType::End | RoutCase::UpdateWhenPaused,
    &ZEventBase::DoEvent, 0, ZRoutAllocator<CSelectListDraw>::AllocOne);

CSelectListDraw::CSelectListDraw()
    : m_visibility(0.0f), m_wave(0), m_focus(0), m_firstRow(0), m_selected(0),
      m_offset(0), m_visible(0), m_dirty(false), m_open(false), m_forceHide(false)
{
    memset(m_labels, 0, sizeof(m_labels));
    for (int i = 0; i < 5; ++i)
        m_labelPos[i][0] = m_labelPos[i][1] = m_labelPos[i][2] = 0;
    m_positions[0][0] = m_positions[0][1] = m_positions[0][2] = 0;
    m_positions[1][0] = m_positions[1][1] = m_positions[1][2] = 0;
    m_positions[2][0] = m_positions[2][1] = m_positions[2][2] = 0;
    m_positions[3][0] = m_positions[3][1] = m_positions[3][2] = 0;
}

void CSelectListDraw::SetPtrs(REF border, REF backlight, REF selectionBar,
                              REF upBorder, REF upBacklight,
                              REF downBorder, REF downBacklight)
{
    SetSelectListFrames(this, border, backlight, selectionBar);
    m_arrowUp.Resolve(upBorder, upBacklight);
    m_arrowDown.Resolve(downBorder, downBacklight);
}

void CSelectListDraw::ReadInput(DBREAD& input)
{
    m_x = input;
    m_y = input;
    REF border = input;
    REF backlight = input;
    REF selectionBar = input;
    REF upBorder = input;
    REF upBacklight = input;
    REF downBorder = input;
    REF downBacklight = input;
    SetPtrs(border, backlight, selectionBar, upBorder, upBacklight, downBorder, downBacklight);
    ReadSelectListSettings(this, input);
}

void CSelectListDraw::Init(ZWINGROUP*, DBREAD& input)
{
    ReadInput(input);
}

void CSelectListDraw::Init2()
{
    CreateSelectListLabels(this);
    m_hidden = !m_keep;
    m_highlight = false;
    m_width = m_frame.border->m_width + 2 * m_frame.border->m_tileSize;
    InitLocations();
    Open(false);
}

void CSelectListDraw::End()
{
}

void CSelectListDraw::FrameUpdate()
{
    UpdateSelectListFade(this);
}

void CSelectListDraw::Open(bool highlight)
{
    m_highlight = highlight;
    OpenSelectList(this);
    if (m_entries.Count())
        m_hidden = false;
    else
        m_hidden = (!m_keep) | m_hideEmpty;
    UpdateDisplay();
}

SEntry* CSelectListDraw::Close()
{
    m_open = false;
    if (!m_keep)
        m_hidden = true;
    return GetEntryNr(m_selected);
}

void CSelectListDraw::Hide(bool hidden, bool force)
{
    m_forceHide = force;
    m_hidden = hidden;
    UpdateDisplay();
}

void CSelectListDraw::AddEntry(SEntry* item)
{
    SEntry entry;
    CopySelectEntry(entry, item);
    m_entries.Add(entry, item->priority);
    if (!m_forceHide)
        m_hidden = false;
    SelectEntryAdded(this);
    if (m_entries.Count() == 1 && m_hideEmpty && m_fade)
    {
        m_visibility = 0;
        Activate(EventType::FrameUpdate);
        m_time = TIMETYPE();
        FrameUpdate();
    }
    UpdateDisplay();
}

void CSelectListDraw::Clear()
{
    ClearSelectList(this);
}

SEntry* CSelectListDraw::GetSelected()
{
    return GetEntryNr(m_selected);
}

void CSelectListDraw::RemoveEntry(SEntry* item)
{
    for (unsigned int i = 0; i != m_entries.Count(); ++i)
    {
        SEntry* entry = &m_entries.entries[i];
        if (SameSelectEntry(item, entry))
        {
            m_entries.RemoveOrdered(i);
            m_dirty = true;
            if (m_selected < i)
                break;
            if (m_selected > i)
                --m_selected;
            else if (m_selected == i && m_entries.Count() && m_selected > 0)
            {
                if (m_selected == m_entries.Count() && (int)m_entries.Count() >= m_labelCount &&
                    m_focus == m_labelCount - 1)
                {
                    if (!m_firstRow)
                        m_firstRow = m_entries.Count() - 1;
                    else
                        --m_firstRow;
                    --m_selected;
                }
                else if (m_focus)
                    --m_focus;
                else
                    --m_selected;
            }
            break;
        }
    }
    if (!m_entries.Count())
    {
        m_hidden = m_hideEmpty;
        m_selected = 0;
        m_focus = 0;
    }
    UpdateDisplay();
}

void CSelectListDraw::ToggleHighlight()
{
    m_highlight = !m_highlight;
    UpdateDisplay();
}

void CSelectListDraw::Highlight(bool highlight)
{
    m_highlight = highlight;
    if (!highlight)
    {
        for (int i = 0; i < m_visible && i < m_labelCount; ++i)
            m_labels[i]->SetColor(0u);
    }
    else
        BeginSelectListFade(this);
    UpdateDisplay();
}

int CSelectListDraw::Count()
{
    return m_entries.Count();
}

void CSelectListDraw::SetAbs(SEntry* item)
{
    for (unsigned int i = 0; i != m_entries.Count(); ++i)
    {
        SEntry* entry = &m_entries.entries[i];
        if (SameSelectEntry(item, entry))
        {
            SetSelectListIndex(this, i);
            break;
        }
    }
    UpdateDisplay();
}

void CSelectListDraw::FocusNum(int index)
{
    if (index == m_focus || index >= m_labelCount || index >= m_entries.Count())
        return;
    MoveSelectListFocus(this, index);
}

void CSelectListDraw::SetVisibility(float amount)
{
    int alpha = (int)(amount * 255.0f);
    SetSelectListAlpha(m_geom, alpha);
    m_arrowUp.backlight->SetAlpha(alpha);
    m_arrowDown.backlight->SetAlpha(alpha);
}

void CSelectListDraw::InitLocations()
{
    m_frameY = m_y;
    m_frameWidth = m_width;
    m_spacing = m_frameWidth - m_frame.border->m_pBaseGeom->Size()[0] * 2.0f;
    float x = g_pSysInterface->m_currentRender->GetSizeX();
    if (m_x > 320.0f)
    {
        float scale = GetSystem()->m_widthScale;
        m_frameX = float_ceil(640.0f - (640.0f - m_x) * scale);
        x = x - (640.0f - m_x - m_frameWidth) - m_frameWidth;
    }
    else
    {
        m_frameX = float_ceil(m_x * GetSystem()->m_widthScale);
        x = m_frameX;
    }
    for (int i = 0; i < m_labelCount; ++i)
    {
        m_labelPos[i][1] = m_y;
        if (m_alignRight)
        {
            m_labels[i]->SetAlignment(WindowAlign::Right);
            if (m_alignment & WindowAlign::Right)
                m_labelPos[i][0] = x - 6.0f;
            else
                m_labelPos[i][0] = x + m_frameWidth;
        }
        else
        {
            m_labels[i]->SetAlignment(WindowAlign::Left);
            if (m_alignment & WindowAlign::Right)
                m_labelPos[i][0] = x - m_frameWidth;
            else
                m_labelPos[i][0] = x + 6.0f;
        }
    }
    m_positions[1][0] = m_alignment & WindowAlign::Right ? x - 4.0f : x + 4.0f;
    vset(m_positions[0], x, m_frameY, 0.0f);
    if (m_alignRight)
    {
        vset(m_positions[2], x - 16.0f, m_y - 10.0f - 2.0f, 0.0f);
        vset(m_positions[3], x - 16.0f, m_y + 10.0f, 0.0f);
    }
    else
    {
        vset(m_positions[2], x + 5.0f, m_y - 10.0f - 2.0f, 0.0f);
        vset(m_positions[3], x + 5.0f, m_y + 10.0f, 0.0f);
    }
}

inline void CSelectListDraw::PlayScrollSound()
{
    g_pSysInterface->m_engine->m_pRoot->AddSound2d(m_wave);
}

void CSelectListDraw::SelectNext()
{
    SelectListNext(this);
}

void CSelectListDraw::SelectPrev()
{
    SelectListPrev(this);
}

void CSelectListDraw::UpdateDisplay()
{
    BeginSelectListFade(this);
    m_visible = m_entries.Count();
    int y = 0;
    ResizeSelectList(this);
    if (m_open && !m_forceHide)
    {
        if ((m_visible > 1 || (m_visible == 1 && m_highlightSingle)) && m_highlight)
            m_showFrame = true;
        else
            m_showFrame = false;
        ScrollSelectList(this);
        for (int i = 0; i < m_visible && i < m_labelCount; ++i)
        {
            ShowListEntry(this, i);
            m_labelPos[i][1] = m_frameY + y;
            y += m_margin;
        }
    }
    else if (!m_open)
    {
        // Both builds refresh alternate labels on the closed path.
        for (int i = 0; i < m_visible && i < m_labelCount; i += 2)
        {
            ShowSelectedEntry(this, i);
            if (m_alignRight)
            {
                m_labels[i]->SetAlignment(WindowAlign::Right);
                vset(m_labelPos[i], m_frameWidth - m_spacing, y, 0.0f);
            }
            else
            {
                m_labels[i]->SetAlignment(WindowAlign::Left);
                vset(m_labelPos[i], -m_frameWidth - m_spacing, y, 0.0f);
            }
            m_labels[i]->SetColor(0u);
            y += m_margin;
        }
    }
    UpdateArrows();
}

void CSelectListDraw::UpdateArrows()
{
    int rows = m_entries.Count() < m_labelCount ? m_entries.Count() : m_labelCount;
    m_positions[2][1] = m_frameY - 10.0f - 2.0f;
    m_positions[3][1] = m_frameY + m_margin * rows + 10.0f;
    if (m_entries.Count() > m_labelCount)
    {
        if (!m_firstRow)
        {
            m_showUp = false;
            m_showDown = true;
        }
        else if (m_firstRow == m_entries.Count() - m_labelCount)
        {
            m_showDown = false;
            m_showUp = true;
        }
        else
        {
            if (m_entries.Count() - m_firstRow > m_labelCount)
                m_showDown = true;
            else
                m_showDown = false;
            if (m_firstRow > 0)
                m_showUp = true;
            else
                m_showDown = false; // Windows clears the lower arrow here too.
        }
    }
    else
    {
        m_showDown = false;
        m_showUp = false;
    }
}

char* CSelectListDraw::GetStringNr(unsigned int index)
{
    if (m_entries.Count())
    {
        SEntry* entry = &m_entries.entries[index];
        if (entry)
            return entry->text;
    }
    return "";
}

SEntry* CSelectListDraw::GetEntryNr(unsigned int index)
{
    if (m_entries.Count() > index)
        return &m_entries.entries[index];
    return 0;
}

MYSTR CSelectListDraw::GetString(unsigned int ref)
{
    if (!ref)
        return SelectListShortName("Nothing");
    ZItemTemplate* info = SelectListItemTemplate(ref);
    if (info)
        return SelectListShortName(objectName(info));
    return "[invalid item]";
}

void CSelectListDraw::SetModified(bool modified)
{
    m_frame.SetModified(modified);
    m_selectionBar->m_positionChanged = modified;
    m_arrowUp.SetModified(modified);
    m_arrowDown.SetModified(modified);
    for (int i = 0; i < m_labelCount; ++i)
        m_labels[i]->m_positionChanged = modified;
}

void CSelectListDraw::Draw(ZRender* render, ZCAMERA* camera, const float*, const float*)
{
    if (m_hidden || !Count())
        return;
    float matrix[9];
    mreset(matrix);
    if (m_showFrame)
    {
        m_positions[1][1] = m_frameY + m_focus * m_margin + 4.0f;
        m_selectionBar->Draw(render, camera, matrix, m_positions[1]);
    }
    m_frame.Draw(render, camera, matrix, m_positions[0]);
    for (int i = 0; i < m_visible && i < m_labelCount; ++i)
        m_labels[i]->Draw(render, camera, matrix, m_labelPos[i]);
    if (m_showUp)
        m_arrowUp.Draw(render, camera, matrix, m_positions[2]);
    if (m_showDown)
        m_arrowDown.Draw(render, camera, matrix, m_positions[3]);
}

bool CSelectListDraw::Save(ZSaveGame* save)
{
    CWinEvent<ZWINGROUP>::Save(save);
    *save << m_visibility;
    *save << m_time;
    for (int i = 0; i < m_labelCount; ++i)
    {
        *save << g_pSysInterface->m_engine->GeomPtrToRef(m_labels[i]);
        *save << m_labelPos[i];
    }
    *save << m_focus;
    *save << m_firstRow;
    *save << m_selected;
    *save << m_offset;
    *save << m_visible;
    *save << m_frameWidth;
    *save << m_frameX;
    *save << m_frameY;
    *save << m_spacing;
    *save << m_positions[0];
    *save << m_positions[1];
    *save << m_positions[2];
    *save << m_positions[3];
    *save << m_hidden;
    *save << m_dirty;
    *save << m_open;
    *save << m_highlight;
    *save << m_forceHide;
    *save << m_showFrame;
    *save << m_showUp;
    *save << m_showDown;
    *save << m_x;
    *save << m_y;
    *save << m_width;
    return true;
}

bool CSelectListDraw::Load(ZLoadGame* load)
{
    CWinEvent<ZWINGROUP>::Load(load);
    ReadInput(*GetInput());
    *load >> m_visibility;
    *load >> m_time;
    unsigned int ref;
    for (int i = 0; i < m_labelCount; ++i)
    {
        *load >> ref;
        m_labels[i] = static_cast<ZCHAROBJ*>(g_pSysInterface->m_engine->GeomRefToPtr(ref));
        *load >> m_labelPos[i];
    }
    m_entries.Clear();
    *load >> m_focus;
    *load >> m_firstRow;
    *load >> m_selected;
    *load >> m_offset;
    *load >> m_visible;
    *load >> m_frameWidth;
    *load >> m_frameX;
    *load >> m_frameY;
    *load >> m_spacing;
    *load >> m_positions[0];
    *load >> m_positions[1];
    *load >> m_positions[2];
    *load >> m_positions[3];
    *load >> m_hidden;
    *load >> m_dirty;
    *load >> m_open;
    *load >> m_highlight;
    *load >> m_forceHide;
    *load >> m_showFrame;
    *load >> m_showUp;
    *load >> m_showDown;
    *load >> m_x;
    *load >> m_y;
    *load >> m_width;
    return true;
}

void CSelectListDraw::Load2()
{
    InitLocations();
}

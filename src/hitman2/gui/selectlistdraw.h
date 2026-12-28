#ifndef REH2_SELECT_LIST_DRAW_H
#define REH2_SELECT_LIST_DRAW_H

#include "engine/zwindows/winevents.h"
#include "engine/zstdlib/ztreftab.h"
#include "hitman2/gui/displayframe.h"
#include "hitman2/gui/selectionentry.h"

#pragma pack(push, 1)
class CSelectListDraw : public CWinEvent<ZWINGROUP>
{
public:
    CSelectListDraw();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void FrameUpdate();
    virtual void Init2();
    virtual void End();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void UpdateDisplay();
    virtual void UpdateArrows();
    virtual char* GetStringNr(unsigned int);
    virtual SEntry* GetEntryNr(unsigned int);
    // Folded with CSelectList::GetString at 0x55a9d0.
    virtual MYSTR GetString(unsigned int);
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void SetModified(bool);
    virtual void Open(bool);
    virtual SEntry* Close();
    virtual void Hide(bool, bool);
    virtual void AddEntry(SEntry*);
    virtual void Clear();
    virtual SEntry* GetSelected();
    virtual void RemoveEntry(SEntry*);
    virtual void Highlight(bool);
    virtual void ToggleHighlight();
    virtual int Count();
    virtual void SetAbs(SEntry*);
    virtual void FocusNum(int);
    virtual void SelectNext();
    virtual void SelectPrev();

    void ReadInput(DBREAD&);
    void SetPtrs(REF, REF, REF, REF, REF, REF, REF);
    void InitLocations();
    void SetVisibility(float);
    void PlayScrollSound();

    float m_visibility;
    TIMETYPE m_time;
    int m_wave;
    ZCHAROBJ* m_labels[5];
    REF m_fontRef;
    ZStackArrayInsert<128, SEntry, float> m_entries;
    int m_margin;
    unsigned int m_alignment;
    int m_focus;
    int m_firstRow;
    int m_selected;
    int m_offset;
    int m_visible;
    int m_frameWidth;
    int m_width;
    float m_frameX;
    float m_frameY;
    float m_x;
    float m_y;
    float m_spacing;
    DisplayFrame m_frame;
    ZFRAME* m_selectionBar;
    DisplayPair<ZWINPIC> m_arrowUp;
    DisplayPair<ZWINPIC> m_arrowDown;
    float m_labelPos[5][3];
    float m_positions[4][3];
    int m_labelCount;
    unsigned int m_unknown_275e;
    bool m_fade;
    bool m_keep;
    bool m_hideEmpty;
    bool m_fitRows;
    bool m_alignRight;
    bool m_highlightSingle;
    bool m_hidden;
    bool m_dirty;
    bool m_open;
    bool m_highlight;
    bool m_forceHide;
    bool m_showFrame;
    bool m_showUp;
    bool m_showDown;
};
#pragma pack(pop)

#endif

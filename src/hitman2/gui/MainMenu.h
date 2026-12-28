#ifndef REH2_MAIN_MENU_H
#define REH2_MAIN_MENU_H

#include "engine/zwindows/winevents.h"
#include "engine/zwindows/zwindow.h"

class ZCONTROL;

#pragma pack(push, 1)
class CMenuWindow : public CWinEvent<ZWINDOW>
{
public:
    enum { ScrollUpCommand = 1002, ScrollDownCommand = 1003 };

    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual void Load3();
    virtual bool WndMessage(ZWMEVENT* event);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    virtual void FrameUpdate();
    virtual bool OnKeyDown(unsigned int key);
    virtual bool Save(ZSaveGame* save);
    virtual bool Load(ZLoadGame* load);
    virtual bool OnFocusChanged(unsigned int previous, unsigned int current);
    virtual void OnDeactivate();

    void ScaleSubpositionsToAspect();
    void UndoScaleSubpositionsToAspect(float aspect);
    float GetVisibility(ZGROUP* group);
    ZCONTROL* FindControl(unsigned int id);
    void SetVisibility(float visibility, ZGEOM* geom);
    void SetVisibility(float visibility, ZGROUP* group);
    void PlaySound(int wave);
    void SetFadeOutGroup(unsigned int ref);
    void ShowSelectButton(ZCONTROL* control, bool show);

    unsigned int m_fadeOutGroup;
    float m_groupFade;
    float m_fade;
    TIMETYPE m_openTime;
    TIMETYPE m_soundTime;
    int m_soundSet;
    int m_cursor;
    int m_enter;
    int m_exit;
    bool m_soundEnabled;
    float m_aspect;
    bool m_scaled;
};
#pragma pack(pop)

#endif

#ifndef REH2_INFODISPLAY_H
#define REH2_INFODISPLAY_H

#include "engine/zwindows/winevents.h"

class ZLINEOBJ;

#pragma pack(push, 1)
class CInfoDisplay : public CWinEvent<ZWINGROUP>
{
public:
    CInfoDisplay();
    virtual bool Save(ZSaveGame*);
    virtual bool Load(ZLoadGame*);
    virtual void Load2();
    virtual void Init(ZWINGROUP*, DBREAD&);
    virtual void Init2();
    virtual void End();
    virtual void FrameUpdate();
    virtual void Disable(bool);
    virtual void AddInfo(const char*);
    virtual void AddWarning(const char*);
    virtual void AddHint(const char*);
    virtual void MissionFailed();
    virtual void Draw(ZRender*, ZCAMERA*, const float*, const float*);
    virtual void SetModified(bool);

    void InitLocations();
    void UpdateDisplay();
    void Hide(bool);
    void AddLine(const char*, const char*, bool);
    void InitialiseDisplay();
    unsigned int HalfBrite(unsigned int);

private:
    // The four-entry ring and its layout follow Windows. Member names are provisional.
    struct Line
    {
        ZCHAROBJ* heading;
        ZCHAROBJ* headingOutline;
        ZLINEOBJ* message;
        ZCHAROBJ* messageOutline;
        float y, height;
    };

    enum { LineCount = 4 };
    bool CanDisplay() const { return m_enabled && !m_failed; }
    void ClearLines();
    void DisplayMessage(MYSTR& heading, const char* label, const char* text,
                        const unsigned int& sound, const unsigned int& color, bool info);

    unsigned short m_msgInfo, m_msgWarning, m_msgHint, m_msgFailed, m_msgEnable, m_msgDisable;
    Line m_lines[LineCount];
    unsigned int m_warningSound, m_infoSound, m_hintSound;
    unsigned int m_fontRef;
    float m_x, m_y;
    unsigned int m_warningColor, m_infoColor, m_hintColor, m_textColor;
    float m_alpha, m_fadeDelay, m_clearDelay, m_start;
    int m_index;
    float m_progress, m_height;
    bool m_failed, m_enabled;
};
#pragma pack(pop)

#endif

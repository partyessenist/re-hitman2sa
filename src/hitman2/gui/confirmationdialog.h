#ifndef REH2_CONFIRMATION_DIALOG_H
#define REH2_CONFIRMATION_DIALOG_H

#include "hitman2/gui/MainMenu.h"

class ZLINEOBJ;

#pragma pack(push, 1)
class CConfirmationDialog : public CMenuWindow
{
public:
    // The cancel key sends the first value. The second runs the pending command.
    enum Result { Cancel = 100, Confirm = 101 };

    virtual void Init(ZWINDOW* window, DBREAD& input);
    virtual bool Load(ZLoadGame* load);
    virtual bool OnKeyDown(unsigned int key);
    virtual bool OnWindowOpen(unsigned int sender, bool opening);
    virtual bool OnWindowClose(unsigned int sender, bool closing);
    void CenterWindow(ZWINGROUP* window);

    static MYSTR m_sMessage;
    static unsigned int m_iExtraWidth;
    static bool m_bDisableCancel;

    ZLINEOBJ* m_text;
};
#pragma pack(pop)

#endif

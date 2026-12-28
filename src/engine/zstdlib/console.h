#ifndef REH2_CONSOLE_H
#define REH2_CONSOLE_H

#include "consolecommandregistry.h"

class CConsoleCompletion;

// Windows console shared by system input, diagnostics and the renderer.
// The class and method names are provisional.
#pragma pack(push, 1)
class CConsole
{
public:
    CConsole();
    ~CConsole();

    virtual bool Update();
    virtual void __cdecl Print(const char* format, ...);
    virtual char* GetLine(int offset);
    virtual bool IsActive();
    virtual void KeyDown(int key, unsigned int flags);
    virtual void KeyUp(int key, unsigned int flags);
    virtual void Character(char ch, unsigned int flags);
    virtual void Submit();
    virtual void RegisterCommand(CConsoleCommand* command);
    virtual void UnregisterCommand(CConsoleCommand* command);
    virtual void ExecuteCommand(const char* value);
    virtual void Toggle();
    virtual void Recall(bool forward);
    virtual void Remember(const char* command);
    virtual float GetPosition();

private:
    enum { LineCount = 1000, LineSize = 150, HistoryCount = 20 };

    bool m_open;
    bool m_shift;
    bool m_active;
    float m_position;
    float m_step;
    char* m_lines[LineCount];
    int m_nextLine;
    int m_scroll;
    char* m_history[HistoryCount];
    char m_input[200];
    int m_length;
    int m_insert;
    int m_recall;
    CConsoleCommandRegistry m_registry;
    bool m_completing;
    unsigned char m_unknown_10ec[4];
    CConsoleCompletion* m_completion;
};
#pragma pack(pop)

#endif

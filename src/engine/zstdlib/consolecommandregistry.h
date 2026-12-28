#ifndef REH2_CONSOLECOMMANDREGISTRY_H
#define REH2_CONSOLECOMMANDREGISTRY_H

#include "consolecommand.h"

class STRREFTAB;
class REFTAB;

// Provisional Windows names. The registry owns its two built-in commands
// and the tables, while callers own the commands that they register.
class CConsoleCommandRegistry
{
public:
    CConsoleCommandRegistry();
    ~CConsoleCommandRegistry();

    virtual void RegisterCommand(CConsoleCommand* command);
    virtual void UnregisterCommand(CConsoleCommand* command);
    virtual bool Execute(char* name, char* value);
    virtual REFTAB** Find(char* name);
    virtual STRREFTAB* GetTable() { return m_commands; }

private:
    STRREFTAB* m_commands;
    CConsoleCommand* m_list;
    CConsoleCommand* m_help;
};

#endif

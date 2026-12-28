#include "consolecommand.h"
#include "engine/system/module_new.h"
#include "engine/system/uprintf.h"
#include <stdlib.h>

CConsoleCommand::CConsoleCommand(char* name, char* help)
    : m_name(name), m_help(help)
{
}

CConsoleCommand::~CConsoleCommand()
{
}

MYSTR* CConsoleCommand::GetName()
{
    return &m_name;
}

MYSTR* CConsoleCommand::GetHelp()
{
    return &m_help;
}

CConsoleCommandVar::CConsoleCommandVar(char* name, char* help, float* value)
    : CConsoleCommand(name, help)
{
    m_value = value;
}

CConsoleCommandVar::~CConsoleCommandVar()
{
}

void CConsoleCommandVar::Execute(char* value)
{
    if (value)
        *m_value = (float)atof(value);
    else
    {
        char* name = *GetName();
        REH2_UPRINTF("%s(%p) = %f", name, (void*)m_value, *m_value);
    }
}

CConsoleCommandBool::CConsoleCommandBool(char* name, char* help, bool* value)
    : CConsoleCommand(name, help)
{
    m_value = value;
}

CConsoleCommandBool::~CConsoleCommandBool()
{
}

void CConsoleCommandBool::Execute(char* value)
{
    if (value)
        *m_value = atol(value) != 0;
    else
    {
        char* name = *GetName();
        REH2_UPRINTF("%s(%p) = %d", name, (void*)m_value, *m_value);
    }
}

#include "consolecommandregistry.h"
// Both registration paths call the out-of-line constructor.
#include "strreftab.h"

struct CommandEntry
{
    char* name;
    REFTAB* commands;
};

class CConsoleListCommand : public CConsoleCommand
{
public:
    CConsoleListCommand(CConsoleCommandRegistry* owner)
        : CConsoleCommand("commands", "Displays list of all registered commands")
    {
        m_owner = owner;
    }

    virtual void Execute(char*)
    {
        // The retail build traverses the names without printing them.
        STRREFTAB* table = m_owner->GetTable();
        if (table)
        {
            RefRun it;
            table->RunInitNxtRef(&it);
            REF ref = table->RunNxtRef(&it);
            while (it._RunPtr)
            {
                REH2_UPRINTF("%s", reinterpret_cast<const char*>(ref));
                ref = table->RunNxtRef(&it);
            }
        }
    }

private:
    CConsoleCommandRegistry* m_owner;
};

class CConsoleHelpCommand : public CConsoleCommand
{
public:
    CConsoleHelpCommand(CConsoleCommandRegistry* owner)
        : CConsoleCommand("Help", "Displays info about a command")
    {
        m_owner = owner;
    }

    virtual void Execute(char* value)
    {
        if (!value)
            REH2_UPRINTF("Usage: Help <command>");
        else
        {
            CommandEntry* entry = reinterpret_cast<CommandEntry*>(
                m_owner->GetTable()->FindStr(value));
            if (entry)
            {
                CConsoleCommand* first = reinterpret_cast<CConsoleCommand*>(
                    entry->commands->GetRefNr(0));
                MYSTR help(*first->GetHelp());
                if (help.Length())
                    REH2_UPRINTF("%s", (char*)help);
                else
                    REH2_UPRINTF("No help available");
            }
            else
                REH2_UPRINTF("Command '%s' not found", value);
        }
    }

private:
    CConsoleCommandRegistry* m_owner;
};

CConsoleCommandRegistry::CConsoleCommandRegistry()
{
    m_commands = new STRREFTAB(8, 1);
    m_list = new CConsoleListCommand(this);
    RegisterCommand(m_list);
    m_help = new CConsoleHelpCommand(this);
    RegisterCommand(m_help);
}

CConsoleCommandRegistry::~CConsoleCommandRegistry()
{
    UnregisterCommand(m_list);
    delete m_list;
    UnregisterCommand(m_help);
    delete m_help;
    if (m_commands->Count())
        REH2_UPRINTF("Commands still registered at the console %d:", m_commands->Count());

    if (m_commands)
    {
        RefRun it;
        m_commands->RunInitNxtRef(&it);
        while (CommandEntry* entry = reinterpret_cast<CommandEntry*>(m_commands->RunNxtRefPtr(&it)))
        {
            char* name = entry->name;
            REH2_UPRINTF("  %s", name);
            delete entry->commands;
        }
    }
    delete m_commands;
}

void CConsoleCommandRegistry::RegisterCommand(CConsoleCommand* command)
{
    CommandEntry* entry = reinterpret_cast<CommandEntry*>(
        m_commands->FindStr(*command->GetName()));
    if (!entry)
    {
        // AddStr returns the payload following the stored name.
        STRREFTAB* table = m_commands;
        entry = reinterpret_cast<CommandEntry*>(table->AddStr(*command->GetName()) - 1);
        entry->commands = new REFTAB(8, 0);
    }
    entry->commands->Add(reinterpret_cast<unsigned int>(command));
}

void CConsoleCommandRegistry::UnregisterCommand(CConsoleCommand* command)
{
    CommandEntry* entry = reinterpret_cast<CommandEntry*>(
        m_commands->FindStr(*command->GetName()));
    if (entry)
    {
        if (entry->commands)
        {
            RefRun it;
            entry->commands->RunInitNxtRef(&it);
            unsigned int ref = entry->commands->RunNxtRef(&it);
            while (it._RunPtr)
            {
                if (ref == reinterpret_cast<unsigned int>(command))
                {
                    entry->commands->RunDelRef(&it);
                    break;
                }
                ref = entry->commands->RunNxtRef(&it);
            }
        }
        if (!entry->commands->Count())
        {
            delete entry->commands;
            m_commands->RemoveStr(*command->GetName());
        }
    }
}

REFTAB** CConsoleCommandRegistry::Find(char* name)
{
    CommandEntry* entry = reinterpret_cast<CommandEntry*>(m_commands->FindStr(name));
    if (!entry)
        return 0;
    return &entry->commands;
}

bool CConsoleCommandRegistry::Execute(char* name, char* value)
{
    REFTAB** commands = Find(name);
    if (commands)
    {
        if (*commands)
        {
            RefRun it;
            (*commands)->RunInitNxtRef(&it);
            unsigned int ref = (*commands)->RunNxtRef(&it);
            while (it._RunPtr)
            {
                reinterpret_cast<CConsoleCommand*>(ref)->Execute(value);
                ref = (*commands)->RunNxtRef(&it);
            }
        }
        return true;
    }
    return false;
}

#ifndef REH2_CONSOLECOMMAND_H
#define REH2_CONSOLECOMMAND_H

#include "engine/zstdlib/zstring.h"

// The PE exports for ConstrainedParticleSystem identify CConsoleCommandVar.
// The base and bool sibling names and the method names are provisional.
#pragma pack(push, 1)
class CConsoleCommand
{
public:
    CConsoleCommand(char* name, char* help);
    virtual ~CConsoleCommand();

    virtual MYSTR* GetName();
    virtual MYSTR* GetHelp();
    virtual void Virtual0C(void*, void*) {}
    virtual void Execute(char* value) = 0;

private:
    MYSTR m_name;
    MYSTR m_help;
};

class CConsoleCommandVar : public CConsoleCommand
{
public:
    CConsoleCommandVar(char* name, char* help, float* value);
    virtual ~CConsoleCommandVar();
    virtual void Execute(char* value);

private:
    float* m_value;
};

class CConsoleCommandBool : public CConsoleCommand
{
public:
    CConsoleCommandBool(char* name, char* help, bool* value);
    virtual ~CConsoleCommandBool();
    virtual void Execute(char* value);

private:
    bool* m_value;
};
#pragma pack(pop)

#endif

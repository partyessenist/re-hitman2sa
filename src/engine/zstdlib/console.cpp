#include "console.h"
#include "strreftab.h"
#include "engine/system/module_new.h"
#include <windows.h>
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

class CConsoleCompletion
{
public:
    CConsoleCompletion(char** names, unsigned int count);

    virtual ~CConsoleCompletion()
    {
        if (m_prefix)
            delete[] m_prefix;
        delete[] m_names;
    }

    char* Find(char* prefix);

    char* Next()
    {
        if (m_prefix)
        {
            if (++m_index < m_count)
            {
                char* name = m_names[m_index];
                if (!strnicmp(m_prefix, name, strlen(m_prefix)))
                    return name;
            }
            --m_index;
        }
        return 0;
    }

    char* Previous()
    {
        if (m_prefix)
        {
            if (m_index--)
            {
                char* name = m_names[m_index];
                if (!strnicmp(m_prefix, name, strlen(m_prefix)))
                    return name;
            }
            ++m_index;
        }
        return 0;
    }

private:
    static int __cdecl Compare(const void* a, const void* b);
    char** m_names;
    unsigned int m_count;
    char* m_prefix;
    unsigned int m_index;
};

int __cdecl CConsoleCompletion::Compare(const void* a, const void* b)
{
    const char* left = *static_cast<const char* const*>(a);
    const char* right = *static_cast<const char* const*>(b);
    // A name and its longer extension compare equal.
    return strncmp(left, right,
        strlen(left) < strlen(right) ? strlen(left) : strlen(right));
}

CConsoleCompletion::CConsoleCompletion(char** names, unsigned int count)
    : m_count(count), m_prefix(0), m_index(0)
{
    m_names = new char*[count];
    memcpy(m_names, names, m_count * sizeof(char*));
    qsort(m_names, m_count, sizeof(char*), Compare);
}

char* CConsoleCompletion::Find(char* prefix)
{
    if (m_prefix)
    {
        delete[] m_prefix;
        m_prefix = 0;
    }
    if (!prefix)
        return 0;

    m_prefix = new char[strlen(prefix) + 1];
    strcpy(m_prefix, prefix);
    for (m_index = 0; m_index < m_count; ++m_index)
    {
        char* name = m_names[m_index];
        if (!strnicmp(m_prefix, name, strlen(m_prefix)))
            return name;
    }
    return 0;
}

CConsole::CConsole()
{
    m_position = 0;
    m_step = 0.2f;
    m_open = false;
    m_active = false;
    m_input[0] = '>';
    m_input[1] = 0;
    m_length = 1;
    m_completing = false;
    m_nextLine = 0;
    m_scroll = 0;
    m_shift = false;
    for (int i = 0; i < LineCount; ++i)
    {
        m_lines[i] = new char[LineSize];
        m_lines[i][0] = 0;
    }
    for (int j = 0; j < HistoryCount; ++j)
        m_history[j] = 0;
    m_insert = m_recall = 0;
    m_completion = 0;
}

bool CConsole::IsActive()
{
    return m_active;
}

void CConsole::Toggle()
{
    m_open = !m_open;
}

float CConsole::GetPosition()
{
    return m_position;
}

CConsole::~CConsole()
{
    for (int i = 0; i < LineCount; ++i)
        if (m_lines[i])
            delete[] m_lines[i];
    for (int j = 0; j < HistoryCount; ++j)
        if (m_history[j])
            delete[] m_history[j];
    delete m_completion;
}

// Reproduces retail input and formatting limits. Only use bounded test strings.
void __cdecl CConsole::Print(const char* format, ...)
{
    char buffer[1024];
    if (strlen(format) < sizeof(buffer))
    {
        va_list args;
        va_start(args, format);
        vsprintf(buffer, format, args);
        va_end(args);
        char* text = strchr(buffer, ')');
        // The original uses a sentinel before the buffer for unprefixed lines.
        if (!text)
            text = buffer - 1;
        strncpy(m_lines[m_nextLine], text + 1, LineSize - 1);
        m_lines[m_nextLine][LineSize - 1] = 0;
        if (++m_nextLine == LineCount)
            m_nextLine = 0;
    }
}

char* CConsole::GetLine(int offset)
{
    if (!offset)
        return m_input;
    if (m_scroll + offset > LineCount)
        return "";
    if (m_scroll + offset < -LineCount)
        return "";
    int line = m_nextLine + m_scroll + offset;
    while (line < 0)
        line += LineCount;
    while (line > LineCount - 1)
        line -= LineCount;
    return m_lines[line];
}

void CConsole::RegisterCommand(CConsoleCommand* command)
{
    m_registry.RegisterCommand(command);
}

void CConsole::UnregisterCommand(CConsoleCommand* command)
{
    m_registry.UnregisterCommand(command);
}

void CConsole::Recall(bool forward)
{
    if (m_history[0])
    {
        if (forward)
        {
            do
            {
                if (++m_recall == HistoryCount)
                    m_recall = 0;
            } while (!m_history[m_recall]);
        }
        else
        {
            do
            {
                if (--m_recall == -1)
                    m_recall = HistoryCount - 1;
            } while (!m_history[m_recall]);
        }
        if (m_history[m_recall])
        {
            strcpy(m_input + 1, m_history[m_recall]);
            m_length = strlen(m_input);
        }
    }
}

void CConsole::Remember(const char* command)
{
    if (m_history[m_insert])
        delete[] m_history[m_insert];
    m_history[m_insert] = new char[strlen(command) + 1];
    strcpy(m_history[m_insert], command);
    if (++m_insert >= HistoryCount)
        m_insert = 0;
    m_recall = m_insert;
}

void CConsole::ExecuteCommand(const char* value)
{
    sprintf(m_input, ">%s", value);
    Submit();
}

void CConsole::Submit()
{
    if (m_input[1])
        Remember(m_input + 1);
    m_scroll = 0;
    char* name = strtok(m_input + 1, " ");
    if (name && *name)
    {
        char* value = strtok(0, "\0");
        if (m_registry.Execute(name, value))
            Print("%s %s", name, value);
        else
            Print("%s - Unknown command - use <commands> to display list", name);
        m_input[1] = 0;
        m_length = 1;
    }
}

void CConsole::Character(char ch, unsigned int flags)
{
    unsigned int repeat = flags & 0xffff;
    if (!repeat)
        repeat = 1;
    while (repeat--)
    {
        if (isprint(ch))
        {
            m_input[m_length++] = ch;
            m_input[m_length] = 0;
        }
    }
}

void CConsole::KeyDown(int key, unsigned int flags)
{
    unsigned int repeat = flags & 0xffff;
    if (!repeat)
        repeat = 1;
    if (key != VK_TAB && key != VK_SHIFT)
        m_completing = false;
    switch (key)
    {
    case VK_RETURN:
        Submit();
        break;
    case VK_BACK:
    case VK_DELETE:
        while (repeat--)
        {
            if (m_length > 1)
                m_input[--m_length] = 0;
        }
        break;
    case VK_SHIFT:
        m_shift = true;
        break;
    case VK_ESCAPE:
        m_length = 1;
        m_input[1] = 0;
        break;
    case VK_UP:
        Recall(false);
        break;
    case VK_DOWN:
        Recall(true);
        break;
    case VK_NEXT:
        if (m_scroll)
            ++m_scroll;
        break;
    case VK_PRIOR:
        if (m_scroll > -LineCount)
            --m_scroll;
        break;
    case VK_TAB:
        char* match;
        if (!m_completing)
        {
            delete m_completion;
            unsigned int count = m_registry.GetTable()->Count();
            char** names = new char*[count];
            char** next = names;
            STRREFTAB* table = m_registry.GetTable();
            if (table)
            {
                RefRun it;
                table->RunInitNxtRef(&it);
                unsigned int ref = table->RunNxtRef(&it);
                while (it._RunPtr)
                {
                    *next++ = reinterpret_cast<char*>(ref);
                    ref = table->RunNxtRef(&it);
                }
            }
            m_completion = new CConsoleCompletion(names, count);
            delete[] names;
            match = m_completion->Find(m_input + 1);
        }
        else if (!m_shift)
            match = m_completion->Next();
        else
            match = m_completion->Previous();
        if (match)
        {
            strcpy(m_input + 1, match);
            strcat(m_input, " ");
            m_length = strlen(m_input);
        }
        m_completing = true;
        break;
    }
}

void CConsole::KeyUp(int key, unsigned int)
{
    if (key == VK_SHIFT)
        m_shift = false;
}

bool CConsole::Update()
{
    if (m_open)
    {
        m_active = true;
        m_position += m_step;
        if (m_position >= 1.0f)
        {
            m_position = 1.0f;
            return true;
        }
    }
    else
    {
        m_position -= m_step;
        if (m_position <= 0.0f)
        {
            m_position = 0.0f;
            m_active = false;
            return true;
        }
    }
    return false;
}

#pragma inline_depth(6)
#define REH2_STRING_CHAR_RANGE
// Keep both ends of each character range explicit in this unit.
#define REH2_STRING_EXPLICIT_RANGES
#include "engine/system/module_operators.h"
#include "runtime_signature.h"
#include "engine/system/module_debug.h"
#include "engine/SDL_Shared/serialize.h"

unsigned int RunTimeSignature_t::serialSize()
{
    return text.size() + 9 + elements.getNumStacked() * sizeof(int);
}

void RunTimeSignature_t::toSerial(SerialInfo_t& serial, unsigned int mask)
{
    serial.saveistring(text);
    serial.saveuint32(argumentBytes);
    serial.saveint32(elements.getNumStacked());
    for (unsigned int i = 0; i < elements.getNumStacked(); ++i)
        serial.saveint32(RunTimeTypeLibrary_t::getInstance()->indexOf(elements[i].type, mask));
}

void RunTimeSignature_t::setSignature(const char* signature)
{
    istring source(signature);
    istring spaces(" \t\n");
    istring separators(" \t\n,");
    istring type;
    istring name;
    int pos = source.find_first_not_of(spaces);
    while (pos != -1)
    {
        int end = source.find_first_of(separators, pos);
        if (end == -1)
            break;
        if (end > pos + 1)
        {
            if (source.at(end) == '\n')
                type = source.substr(pos, end - pos - 1);
            else
                type = source.substr(pos, end - pos);

            pos = source.find_first_not_of(separators, end);
            if (pos != -1)
            {
                end = source.find_first_of(separators, pos);
                if (end != -1)
                {
                    if (source.at(end) == '\n')
                        name = source.substr(pos, end - pos - 1);
                    else
                        name = source.substr(pos, end - pos);
                }
                else
                    name = source.substr(pos);

                RTSignatureElm_t element;
                element.type = RunTimeTypeLibrary_t::getInstance()->lookupType(type.c_str());
                if (element.type)
                {
                    elements.push(element);
                    argumentBytes += element.type->valueBytes;
                }
                else
                {
                    element.type = RunTimeTypeLibrary_t::getInstance()->lookupType("int");
                    elements.push(element);
                    argumentBytes += element.type->valueBytes;
                }
            }
            else
                ModuleDebugBreak();
        }
        pos = source.find_first_not_of(separators, end);
    }
}

inline int RunTimeSignature_t::memUsage(bool includeSelf)
{
    int size = (includeSelf ? static_cast<int>(sizeof(*this)) : 0) - 2;
    for (unsigned int i = 0; i < elements.getNumStacked(); ++i)
        size += elements[i].type->memUsage(true);
    return size;
}

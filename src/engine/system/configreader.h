#ifndef REH2_CONFIGREADER_H
#define REH2_CONFIGREADER_H

#include "engine/system/cconfiguration.h"
#include "engine/zstdlib/simplexml.h"

#pragma pack(push, 1)
class CConfigReader : public SimpleXML
{
public:
    CConfigReader(CConfiguration* config, const char* filename);
    bool Read();
    virtual void startElement(const char* name, const char** attributes);
    virtual void endElement(const char* name);

private:
    // Repeated Windows operations factored here. Names are provisional.
    void ClearButtons();
    void ReadKey(const char** attributes, int* buttons, int& count);
    void ReadAction(const char** attributes, char*& nodes);
    void ReadP5Option(const char** attributes, const char* tag, const char* option);
    void PrintParseError(const char* message);
    void ExtractMappingActivation(const char* activation);
    short ExtractDeviceHiword(const char* name);
    int ExtractKeyFromName(const char* name);
    void ResetMappingStruct(SActionOverride* action);

    // State labels follow the XML tags and are provisional.
    enum State
    {
        Outside, Controls, Mapping, Group, Mouse, GroupAction, Key,
        Sound, Display, Device, Unused10, Sequence, Keys, P5Setting
    };
    CConfiguration* m_config;
    State m_state;
    SActionOverride m_mapping;
    MYSTR m_actionMap;
    MYSTR m_filename;
    MYSTR m_names;
    int m_numIncluded;
    int m_numExcluded;
};
#pragma pack(pop)

#endif

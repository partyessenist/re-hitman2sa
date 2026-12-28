#define REH2_SOURCE_FILE "Z:\\code\\hitman2\\_HM2_interfaces\\gui_if.cpp"

#include "engine/enginedata/enginedatabase.h"
#include "engine/geomsbase/zgeom.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenegeom_inline.h"
#include "engine/ScriptInterfaces/script_factory.h"
#include "gui_if.h"
#include "engine/SDL_Shared/sdl_extendtypes.h"

DEFINE_CALL_TABLE(CGUI_if, 50)

CGUI_if::CGUI_if()
{
    incMapCount();
}

CGUI_if::~CGUI_if() {}

CGUI_if::CGUI_if(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    incMapCount();
    fromSerial(serial, buffer);
}

DEFINE_SCRIPT_SERIALIZATION(CGUI_if)

void CGUI_if::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(getTypeName());
}

DEFINE_GLOBAL_FACTORY(CGUI_if, pGlobalGuiIf)

OpaqueType_t* __fastcall CGUI_if::produce(int)
{
    if (!pGlobalGuiIf)
    {
        pGlobalGuiIf = new CGUI_if;
        pGlobalGuiIf->buildCMM();
    }
    return pGlobalGuiIf->referenceCopy();
}

void CGUI_if::consume(OpaqueType_t* object)
{
    delete object;
}

DEFINE_INSTANCE_COUNT(CGUI_if)

void CGUI_if::clean() { pGlobalGuiIf = 0; }

DEFINE_INSTANCE_METHODS(CGUI_if)

void CGUI_if::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(DisplayWarning, "DisplayWarning", "", "String pWarning");
    REGISTER_SCRIPT_CALL(DisplayWarningTimed, "DisplayWarningTimed", "", "String pWarning, Float pTime");
    REGISTER_SCRIPT_CALL(DisplayInfo, "DisplayInfo", "", "String pWarning");
    REGISTER_SCRIPT_CALL(DisplayHint, "DisplayHint", "", "String text");
    REGISTER_SCRIPT_CALL(DisplayInfoTimed, "DisplayInfoTimed", "", "String pWarning, Float pTime");
    REGISTER_SCRIPT_CALL(DisplaySubTitle, "DisplaySubTitle", "", "String pSubTitle");
}

DEFINE_SCRIPT_DISPATCH(CGUI_if)

ZGEOM* CGUI_if::GetGUI()
{
    return ReadSceneGeom<ZGEOM>("rOSD");
}

// The timed methods pass argument zero even when its string is null.
inline void CGUI_if::DisplayMessage(OpaqueCallParameters_t& args, const char* message, int line)
{
    const char* text = (*args.input)[0].object->getConstStringValue();
    if (text)
        GetGUI()->SendCommand(REH2_REGISTER_MESSAGE(message, line), const_cast<char*>(text), 0);
}

void CGUI_if::DisplayWarning(OpaqueCallParameters_t& args)
{
    DisplayMessage(args, "MSG_DISPLAYWARNING", 145);
}

void CGUI_if::DisplayWarningTimed(OpaqueCallParameters_t& args)
{
    GetGUI()->SendCommand(REH2_REGISTER_MESSAGE("MSG_DISPLAYWARNING", 157), const_cast<char*>((*args.input)[0].object->getConstStringValue()), 0);
}

void CGUI_if::DisplaySubTitle(OpaqueCallParameters_t& args)
{
    const char* text = (*args.input)[0].object->getConstStringValue();
    if (text)
        GetGUI()->SendCommand(GetGUI(), REH2_REGISTER_MESSAGE("MSG_WRITESUBTITLE", 165), const_cast<char*>(text));
}

void CGUI_if::DisplayInfo(OpaqueCallParameters_t& args)
{
    DisplayMessage(args, "MSG_DISPLAYINFO", 173);
}

void CGUI_if::DisplayHint(OpaqueCallParameters_t& args)
{
    DisplayMessage(args, "MSG_DISPLAYHINT", 181);
}

void CGUI_if::DisplayInfoTimed(OpaqueCallParameters_t& args)
{
    GetGUI()->SendCommand(REH2_REGISTER_MESSAGE("MSG_DISPLAYINFO", 193), const_cast<char*>((*args.input)[0].object->getConstStringValue()), 0);
}

// This final SLUS callback is absent from both registration lists.
inline void CGUI_if::MissionFailed(OpaqueCallParameters_t&)
{
    GetGUI()->SendCommand(REH2_REGISTER_MESSAGE("MSG_MISSIONFAILED", 197), 0, 0);
}

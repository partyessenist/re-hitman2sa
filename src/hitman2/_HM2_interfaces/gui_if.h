#ifndef REH2_GUI_IF_H
#define REH2_GUI_IF_H

#include "engine/SDL_Shared/opaque_type.h"

class ZGEOM;

class CGUI_if : public OpaqueType_t
{
public:
    typedef void (CGUI_if::*CallMethod)(OpaqueCallParameters_t&);
    CGUI_if();
    CGUI_if(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual ~CGUI_if();
    static OpaqueType_t* __fastcall produce(int);
    static OpaqueType_t* __fastcall produceFromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    static void clean();
    virtual void consume(OpaqueType_t*);
    virtual unsigned int serialSize() { return 0; }
    virtual void toSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void fromSerial(SerialInfo_t&, OpaqueObjectSerialBuffer_t&);
    virtual void convertTo(const char*, AppendStack_t&);
    virtual OpaqueType_t* copy() { return 0; }
    virtual bool getStringValue(istring&) { return false; }
    virtual bool setStringValue(const char*) { return false; }
    virtual const char* getTypeName() { return "GUI_If"; }
    virtual void collectOpaqueInfo(OpaqueObjectSerialBuffer_t&);
    virtual void opaqueCall(OpaqueCallParameters_t&);
    virtual void addMethodDefinitions(OpaqueMethodList_t&);

private:
    ZGEOM* GetGUI();
    void buildCMM();
    void cleanCMM();
    void incMapCount();
    void registerCallMethod(CallMethod method);
    void DisplayMessage(OpaqueCallParameters_t&, const char*, int);
    void DisplayWarning(OpaqueCallParameters_t&);
    void DisplayWarningTimed(OpaqueCallParameters_t&);
    void DisplayInfo(OpaqueCallParameters_t&);
    void DisplayHint(OpaqueCallParameters_t&);
    void DisplayInfoTimed(OpaqueCallParameters_t&);
    void MissionFailed(OpaqueCallParameters_t&);
    void DisplaySubTitle(OpaqueCallParameters_t&);
};

#endif

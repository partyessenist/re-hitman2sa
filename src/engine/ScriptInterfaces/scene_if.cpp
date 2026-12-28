#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\scene_if.cpp"

#include "engine/ScriptInterfaces/script_factory.h"
#include "scene_if.h"
#include "engine/audio/audio.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/ScriptInterfaces/script_string_result.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zroom.h"
#include "engine/geomsbase/actorsearch.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/zstdlib/zbonecontrol.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/system/sysinterface.h"
#include "engine/enginedata/enginedatabase.h"
#include "engine/zstdlib/ccom.h"
#include "engine/enginedata/scenecom_inline.h"
#include "engine/SDL_Shared/runtime_typelib.h"
#include "engine/geomsbase/zgroup.h"

DEFINE_CALL_TABLE(ZScriptSceneInterface_t, 50)

ZScriptSceneInterface_t::ZScriptSceneInterface_t(int) {}

ZScriptSceneInterface_t::~ZScriptSceneInterface_t() {}

ZScriptSceneInterface_t::ZScriptSceneInterface_t(SerialInfo_t& serial, OpaqueObjectSerialBuffer_t& buffer)
    : OpaqueType_t(serial, buffer)
{
    fromSerial(serial, buffer);
}

DEFINE_SCRIPT_SERIALIZATION(ZScriptSceneInterface_t)

void ZScriptSceneInterface_t::collectOpaqueInfo(OpaqueObjectSerialBuffer_t&) {}

DEFINE_GLOBAL_FACTORY(ZScriptSceneInterface_t, pGlobalSceneIf)

OpaqueType_t* __fastcall ZScriptSceneInterface_t::produce(int arg)
{
    if (!pGlobalSceneIf)
    {
        pGlobalSceneIf = new ZScriptSceneInterface_t(arg);
        pGlobalSceneIf->buildCMM();
        return pGlobalSceneIf;
    }
    return pGlobalSceneIf->referenceCopy();
}

void ZScriptSceneInterface_t::consume(OpaqueType_t*)
{
    pGlobalSceneIf->cleanCMM();
    delete pGlobalSceneIf;
    pGlobalSceneIf = 0;
}

void ZScriptSceneInterface_t::clean() { pGlobalSceneIf = 0; }

DEFINE_SINGLETON_METHODS(ZScriptSceneInterface_t)

void ZScriptSceneInterface_t::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(AddSceneInt, "AddToSceneInt", "Int a", "String szName, Int a");
    REGISTER_SCRIPT_CALL(GetSceneInt, "GetSceneRef", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(GetSceneInt, "GetSceneInt", "Int a", "String a");
    REGISTER_SCRIPT_CALL(GetSceneString, "GetSceneString", "String s", "String szName");
    REGISTER_SCRIPT_CALL(GetSceneFloat, "GetSceneFloat", "Float a", "String szName");
    REGISTER_SCRIPT_CALL(GetSceneBool, "GetSceneBool", "Int a", "String a");
    REGISTER_SCRIPT_CALL(SetSceneInt, "SetSceneInt", "", "String szName, Int a");
    REGISTER_SCRIPT_CALL(SetSceneInt, "SetSceneRef", "", "String szName, SceneRef ref");
    REGISTER_SCRIPT_CALL(SetSceneString, "SetSceneString", "", "String szName, String a");
    REGISTER_SCRIPT_CALL(SetSceneFloat, "SetSceneFloat", "", "String szName, Float a");
    REGISTER_SCRIPT_CALL(SetSceneBool, "SetSceneBool", "", "String szName, Int a");
    REGISTER_SCRIPT_CALL(TestAndSetSceneBool, "TestAndSetSceneBool", "Int a", "String szName, Int a");
    REGISTER_SCRIPT_CALL(PushScene, "PushScene", "", "String s");
    REGISTER_SCRIPT_CALL(PopScene, "PopScene", "", "");
    REGISTER_SCRIPT_CALL(GetActor, "GetActor", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(GetParentForGeom, "GetParent", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetOwnerForGeom, "GetOwner", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetNameForObject, "NameForObject", "String s", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetNameForParentObject, "NameForParentObject", "String s", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetFullNameForObject, "FullNameForObject", "String s", "SceneRef ref");
    REGISTER_SCRIPT_CALL(FindGeom, "FindGeom", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(FindGeomInGroup, "FindGeomInGroup", "SceneRef result", "String geomName, SceneRef ref");
    REGISTER_SCRIPT_CALL(getDistanceBetweenObjects, "getDistanceBetweenObjects",
        "Float result", "SceneRef first, SceneRef second");
    REGISTER_SCRIPT_CALL(getDistBetweenObjectAndPos, "getDistBetweenObjectAndPos",
        "Float result", "SceneRef ref, Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(CopyObjectPosDir, "CopyObjectPosDir", "", "SceneRef dest, SceneRef source");
    REGISTER_SCRIPT_CALL(RotateObjectUsingPivot, "RotateObjectUsingPivot",
        "", "SceneRef dest, SceneRef target, SceneRef pivot");
    REGISTER_SCRIPT_CALL(GetObjectPos, "GetObjectPos", "Float x, Float y, Float z", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetObjectRelPos, "GetObjectRelPos",
        "Float x, Float y, Float z", "SceneRef ref, Float localX, Float localY, Float localZ");
    REGISTER_SCRIPT_CALL(GetLinkPos, "GetLinkPos", "Float x, Float y, Float z", "SceneRef ref, String link");
    REGISTER_SCRIPT_CALL(GetObjectFacing, "GetObjectFacing", "Float x, Float y, Float z", "SceneRef ref");
    REGISTER_SCRIPT_CALL(HideObject, "HideObject", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(HideRecursive, "HideRecursive", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(UnhideObject, "UnhideObject", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(UnhideRecursive, "UnhideRecursive", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(MakeObjectActive, "MakeActive", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(MakeObjectInactive, "MakeInactive", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetObjectActive, "GetObjectActive", "Int i", "SceneRef ref");
    REGISTER_SCRIPT_CALL(CalcBestRoom, "CalcBestRoom", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(Attach, "Attach", "", "SceneRef parent, SceneRef child");
    REGISTER_SCRIPT_CALL(MakeDynamic, "MakeDynamic", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(MakeStatic, "MakeStatic", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(StopSound, "StopSound", "", "SoundRef sound");
    REGISTER_SCRIPT_CALL(PlaySoundAtObject, "PlaySoundAtObject",
        "SoundRef result", "SoundSetRef soundSet, String soundName, SceneRef ref");
    REGISTER_SCRIPT_CALL(CastRefToInt, "CastRefToInt", "Int i", "SceneRef ref");
}

DEFINE_SCRIPT_DISPATCH(ZScriptSceneInterface_t)

void ZScriptSceneInterface_t::GetActor(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    ZLIST* list = FindNamedList("TrackLinkObjects");
    REF ref;
    if (FindNamedActor(list, name, ref))
    {
        (*args.output)[0].setInt(ref);
        return;
    }
    (*args.output)[0] = 0;
}

static inline ZGEOM* SceneObject(OpaqueCallParameters_t& args, unsigned int index)
{
    return g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[index].value);
}

void ZScriptSceneInterface_t::FindGeom(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    ZGEOM* geom = g_pSysInterface->m_engine->m_pRoot->FindGeom(name, 0);
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
    (*args.output)[0].setInt(ref);
}

void ZScriptSceneInterface_t::FindGeomInGroup(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    ZGEOM* geom = 0;
    ZGEOM* group = SceneObject(args, 1);
    if (group && group->IsDerivedFrom(ZGROUP::TypeID))
        geom = static_cast<ZGROUP*>(group)->FindGeom(name, 0);
    unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom);
    (*args.output)[0].setInt(ref);
}

struct SceneDisplayArgs
{
    const char* text;
    int value;
    float params[3];
};

static inline void SendBrieferMessage(const SceneDisplayArgs& input, const char* message, int line)
{
    CComRead briefer = ReadSceneCom("rIngameBriefer");
    g_pSysInterface->m_engine->m_pRoot->SendCommand(
        static_cast<REF>(briefer), REH2_REGISTER_MESSAGE(message, line), const_cast<char*>(input.text));
}

// SLUS reads all five arguments but passes only the string to the briefer.
static inline void DisplaySceneText(OpaqueCallParameters_t& args, const char* message, int line)
{
    SceneDisplayArgs input;
    input.text = (*args.input)[0].getConstStringValue();
    input.value = (*args.input)[1].value;
    for (unsigned int i = 0; i < 3; ++i)
        input.params[i] = (*args.input)[2 + i].number;
    SendBrieferMessage(input, message, line);
}

inline void ZScriptSceneInterface_t::DisplayWarning(OpaqueCallParameters_t& args)
{
    DisplaySceneText(args, "MSG_DISPWARNING", 290);
}

inline void ZScriptSceneInterface_t::DisplayInfo(OpaqueCallParameters_t& args)
{
    DisplaySceneText(args, "MSG_DISPINFO", 319);
}

void ZScriptSceneInterface_t::getDistanceBetweenObjects(OpaqueCallParameters_t& args)
{
    ZGEOM* first = SceneObject(args, 0);
    ZGEOM* second = SceneObject(args, 1);
    // Both builds fall through after writing the integer error value.
    if (!first || !second)
        (*args.output)[0] = -1;

    float matrix[9], a[3], b[3];
    first->GetRootTM(matrix, a);
    second->GetRootTM(matrix, b);
    vsub(a, a, b);
    (*args.output)[0] = vlen(a);
}

void ZScriptSceneInterface_t::getDistBetweenObjectAndPos(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    float matrix[9], position[3], point[3];
    geom->GetRootTM(matrix, position);
    REH2_READ_INPUT_VECTOR(point, args, 1);
    vsub(position, position, point);
    (*args.output)[0] = vlen(position);
}

void ZScriptSceneInterface_t::CopyObjectPosDir(OpaqueCallParameters_t& args)
{
    ZGEOM* dest = SceneObject(args, 0);
    ZGEOM* source = SceneObject(args, 1);
    if (dest && source)
    {
        float matrix[9], position[3];
        source->GetRootTM(matrix, position);
        dest->SetRootTM(matrix, position);
    }
}

void ZScriptSceneInterface_t::RotateObjectUsingPivot(OpaqueCallParameters_t& args)
{
    ZGEOM* dest = SceneObject(args, 0);
    ZGEOM* pivot = SceneObject(args, 2);
    ZGEOM* target = SceneObject(args, 1);
    if (dest && target && pivot)
    {
        float targetMatrix[9], targetPosition[3], position[3];
        float matrix[9], pivotMatrix[9], pivotPosition[3];
        target->GetRootTM(targetMatrix, targetPosition);
        vcpy(position, targetPosition);
        pivot->m_pBaseGeom->GetMatPos(pivotMatrix, pivotPosition);
        tmat(matrix, pivotMatrix);
        mcpy(pivotMatrix, targetMatrix);
        mmmul(matrix, pivotMatrix);
        vmmul(pivotPosition, matrix);
        vsub(position, pivotPosition);
        dest->SetMatPos(matrix, position);
    }
}

inline void ZScriptSceneInterface_t::AddGeomPosDirToGeom(OpaqueCallParameters_t& args)
{
    ZGEOM* source = SceneObject(args, 0);
    if (source)
    {
        float matrix[9], position[3];
        source->GetRootTM(matrix, position);
        ZGEOM* dest = SceneObject(args, 1);
        if (dest)
        {
            // Both SLUS and the earlier PC version read this transform
            // even though the next call uses only the source pair.
            float destMatrix[9], destPosition[3];
            dest->GetRootTM(destMatrix, destPosition);
            dest->GetRootMatPos(matrix, position);
            dest->SetRootTM(matrix, position);
        }
        else
            (void)(*args.input)[1];
    }
    else
        (void)(*args.input)[0];
}

void ZScriptSceneInterface_t::GetNameForObject(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    ZGEOM* geom = SceneObject(args, 0);
    if (!geom)
        result->setStringValue("<NONAME>");
    else
        result->setStringValue(objectName(geom));
    ReturnStringResult(args, result);
}

void ZScriptSceneInterface_t::GetNameForParentObject(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    ZGEOM* geom = SceneObject(args, 0);
    if (geom && geom->Parent())
        result->setStringValue(objectName(geom->Parent()));
    else
        result->setStringValue("<NONAME>");
    ReturnStringResult(args, result);
}

void ZScriptSceneInterface_t::GetFullNameForObject(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    MYSTR name;
    ZGEOM* geom = SceneObject(args, 0);
    if (!geom)
    {
        name = "<REF: 0x ";
        // Both platforms advance the string pointer by the raw input value.
        name = static_cast<char*>(name) + (*args.input)[0].value;
        name += ">";
    }
    else
        name = geom->CalcTotalName(true);
    result->setStringValue(name);
    ReturnStringResult(args, result);
}

void ZScriptSceneInterface_t::HideObject(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->Hide(true);
}

void ZScriptSceneInterface_t::HideRecursive(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->HideRecursive(true);
}

void ZScriptSceneInterface_t::UnhideObject(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->Hide(false);
}

void ZScriptSceneInterface_t::UnhideRecursive(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->HideRecursive(false);
}

void ZScriptSceneInterface_t::MakeObjectActive(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->MakeActive();
}

void ZScriptSceneInterface_t::MakeObjectInactive(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->MakeInactive();
}

void ZScriptSceneInterface_t::GetObjectActive(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
    {
        unsigned int flags = geom->m_pBaseGeom->Control();
        (*args.output)[0] = (unsigned char)~(flags >> 10) & 1;
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptSceneInterface_t::GetObjectPos(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    static float v[3];
    vset(v, 0.0f, 0.0f, 0.0f);
    if (geom)
        geom->GetRootPoint(v);
    else
        (void)(*args.input)[0].value;  // Retain the second checked lookup on failure.
    (*args.output)[0] = v[0];
    (*args.output)[1] = v[1];
    (*args.output)[2] = v[2];
}

void ZScriptSceneInterface_t::GetObjectRelPos(OpaqueCallParameters_t& args)
{
    int ref = ReadInt((*args.input)[0]);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    static float v[3];
    // The first coordinate comes from the output stack in both builds.
    vset(v, ReadFloat((*args.output)[0]), ReadFloat((*args.input)[1]), ReadFloat((*args.input)[2]));
    if (geom)
        geom->GetRootPoint(v);
    else
        (void)(*args.input)[0].value;  // Retain the second checked lookup on failure.
    (*args.output)[0] = v[0];
    WriteFloat((*args.output)[1], v[1]);
    WriteFloat((*args.output)[2], v[2]);
}

void ZScriptSceneInterface_t::GetLinkPos(OpaqueCallParameters_t& args)
{
    float position[3];
    position[0] = position[1] = position[2] = 0.0f;
    int ref = ReadInt((*args.input)[0]);
    ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
    // Both original error paths set the outputs and then fall through.
    if (!geom)
    {
        (void)(*args.input)[0].value;
        (*args.output)[0] = (*args.output)[1] = (*args.output)[2] = 0;
    }
    if (!geom->IsDerivedFrom(ZIKLNKOBJ::TypeID))
    {
        geom->CalcTotalName(true);
        (*args.output)[0] = (*args.output)[1] = (*args.output)[2] = 0;
    }

    ZBoneControl control;
    int id = control.GetIdFromName((*args.input)[1].object->getConstStringValue());
    int index = static_cast<ZIKLNKOBJ*>(geom)->GetBoneNrFromId(id);
    static_cast<ZIKLNKOBJ*>(geom)->GetIKBonePos(index, position);
    geom->GetRootPoint(position);
    (*args.output)[0] = position[0];
    (*args.output)[1] = position[1];
    (*args.output)[2] = position[2];
}

void ZScriptSceneInterface_t::GetObjectFacing(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    static float m[9], v[3];
    if (geom)
        geom->GetRootTM(m, v);
    else
        (void)(*args.input)[0].value;  // Retain the second checked lookup on failure.
    vcpy(v, m);
    vneg(v);
    (*args.output)[0] = v[0];
    (*args.output)[1] = v[1];
    (*args.output)[2] = v[2];
}

void ZScriptSceneInterface_t::GetParentForGeom(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom->Parent());
        (*args.output)[0].setInt(ref);
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptSceneInterface_t::GetOwnerForGeom(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
    {
        unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(geom->m_pBaseGeom->GetOwner(true));
        (*args.output)[0].setInt(ref);
    }
    else
        (*args.output)[0] = 0;
}

void ZScriptSceneInterface_t::PushScene(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->PushScene((*args.input)[0].getConstStringValue());
}

void ZScriptSceneInterface_t::PopScene(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->PopScene();
}

void ZScriptSceneInterface_t::TestAndSetSceneBool(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    int value = static_cast<bool>(ReadSceneCom(name));
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(name, (*args.input)[1].value != 0, CCOM_TYPE_BOOL);
    (*args.output)[0] = value;
}

void ZScriptSceneInterface_t::AddSceneInt(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    int value = ReadSceneCom(name);
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(name, value + (*args.input)[1].value, CCOM_TYPE_INT32);
    (*args.output)[0] = value;
}

void ZScriptSceneInterface_t::GetSceneInt(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    int value = ReadSceneCom(name);
    (*args.output)[0].setInt(value);
}

void ZScriptSceneInterface_t::GetSceneString(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    const char* name = (*args.input)[0].getConstStringValue();
    result->setStringValue(ReadSceneCom(name));
    ReturnStringResult(args, result);
}

void ZScriptSceneInterface_t::GetSceneFloat(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    float value = ReadSceneCom(name);
    (*args.output)[0].setFloat(value);
}

void ZScriptSceneInterface_t::GetSceneBool(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    bool value = ReadSceneCom(name);
    int result = value != 0;
    (*args.output)[0].setInt(result);
}

void ZScriptSceneInterface_t::SetSceneInt(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(
        (*args.input)[0].getConstStringValue(), (*args.input)[1].value, CCOM_TYPE_INT32);
}

void ZScriptSceneInterface_t::SetSceneString(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(
        (*args.input)[0].getConstStringValue(), (*args.input)[1].getConstStringValue(), CCOM_TYPE_STRING);
}

void ZScriptSceneInterface_t::SetSceneFloat(OpaqueCallParameters_t& args)
{
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(
        (*args.input)[0].getConstStringValue(), (*args.input)[1].number, CCOM_TYPE_FLOAT);
}

void ZScriptSceneInterface_t::SetSceneBool(OpaqueCallParameters_t& args)
{
    bool value = (*args.input)[1].value != 0;
    g_pSysInterface->m_engine->GetSceneCom()->SetVal(
        (*args.input)[0].getConstStringValue(), value, CCOM_TYPE_BOOL);
}

void ZScriptSceneInterface_t::StopSound(OpaqueCallParameters_t& args)
{
    delete SceneObject(args, 0);
}

void ZScriptSceneInterface_t::PlaySoundAtObject(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[1].getConstStringValue();
    WriteInt((*args.output)[0], 0);
    if (!g_pSysInterface->m_sound)
        return;
    ZGEOM* geom = SceneObject(args, 2);
    if (!geom || !(*args.input)[0].value)
        return;

    float matrix[9], position[3];
    geom->m_pBaseGeom->GetMatPos(matrix, position);
    if (strcmp(name, ""))
    {
        unsigned int ref = static_cast<ZGROUP*>(geom->Parent())->AddSound3d(matrix, position,
            g_pSysInterface->m_sound->FindInSoundSet((*args.input)[0].value, name), 0, 0, 0);
        (*args.output)[0].setInt(ref);
    }
    else
    {
        unsigned int ref = static_cast<ZGROUP*>(geom->Parent())->AddSound3d(matrix, position,
            (*args.input)[0].value, 0, 0, 0);
        (*args.output)[0].setInt(ref);
    }
}

void ZScriptSceneInterface_t::CastRefToInt(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (*args.input)[0].value;
}

void ZScriptSceneInterface_t::CalcBestRoom(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
    {
        float matrix[9], position[3], size[3];
        geom->GetRootTM(matrix, position);
        geom->m_pBaseGeom->GetSize(size);
        unsigned int parent = g_pSysInterface->m_engine->GeomPtrToRef(geom->Parent());
        ZROOM* room = g_pSysInterface->m_engine->m_pRoot->CalcBestRoom(parent, matrix, position, size);
        if (room)
        {
            unsigned int ref = g_pSysInterface->m_engine->GeomPtrToRef(room);
            (*args.output)[0].setInt(ref);
            return;
        }
    }
    (*args.output)[0] = 0;
}

void ZScriptSceneInterface_t::Attach(OpaqueCallParameters_t& args)
{
    ZGEOM* parent = SceneObject(args, 0);
    ZGEOM* child = SceneObject(args, 1);
    if (child && parent && parent->IsDerivedFrom(ZGROUP::TypeID))
        static_cast<ZGROUP*>(parent)->AttachGeom(child, false, true);
}

void ZScriptSceneInterface_t::MakeDynamic(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->m_pBaseGeom->MakeDynamic(true);
}

void ZScriptSceneInterface_t::MakeStatic(OpaqueCallParameters_t& args)
{
    ZGEOM* geom = SceneObject(args, 0);
    if (geom)
        geom->m_pBaseGeom->MakeDynamic(false);
}

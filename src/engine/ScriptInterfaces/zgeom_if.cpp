#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\zgeom_if.cpp"

#include "engine/ScriptInterfaces/geometry_factory.h"
#include "engine/geomsbase/zprimitive.h"
#include "zgeom_if.h"
#include "engine/ScriptInterfaces/script_command.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include "engine/ScriptInterfaces/script_string_result.h"
#include "engine/geomsbase/zgeom_inline.h"
#include "engine/geomsbase/zlist.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zbasegeom.h"
#include "engine/zstdlib/zmath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/geomsbase/geomorigin.h"
#include "engine/geomsbase/zstdobj.h"

DEFINE_CALL_TABLE(ZGeomIf, 60)

ZGeomIf::ZGeomIf(ZGEOM* object)
    : geometry(object), unknown_10(0)
{
    incMapCount();
}

ZGeomIf::~ZGeomIf() {}

DEFINE_INSTANCE_COUNT(ZGeomIf)

DEFINE_GEOMETRY_SERIALIZATION(ZGeomIf, OpaqueType_t, ZGEOM, geometry)

DEFINE_SERIAL_PRODUCER(ZGeomIf)

void ZGeomIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(getTypeName());
}

DEFINE_GEOMETRY_PRODUCER(ZGeomIf, ZGEOM)
DEFINE_GEOMETRY_CONSUMER(ZGeomIf)
DEFINE_GEOMETRY_CLEAN(ZGeomIf)

DEFINE_INSTANCE_METHODS(ZGeomIf)

void ZGeomIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(Script_GetPosition, "GetPosition", "Float x, Float y, Float z", "");
    REGISTER_SCRIPT_CALL(Script_SetPosition, "SetPosition", "", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(Script_SetFacing, "SetFacing", "", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(Script_SetFacingPoint, "SetFacingPoint", "", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(Script_FaceObject, "FaceObject", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(Script_IsInsideList, "IsInsideList", "String szResult", "SceneRef object, SceneRef list");
    REGISTER_SCRIPT_CALL(BoxCheckInside, "CheckPointInsideBox", "Int result", "SceneRef box, SceneRef object");
    REGISTER_SCRIPT_CALL(BoxCheckInside2, "CheckPointInsideBox2",
        "Int result", "SceneRef box, Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(GetDistanceToObject, "GetDistanceToObject", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetDistanceToPos, "GetDistanceToPos", "Float a", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(GetAngleToObject, "GetAngleToObject", "Float a", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetAngleToPos, "GetAngleToPos", "Float result", "Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(Script_RotateRelativeYZ, "RotateX", "", "Float a");
    REGISTER_SCRIPT_CALL(Script_RotateRelativeXZ, "RotateY", "", "Float a");
    REGISTER_SCRIPT_CALL(Script_RotateRelativeXY, "RotateZ", "", "Float a");
    REGISTER_SCRIPT_CALL(Script_RotateRelativeAxis, "RotateAxis", "", "Float deg, Float x, Float y, Float z");
    REGISTER_SCRIPT_CALL(Script_GetObjectContextRef, "GetSceneRef", "SceneRef result", "");
    REGISTER_SCRIPT_CALL(MakeInactive, "MakeInactive", "", "");
    REGISTER_SCRIPT_CALL(MakeActive, "MakeActive", "", "");
    REGISTER_SCRIPT_CALL(EnableCameraMessages, "EnableCameraMessages", "", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(DisableCameraMessages, "DisableCameraMessages", "", "");  // Inferred script name.
    REGISTER_SCRIPT_CALL(Script_SendCommand, "SendCommand", "", "SceneRef target, String szMessage");
    REGISTER_SCRIPT_CALL(Script_SendCommand_i, "SendCommand_i",
        "", "SceneRef target, String szMessage, Int iData");
    REGISTER_SCRIPT_CALL(Script_SendCommand_i, "SendCommand_r",
        "", "SceneRef target, String szMessage, SceneRef ref1");
    REGISTER_SCRIPT_CALL(Script_SendCommand_ii, "SendCommand_ii",
        "", "SceneRef target, String szMessage, Int iData, Int iData2");
    REGISTER_SCRIPT_CALL(Script_SendCommand_ii, "SendCommand_rr",
        "", "SceneRef target, String szMessage, SceneRef ref1, SceneRef ref2");
    REGISTER_SCRIPT_CALL(Script_SendCommand_ii, "SendCommand_ri",
        "", "SceneRef target, String szMessage, SceneRef ref1, Int iData2");
    REGISTER_SCRIPT_CALL(Script_SendCommand_if, "SendCommand_rf",
        "", "SceneRef target, String szMessage, SceneRef ref1, Float fData");
    REGISTER_SCRIPT_CALL(Script_SendCommand_iff, "SendCommand_rff",
        "", "SceneRef target, String szMessage, SceneRef ref, Float fData1, Float fData2");
    REGISTER_SCRIPT_CALL(Script_SendCommand_f, "SendCommand_f",
        "", "SceneRef target, String szMessage, Float fData");
    REGISTER_SCRIPT_CALL(Script_SendCommand_fff, "SendCommand_fff",
        "", "SceneRef target, String szMessage, Float fData1, Float fData2, Float fData3");
    REGISTER_SCRIPT_CALL(Script_SendCommand_sz, "SendCommand_s",
        "", "SceneRef target, String szMessage, String szData");
    REGISTER_SCRIPT_CALL(Script_SendCommand_is, "SendCommand_is",
        "", "SceneRef target, String szMessage, Int iData1, String sData2");
    REGISTER_SCRIPT_CALL(Script_SendCommandRecursive_i, "SendCommandRecursive_i",
        "", "SceneRef target, String szMessage, Int iData");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand, "SendScriptCommand", "", "SceneRef target, String szMessage");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_i, "SendScriptCommand_i",
        "", "SceneRef target, String szMessage, Int iData");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_i, "SendScriptCommand_r",
        "", "SceneRef target, String szMessage, SceneRef ref1");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_sz, "SendScriptCommand_sz",
        "", "SceneRef target, String szMessage, String szData");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_ii, "SendScriptCommand_ii",
        "", "SceneRef target, String szMessage, Int iData1, Int iData2");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_ii, "SendScriptCommand_ri",
        "", "SceneRef target, String szMessage, SceneRef ref1, Int iData2");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_ii, "SendScriptCommand_rr",
        "", "SceneRef target, String szMessage, SceneRef ref1, SceneRef ref2");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_iii, "SendScriptCommand_iii",
        "", "SceneRef target, String szMessage, Int iData1, Int iData2, Int iData3");  // Inferred script name.
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_iiii, "SendScriptCommand_rrri",
        "", "SceneRef target, String szMessage, SceneRef ref1, SceneRef ref2, SceneRef ref3, Int iData4");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_iiiii, "SendScriptCommand_rrrii",
        "", "SceneRef target, String szMessage, SceneRef ref1, SceneRef ref2, SceneRef ref3, Int iData4, Int iData5");
    REGISTER_SCRIPT_CALL(Script_SendScriptCommand_ffff, "SendScriptCommand_ffff",
        "", "SceneRef target, String szMessage, Float x, Float y, Float z, Float w");
    REGISTER_SCRIPT_CALL(GetAngleBetweenObject, "GetAngleBetweenObject", "Float result", "SceneRef ref");
}

DEFINE_SCRIPT_DISPATCH(ZGeomIf)

static inline unsigned short RegisterScriptEvent(int line)
{
    return REH2_REGISTER_MESSAGE("ScriptEvent", line);
}

// This unregistered callback accepts a memory reference. The scene
// callback with the same name resolves a geometry reference instead.
inline void ZGeomIf::StopSound(OpaqueCallParameters_t& args)
{
    delete static_cast<ZGEOM*>(ResolveReference((*args.input)[0].value));
}

void ZGeomIf::Script_SendScriptCommand(OpaqueCallParameters_t& args)
{
    ScriptCommand<1> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = 0;
    geometry->SendCommand((*args.input)[0].value,
        RegisterScriptEvent(177), &event);
}

void ZGeomIf::Script_SendScriptCommand_i(OpaqueCallParameters_t& args)
{
    ScriptCommand<1> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = (*args.input)[2].value;
    geometry->SendCommand((*args.input)[0].value,
        RegisterScriptEvent(188), &event);
}

void ZGeomIf::Script_SendScriptCommand_sz(OpaqueCallParameters_t& args)
{
    OpaqueType_t* text = (*args.input)[2].object;
    OpaqueType_t* name = (*args.input)[1].object;
    geometry->SendCommand((*args.input)[0].value,
        REH2_REGISTER_MESSAGE(name->getConstStringValue(), 192),
        const_cast<char*>(text->getConstStringValue()));
}

void ZGeomIf::Script_SendScriptCommand_ii(OpaqueCallParameters_t& args)
{
    unsigned int target = (*args.input)[0].value;
    ScriptCommand<2> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = (*args.input)[2].value;
    event.values[1] = (*args.input)[3].value;
    geometry->SendCommand(target,
        RegisterScriptEvent(206), &event);
}

void ZGeomIf::Script_SendScriptCommand_iii(OpaqueCallParameters_t& args)
{
    unsigned int target = (*args.input)[0].value;
    ScriptCommand<3> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = (*args.input)[2].value;
    event.values[1] = (*args.input)[3].value;
    event.values[2] = (*args.input)[4].value;
    geometry->SendCommand(target,
        RegisterScriptEvent(221), &event);
}

void ZGeomIf::Script_SendScriptCommand_iiii(OpaqueCallParameters_t& args)
{
    unsigned int target = (*args.input)[0].value;
    ScriptCommand<4> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = (*args.input)[2].value;
    event.values[1] = (*args.input)[3].value;
    event.values[2] = (*args.input)[4].value;
    event.values[3] = (*args.input)[5].value;
    geometry->SendCommand(target,
        RegisterScriptEvent(237), &event);
}

void ZGeomIf::Script_SendScriptCommand_iiiii(OpaqueCallParameters_t& args)
{
    unsigned int target = (*args.input)[0].value;
    ScriptCommand<5> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = (*args.input)[2].value;
    event.values[1] = (*args.input)[3].value;
    event.values[2] = (*args.input)[4].value;
    event.values[3] = (*args.input)[5].value;
    // Both Windows and PS2 read slot 5 again for the fifth value.
    event.values[4] = (*args.input)[5].value;
    geometry->SendCommand(target,
        RegisterScriptEvent(254), &event);
}

void ZGeomIf::Script_SendScriptCommand_ffff(OpaqueCallParameters_t& args)
{
    unsigned int target = (*args.input)[0].value;
    ScriptCommand<4, float> event;
    event.name = (*args.input)[1].getConstStringValue();
    event.values[0] = (*args.input)[2].number;
    event.values[1] = (*args.input)[3].number;
    event.values[2] = (*args.input)[4].number;
    event.values[3] = (*args.input)[5].number;
    geometry->SendCommand(target,
        RegisterScriptEvent(270), &event);
}

void ZGeomIf::Script_GetPosition(OpaqueCallParameters_t& args)
{
    static float v[3];
    OriginInRoot(v, geometry);
    (*args.output)[0] = v[0];
    (*args.output)[1] = v[1];
    (*args.output)[2] = v[2];
}

void ZGeomIf::Script_SetPosition(OpaqueCallParameters_t& args)
{
    float matrix[9], position[3];
    geometry->GetRootTM(matrix, position);
    REH2_READ_INPUT_VECTOR(position, args, 0);
    geometry->SetRootTM(matrix, position);
}

void ZGeomIf::Script_IsInsideList(OpaqueCallParameters_t& args)
{
    OpaqueType_t* result = NewStringResult(args);
    // Publish the empty string first. A successful lookup writes through
    // the same object after releasing the factory reference.
    (*args.output)[0].copyOpaque(result);
    result->dispose();

    if (!ReadInt((*args.input)[0]) || !ReadInt((*args.input)[1]))
        return;

    ZBaseGeom* object = g_pSysInterface->m_engine->GeomRefToBasePtr((*args.input)[0].value);
    ZGEOM* candidate = g_pSysInterface->m_engine->GeomRefToPtr((*args.input)[1].value);
    if (candidate->m_classInfo->Type() != ZLIST::TypeID)
        return;
    ZLIST* list = static_cast<ZLIST*>(candidate);

    float position[3];
    OriginInRoot(position, object);
    if (!list->m_refs)
        return;

    float point[3];
    RefRun run;
    list->m_refs->RunInitNxtRef(&run);
    for (unsigned int ref = list->m_refs->RunNxtRef(&run); run.link;
         ref = list->m_refs->RunNxtRef(&run))
    {
        ZGEOM* geom = g_pSysInterface->m_engine->GeomRefToPtr(ref);
        vcpy(point, position);
        geom->GetLocalPoint(point);
        unsigned int type = geom->m_classInfo->Type();
        if (type == ZSTDOBJ::TypeID || type == ZBoxPrimitive::TypeID)
        {
            float size[3];
            geom->m_pBaseGeom->GetSize(size);
            if (geom->CheckPointInside(point, 0.0f))
            {
                result->setStringValue(objectName(geom));
                return;
            }
        }
    }
}

inline void ZGeomIf::ApplyRotation(float* matrix, const float* position, const float* rotation)
{
    mmtmul(matrix, rotation);
    geometry->SetRootTM(matrix, position);
}

inline void ZGeomIf::RotateRelative(OpaqueCallParameters_t& args, int row)
{
    float matrix[9], position[3], rotation[9];
    geometry->GetRootTM(matrix, position);
    const float* axis = matrix + 3 * row;
    mrotaxis((*args.input)[0].number, axis[0], axis[1], axis[2], rotation);
    ApplyRotation(matrix, position, rotation);
}

void ZGeomIf::Script_RotateRelativeXZ(OpaqueCallParameters_t& args)
{
    RotateRelative(args, 1);
}

void ZGeomIf::Script_RotateRelativeXY(OpaqueCallParameters_t& args)
{
    RotateRelative(args, 0);
}

void ZGeomIf::Script_RotateRelativeYZ(OpaqueCallParameters_t& args)
{
    RotateRelative(args, 2);
}

void ZGeomIf::Script_RotateRelativeAxis(OpaqueCallParameters_t& args)
{
    float matrix[9], position[3], rotation[9];
    geometry->GetRootTM(matrix, position);
    mrotaxis((*args.input)[0].number,
        (*args.input)[1].number, (*args.input)[2].number, (*args.input)[3].number, rotation);
    ApplyRotation(matrix, position, rotation);
}

inline void ZGeomIf::SetFacing(const float* direction, const float* position)
{
    float matrix[9];
    createmat(matrix, direction, 0);
    geometry->SetRootTM(matrix, position);
}

void ZGeomIf::Script_SetFacing(OpaqueCallParameters_t& args)
{
    float direction[3], position[3];
    OriginInRoot(position, geometry);
    REH2_READ_INPUT_VECTOR(direction, args, 0);
    SetFacing(direction, position);
}

void ZGeomIf::Script_SetFacingPoint(OpaqueCallParameters_t& args)
{
    float direction[3], point[3], position[3];
    REH2_READ_INPUT_VECTOR(point, args, 0);
    OriginInRoot(position, geometry);
    point[1] = position[1];
    vsub(direction, position, point);
    SetFacing(direction, position);
}

void ZGeomIf::Script_FaceObject(OpaqueCallParameters_t& args)
{
    float position[3], point[3], direction[3];
    vset(point, 0.0f, 0.0f, 0.0f);
    vset(direction, 0.0f, 0.0f, 0.0f);
    ZBaseGeom* target = g_pSysInterface->m_engine->GeomRefToBasePtr((*args.input)[0].value);
    if (target)
    {
        geometry->GetRootPoint(direction);
        vcpy(position, direction);
        target->GetRootPoint(point);
        vsub(direction, point);
        direction[1] = 0.0f;
        SetFacing(direction, position);
    }
}

void ZGeomIf::GetAngleBetweenObject(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    if (ref)
    {
        float matrix[9], position[3];
        geometry->GetRootTM(matrix, position);
        float sourceAngle = GetAngle(-matrix[8], -matrix[6]);
        ZBaseGeom* target = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        target->GetRootTM(matrix, position);
        static float angle;
        angle = (GetAngle(-matrix[8], -matrix[6]) - sourceAngle) * (180.0 / 3.14159265f);
        if (angle < 0.0f)
            angle += 360.0f;
        (*args.output)[0] = angle;
    }
    else
        (*args.output)[0] = 0.0f;
}

void ZGeomIf::GetAngleToObject(OpaqueCallParameters_t& args)
{
    float angle = 0.0f;
    unsigned int ref = (*args.input)[0].value;
    if (ref)
        angle = geometry->GetAngleToObject(ref);
    (*args.output)[0] = angle;
}

void ZGeomIf::GetAngleToPos(OpaqueCallParameters_t& args)
{
    float position[3];
    position[0] = (*args.input)[0];
    position[1] = (*args.input)[1];
    position[2] = (*args.input)[2];
    (*args.output)[0] = geometry->GetAngleToPos(position);
}

void ZGeomIf::Script_GetObjectContextRef(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)g_pSysInterface->m_engine->GeomPtrToRef(geometry);
}

void ZGeomIf::MakeInactive(OpaqueCallParameters_t&)
{
    geometry->MakeInactive();
}

void ZGeomIf::MakeActive(OpaqueCallParameters_t&)
{
    geometry->MakeActive();
}

static inline unsigned short RegisterCommand(OpaqueCallParameters_t& args, int line)
{
    return REH2_REGISTER_MESSAGE((*args.input)[1].getConstStringValue(), line);
}

void ZGeomIf::Script_SendCommand(OpaqueCallParameters_t& args)
{
    unsigned short command = RegisterCommand(args, 498);
    geometry->SendCommand((*args.input)[0].value, command, 0);
}

void ZGeomIf::Script_SendCommand_i(OpaqueCallParameters_t& args)
{
    unsigned short command = RegisterCommand(args, 504);
    geometry->SendCommand((*args.input)[0].value, command, reinterpret_cast<void*>((*args.input)[2].value));
}

void ZGeomIf::Script_SendCommand_ii(OpaqueCallParameters_t& args)
{
    int values[2];
    values[0] = (*args.input)[2].value;
    values[1] = (*args.input)[3].value;
    unsigned short command = RegisterCommand(args, 516);
    geometry->SendCommand((*args.input)[0].value, command, values);
}

// Provisional shape shared by the integer-plus-float overloads.
template<int N>
struct MixedCommand
{
    int value;
    float numbers[N];
};

void ZGeomIf::Script_SendCommand_if(OpaqueCallParameters_t& args)
{
    MixedCommand<1> data;
    data.value = (*args.input)[2].value;
    data.numbers[0] = (*args.input)[3].number;
    unsigned short command = RegisterCommand(args, 529);
    geometry->SendCommand((*args.input)[0].value, command, &data);
}

void ZGeomIf::Script_SendCommand_iff(OpaqueCallParameters_t& args)
{
    MixedCommand<2> data;
    data.value = (*args.input)[2].value;
    data.numbers[0] = (*args.input)[3].number;
    data.numbers[1] = (*args.input)[4].number;
    unsigned short command = RegisterCommand(args, 544);
    geometry->SendCommand((*args.input)[0].value, command, &data);
}

void ZGeomIf::Script_SendCommand_is(OpaqueCallParameters_t& args)
{
    struct
    {
        int value;
        const char* text;
    } data;
    data.value = (*args.input)[2].value;
    data.text = (*args.input)[3].getConstStringValue();
    unsigned short command = RegisterCommand(args, 558);
    geometry->SendCommand((*args.input)[0].value, command, &data);
}

void ZGeomIf::Script_SendCommandRecursive_i(OpaqueCallParameters_t& args)
{
    unsigned short command = RegisterCommand(args, 563);
    geometry->SendCommandRecursive((*args.input)[0].value, command, reinterpret_cast<void*>((*args.input)[2].value));
}

void ZGeomIf::Script_SendCommand_f(OpaqueCallParameters_t& args)
{
    unsigned short command = RegisterCommand(args, 569);
    float value = (*args.input)[2].number;
    geometry->SendCommand((*args.input)[0].value, command, &value);
}

void ZGeomIf::Script_SendCommand_fff(OpaqueCallParameters_t& args)
{
    float values[3];
    values[0] = (*args.input)[2].number;
    values[1] = (*args.input)[3].number;
    values[2] = (*args.input)[4].number;
    unsigned short command = RegisterCommand(args, 584);
    geometry->SendCommand((*args.input)[0].value, command, values);
}

void ZGeomIf::Script_SendCommand_sz(OpaqueCallParameters_t& args)
{
    unsigned short command = RegisterCommand(args, 590);
    geometry->SendCommand((*args.input)[0].value, command, const_cast<char*>((*args.input)[2].getConstStringValue()));
}

void ZGeomIf::GetDistanceToObject(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0.0f;
    if ((*args.input)[0].value != -1)
    {
        float distance = 0.0f;
        unsigned int ref = (*args.input)[0].value;
        ZBaseGeom* target = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
        if (target)
        {
            float point[3];
            OriginInLocal(point, target, geometry);
            distance = sqrt(point[0] * point[0] + point[1] * point[1] + point[2] * point[2]);
        }
        (*args.output)[0] = distance;
    }
}

void ZGeomIf::GetDistanceToPos(OpaqueCallParameters_t& args)
{
    float point[3];
    REH2_READ_INPUT_VECTOR(point, args, 0);
    geometry->GetLocalPoint(point);
    (*args.output)[0] = vlen(point);
}

void ZGeomIf::EnableCameraMessages(OpaqueCallParameters_t&)
{
    geometry->CameraMessages(true);
}

void ZGeomIf::DisableCameraMessages(OpaqueCallParameters_t&)
{
    geometry->CameraMessages(false);
}

static inline void WriteInsideBoxResult(OpaqueCallParameters_t& args, ZBaseGeom* box, float* point)
{
    box->GetLocalPoint(point);
    ZGEOM* geom = box->m_pExtraGeom;
    (*args.output)[0] = geom->CheckPointInside(point, -10.0f);
}

void ZGeomIf::BoxCheckInside(OpaqueCallParameters_t& args)
{
    int ref = (*args.input)[0];
    ZBaseGeom* box = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    int otherRef = (*args.input)[1];
    ZBaseGeom* other = g_pSysInterface->m_engine->GeomRefToBasePtr(otherRef);
    (*args.output)[0] = 0;
    if (box && other)
    {
        box->IsDerivedFrom(ZBoxPrimitive::TypeID);
        float point[3];
        other->GetCen(point);
        other->GetRootPoint(point);
        WriteInsideBoxResult(args, box, point);
    }
}

void ZGeomIf::BoxCheckInside2(OpaqueCallParameters_t& args)
{
    int ref = ReadInt((*args.input)[0]);
    ZBaseGeom* box = g_pSysInterface->m_engine->GeomRefToBasePtr(ref);
    float point[3];
    vset(point, (*args.input)[1], (*args.input)[2], ReadFloat((*args.input)[3]));
    (*args.output)[0] = 0;
    if (box)
    {
        box->IsDerivedFrom(ZBoxPrimitive::TypeID);
        WriteInsideBoxResult(args, box, point);
    }
}

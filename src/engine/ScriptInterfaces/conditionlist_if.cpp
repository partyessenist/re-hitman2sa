#include "engine/ScriptInterfaces/geometry_factory.h"
#include "conditionlist_if.h"
#include "engine/geomsextend/zconditionlist.h"
#include "engine/zstdlib/reftab.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/ScriptInterfaces/script_stack.h"

DEFINE_CALL_TABLE(ZConditionListIf, 50)

ZConditionListIf::ZConditionListIf(ZConditionList* object)
    : conditions(object)
{
    incMapCount();
}

ZConditionListIf::~ZConditionListIf() {}

DEFINE_INSTANCE_COUNT(ZConditionListIf)

DEFINE_GEOMETRY_SERIALIZATION(ZConditionListIf, OpaqueType_t, ZConditionList, conditions)

void ZConditionListIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    buffer.addUniqueName(getTypeName());
}

DEFINE_GEOMETRY_FACTORY(ZConditionListIf, ZConditionList)

DEFINE_INSTANCE_METHODS(ZConditionListIf)

void ZConditionListIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(ListCalcBestMove, "ListCalcBestMove",
        "SceneRef result1, Int iType", "SceneRef first, SceneRef second");
    REGISTER_SCRIPT_CALL(EnableCornerScan, "EnableCornerScan", "", "Int a");
    REGISTER_SCRIPT_CALL(GetSeqLocation, "GetSeqLocation", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetSeqLocationRev, "GetSeqLocationRev", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetRndLocation, "GetRndLocation", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetTrailOnLocation, "GetTrailOnLocation", "SceneRef result", "SceneRef ref");
    REGISTER_SCRIPT_CALL(GetMaxDistLocation, "GetMaxDistLocation", "SceneRef result1, Int iType", "SceneRef ref");
    REGISTER_SCRIPT_CALL(FreeSafePoint, "FreeSafePoint", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(BlockSafePoint, "BlockSafePoint", "", "Int index, SceneRef owner");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetBestSafePoint, "GetBestSafePoint",
        "SceneRef result", "SceneRef owner, SceneRef target");
    REGISTER_SCRIPT_CALL(GetBestHelpPoint, "GetBestHelpPoint",
        "SceneRef result", "SceneRef owner, SceneRef target");
    REGISTER_SCRIPT_CALL(GetNamedLocation, "GetNamedLocation", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(GetBestNamedLocation, "GetBestNamedLocation", "SceneRef result", "String a");
    REGISTER_SCRIPT_CALL(GetNearestAttackCorner, "GetNearestAttackCorner",
        "SceneRef result", "SceneRef first, SceneRef second");
    REGISTER_SCRIPT_CALL(GetAttackCorner, "GetAttackCorner",
        "SceneRef result", "SceneRef first, SceneRef second, Float x, Float y, Float z");  // Inferred script name.
    REGISTER_SCRIPT_CALL(GetCount, "GetCount", "Int a", "");
    REGISTER_SCRIPT_CALL(GetRefNr, "GetRefNr", "SceneRef result", "Int iNr");
    REGISTER_SCRIPT_CALL(SendScriptCommandList, "SendScriptCommandList", "", "String szMessage");
}

DEFINE_SCRIPT_DISPATCH(ZConditionListIf)

void ZConditionListIf::ListCalcBestMove(OpaqueCallParameters_t& args)
{
    int* result = conditions->ListCalcBestMove((*args.input)[0].value, (*args.input)[1].value);
    (*args.output)[0] = result[0];
    (*args.output)[1] = result[1];
}

void ZConditionListIf::EnableCornerScan(OpaqueCallParameters_t& args)
{
    conditions->EnableCornerScan((*args.input)[0].value != 0);
}

void ZConditionListIf::GetSeqLocation(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetSeqLocation((*args.input)[0].value);
}

void ZConditionListIf::GetSeqLocationRev(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetSeqLocationRev((*args.input)[0].value);
}

void ZConditionListIf::GetRndLocation(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetRndLocation((*args.input)[0].value);
}

void ZConditionListIf::GetTrailOnLocation(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetTrailOnLocation((*args.input)[0].value);
}

void ZConditionListIf::GetMaxDistLocation(OpaqueCallParameters_t& args)
{
    int* result = conditions->GetMaxDistLocation((*args.input)[0].value, false);
    (*args.output)[0] = result[0];
    (*args.output)[1] = result[1];
}

void ZConditionListIf::FreeSafePoint(OpaqueCallParameters_t& args)
{
    conditions->FreeSafePoint((*args.input)[0].value);
}

void ZConditionListIf::BlockSafePoint(OpaqueCallParameters_t& args)
{
    conditions->BlockSafePoint((*args.input)[0].value, (*args.input)[1].value);
}

void ZConditionListIf::GetBestSafePoint(OpaqueCallParameters_t& args)
{
    // Both platforms check these two inputs before fetching them again.
    (void)(*args.input)[0];
    (void)(*args.input)[1];
    (*args.output)[0] = (int)conditions->GetBestSafePoint((*args.input)[0].value, (*args.input)[1].value);
}

void ZConditionListIf::GetBestHelpPoint(OpaqueCallParameters_t& args)
{
    // Both platforms check these two inputs before fetching them again.
    (void)(*args.input)[0];
    (void)(*args.input)[1];
    (*args.output)[0] = (int)conditions->GetBestHelpPoint((*args.input)[0].value, (*args.input)[1].value);
}

void ZConditionListIf::GetNamedLocation(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetNamedLocation((*args.input)[0].getConstStringValue());
}

void ZConditionListIf::GetBestNamedLocation(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetBestNamedLocation((*args.input)[0].getConstStringValue());
}

void ZConditionListIf::GetNearestAttackCorner(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->GetNearestAttackCorner((*args.input)[0].value, (*args.input)[1].value);
}

void ZConditionListIf::GetAttackCorner(OpaqueCallParameters_t& args)
{
    float pos[3];
    REH2_READ_INPUT_VECTOR(pos, args, 2);
    (*args.output)[0] = (int)conditions->GetAttackCorner((*args.input)[0].value, (*args.input)[1].value, pos);
}

void ZConditionListIf::GetCount(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = conditions->m_refs->Count();
}

void ZConditionListIf::GetRefNr(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)conditions->m_refs->GetRefNr((*args.input)[0].value);
}

void ZConditionListIf::SendScriptCommandList(OpaqueCallParameters_t&)
{
    ModuleDebugBreak();
}

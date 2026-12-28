#define REH2_SOURCE_FILE "Z:\\code\\engine\\ScriptInterfaces\\tracklink_if.cpp"

#include "engine/ScriptInterfaces/geometry_factory.h"
#include "tracklink_if.h"
#include "engine/geomsextend/ziklnkobj.h"
#include "engine/ScriptInterfaces/animation_calls.h"
#include "engine/zstdlib/ccom.h"
#include "engine/zstdlib/zstring.h"
#include "engine/audio/audio.h"
#include "engine/geomsbase/zroom.h"
#include "engine/zstdlib/extpolymath.h"
#include "engine/zstdlib/zmath_inline.h"
#include "engine/ScriptInterfaces/script_stack.h"
#include <string.h>

DEFINE_CALL_TABLE(ZLinkIf, 50)

ZLinkIf::ZLinkIf(ZIKLNKOBJ* object)
    : ZGeomIf((ZGEOM*)object), link(object)
{
    incMapCount();
}

ZLinkIf::~ZLinkIf() {}

DEFINE_GEOMETRY_SERIALIZATION(ZLinkIf, ZGeomIf, ZIKLNKOBJ, link)

void ZLinkIf::collectOpaqueInfo(OpaqueObjectSerialBuffer_t& buffer)
{
    ZGeomIf::collectOpaqueInfo(buffer);
}

DEFINE_GEOMETRY_FACTORY(ZLinkIf, ZIKLNKOBJ)

DEFINE_INSTANCE_COUNT(ZLinkIf)

DEFINE_INSTANCE_METHODS(ZLinkIf)

void ZLinkIf::addMethodDefinitions(OpaqueMethodList_t& methods)
{
    REGISTER_SCRIPT_CALL(LockFacing, "LockFacing", "", "SceneRef ref");
    REGISTER_SCRIPT_CALL(StopAllAnimsSound, "StopAllAnims", "", "");
    REGISTER_SCRIPT_CALL(PlaySpeech, "PlaySpeech", "SoundRef result", "Int rSoundObj, Int lEvent, Int lPitch");
    REGISTER_SCRIPT_CALL(SetFootWear, "SetFootWear", "Int lIdx", "String a");
    REGISTER_SCRIPT_CALL(StopAllAnimsSound, "StopAllAnimsSound", "", "");
    REGISTER_SCRIPT_CALL(getAnimHandle, "getAnimHandle", "AnimHandle result", "String name");
    REGISTER_SCRIPT_CALL(PlayAnim, "PlayAnim", "Int animId", "AnimHandle animation");
    REGISTER_SCRIPT_CALL(PlayAnimSegment, "PlayAnimSegment",
        "Int animId", "AnimHandle animation, Int mode, Float from, Float to, Float speed");
    REGISTER_SCRIPT_CALL(CanPlayAnim, "CanPlayAnim", "Int bResult", "AnimHandle animation");
    REGISTER_SCRIPT_CALL(PlayAnimLoop, "PlayAnimLoop", "Int animId", "AnimHandle animation");
    REGISTER_SCRIPT_CALL(CanPlayAnimExt, "CanPlayAnimExt",
        "Int result", "AnimHandle animation, Float high, Float low");  // Inferred script name.
    REGISTER_SCRIPT_CALL(CanPlayAnimSegmentExt, "CanPlayAnimSegmentExt",
        "Int result", "AnimHandle animation, Float start, Float end, Float high, Float low");  // Inferred script name.

    methods.registerCalls = false;
    ZGeomIf::addMethodDefinitions(methods);
}

DEFINE_DERIVED_DISPATCH(ZLinkIf, ZGeomIf)

void ZLinkIf::getAnimHandle(OpaqueCallParameters_t& args)
{
    AnimHeader* header = getAnimHeader((*args.input)[0].getConstStringValue());
    if (header)
        (*args.output)[0] = PackedAnimOffset(header);
    else
        (*args.output)[0] = -1;
}

void ZLinkIf::LockFacing(OpaqueCallParameters_t& args)
{
    if ((*args.input)[0].value &&
        g_pSysInterface->m_engine->GeomRefToBasePtr((*args.input)[0].value))
        link->SetFacingTarget((*args.input)[0].value, 0.0f, 0);
    else
        link->RemoveFacingTarget(0.0f, 0);
}

// The virtual Parent call survives on the negative handle paths.
// Windows discards its result.
void ZLinkIf::PlayAnim(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle < 0)
    {
        link->Parent();
        (*args.output)[0] = 0;
        return;
    }
    (*args.output)[0] = PlayAnimSegment(PackedAnim(handle), 0, 0.0f, -1.0f, 0.0f, 1.0f);
}

void ZLinkIf::CanPlayAnim(OpaqueCallParameters_t& args)
{
    if ((*args.input)[0].value < 0)
    {
        link->Parent();
        (*args.output)[0] = 0;
        return;
    }
    AnimHeader* anim = PackedAnim((*args.input)[0].value);
    (*args.output)[0] = CanPlayAnimSegment(anim, (float)anim->AnimStart, (float)anim->AnimEnd);
}

void ZLinkIf::CanPlayAnimExt(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle < 0)
    {
        link->Parent();
        (*args.output)[0] = 0;
        return;
    }
    AnimHeader* anim = PackedAnim(handle);
    (*args.output)[0] = CanPlayAnimSegment(anim, (float)anim->AnimStart, (float)anim->AnimEnd,
        (float)(*args.input)[1], (float)(*args.input)[2]);
}

void ZLinkIf::PlayAnimLoop(OpaqueCallParameters_t& args)
{
    int handle = (*args.input)[0].value;
    if (handle < 0)
    {
        link->Parent();
        (*args.output)[0] = 0;
        return;
    }
    (*args.output)[0] = PlayAnimSegment(PackedAnim(handle), 1, 0.0f, -1.0f, 0.0f, 1.0f);
}

void ZLinkIf::PlaySound(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = 0;
}

void ZLinkIf::PlaySpeech(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = (int)link->PlaySoundSpeech((*args.input)[0].value,
        (*args.input)[1].value, (*args.input)[2].value);
}

void ZLinkIf::PlayAnimSegment(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = PlayAnimSegment(PackedAnim((*args.input)[0].value),
        (*args.input)[1].value, (*args.input)[2].number, (*args.input)[3].number,
        (*args.input)[4].number, 1.0f);
}

void ZLinkIf::CanPlayAnimSegmentExt(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = CanPlayAnimSegment(PackedAnim((*args.input)[0].value),
        (float)(*args.input)[1], (float)(*args.input)[2],
        (float)(*args.input)[3], (float)(*args.input)[4]);
}

void ZLinkIf::CanPlayAnimSegment(OpaqueCallParameters_t& args)
{
    (*args.output)[0] = CanPlayAnimSegment(PackedAnim((*args.input)[0].value),
        (*args.input)[1].number, (*args.input)[2].number);
}

void ZLinkIf::StopAllAnims(OpaqueCallParameters_t&)
{
    link->StopAllAnims();
}

void ZLinkIf::StopAllAnimsSound(OpaqueCallParameters_t&)
{
    link->StopAllAnimsSound();
}

void ZLinkIf::CheckGroundPath(OpaqueCallParameters_t& args)
{
    COLI coli;
    coli.ColiRef = 0;
    float matrix[9], pos[3], direction[3];
    link->GetRootTM(matrix, pos);
    pos[1] += 25.0f;
    vcpy(coli.lp, pos);
    REH2_READ_INPUT_VECTOR(direction, args, 0);
    vmtmul(direction, matrix);
    vcpy(coli.ln, direction);
    bool hit = g_pSysInterface->m_engine->m_pRoot->ChkLineColi(&coli,
        GT_StdObjs, GeomCollision::Background, -1, true, false);
    (*args.output)[0] = (int)hit;
}

void ZLinkIf::SetFootWear(OpaqueCallParameters_t& args)
{
    const char* name = (*args.input)[0].getConstStringValue();
    (*args.output)[0] = 0;
    if (g_pSysInterface->m_sound)
    {
        if (!strcmp(name, "None"))
        {
            link->SetShoeMaterial(0);
            return;
        }
        int material = g_pSysInterface->m_sound->FindMaterial(name);
        if (material)
            link->SetShoeMaterial(material);
        (*args.output)[0] = material;
    }
}

int ZLinkIf::PlayAnimSegment(AnimHeader* header, unsigned int flags, float start,
                             float end, float blend, float speed)
{
    if (header)
    {
        int mode = ScriptAnimMode(flags);
        ZBoneAnim* anim = link->ActivateAnimSegment(header, mode, start, end, speed);
        if (anim)
            return anim->m_animID;
        // Earlier Windows prints the total name on activation failure
        // (tracklink_if.cpp line 175). Retail and SLUS keep the conversions
        // here and below, skipping the first one for facial animations.
        if (!(header->Control & AnimHeader::Facial))
            (char*)link->CalcTotalName(true);
    }
    else
        (char*)link->CalcTotalName(true);

    CCom message;
    message.SetVal("lAnimID", 0);
    link->SendCommand(REH2_REGISTER_MESSAGE("LNKANIMEND", 359), &message, 0);
    return 0;
}

int ZLinkIf::CanPlayAnimSegment(AnimHeader* header, float start, float end, float high, float low)
{
    if (!header)
        return 0;
    float matrix[9], position[3];
    link->GetRootTM(matrix, position);
    return link->CanPlayAnimSegment(header, start, end, matrix, position, high, low);
}

int ZLinkIf::CanPlayAnimSegment(AnimHeader* header, float start, float end)
{
    if (!header)
        return 0;
    float matrix[9], position[3];
    link->GetRootTM(matrix, position);
    return link->CanPlayAnimSegment(header, start, end, matrix, position, 50.0f, -130.0f) ? 1 : 0;
}

AnimHeader* ZLinkIf::getAnimHeader(const char* name)
{
    AnimHeader* header = FindAnimHeader(link, name);
    if (!header)
    {
        ZIKLNKOBJ* object = link;
        if (object->m_animFile)
            object->m_animFile->GetAnimFileName();
    }
    return header;
}

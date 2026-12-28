#ifndef RENDER_D3D_GEOMETRY_STATE_H
#define RENDER_D3D_GEOMETRY_STATE_H

class ZSaveGame;
class ZLoadGame;
class CRagdoll2;
class CConsoleCommandVar;

#pragma pack(push, 1)
class ZRagdollContainer
{
public:
    ZRagdollContainer(int value);
    // Win32 vftable 0x100432dc, PS2 _ZTV17ZRagdollContainer.
    virtual void SetCheatValue(int parameter, float value);
    virtual float GetGravityValue();
    // Inline names inferred from the player actions and SetCheatValue selectors.
    float GetNailgunValue() const { return m_nailgun; }
    float GetForceMultiplier() const { return m_forceMultiplier; }
    float GetTimeScale() const { return m_timeScale; }
    ~ZRagdollContainer();
    bool Save(ZSaveGame* serializer);
    bool Load(ZLoadGame* serializer);
    void Load2();
    CRagdoll2* GetRagdoll(bool special);
    void DeactivateRagdoll(CRagdoll2* ragdoll);
    int PtrToNum(CRagdoll2* ragdoll);
    CRagdoll2* NumToPtr(int number);
    void RegisterResources();
    void ReleaseResources();

private:
    float m_timeScale;
    float m_forceMultiplier;
    float m_nailgun;
    CConsoleCommandVar* m_flymoCommand;
    CConsoleCommandVar* m_forceMultCommand;
    CConsoleCommandVar* m_nailgunCommand;
    int m_count;
    CRagdoll2* m_pool;
    CRagdoll2* m_special;
    int* m_inUse;
};
#pragma pack(pop)

#endif

#ifndef REH2_GAMEENTITY_H
#define REH2_GAMEENTITY_H

class ZSaveGame;
class ZLoadGame;
class ZSTDOBJ;

// ZLNKOBJ stores a pointer at +0x54. Only the leading eight bytes
// and two stream slots are established by the current callers.
class GameEntity
{
public:
    GameEntity();
    virtual void Save(ZSaveGame* game);
    virtual void Load(ZLoadGame* game);

    float m_amount;
};

extern __declspec(dllexport) float (__fastcall* DecreaseBloodAmount)(ZSTDOBJ*, float);

#endif

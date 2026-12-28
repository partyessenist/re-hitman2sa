#include "hitman2/characters/gameentity.h"
#include "engine/geomsextend/zlnkobj.h"
#include "engine/enginedata/savegame.h"
#include "engine/enginedata/loadgame.h"

float __fastcall DoDecreaseBloodAmount(ZSTDOBJ* object, float amount)
{
    if (!object)
        return 1.0f;
    GameEntity* entity = static_cast<ZLNKOBJ*>(object)->GetGameEntity();
    if (!entity)
        return 1.0f;
    float previous = entity->m_amount;
    entity->m_amount -= (1.5f * amount) * 0.01f;
    if (entity->m_amount < 0.0f)
        entity->m_amount = 0.0f;
    return previous;
}

GameEntity::GameEntity()
{
    m_amount = 10.0f;
    DecreaseBloodAmount = DoDecreaseBloodAmount;
}

void GameEntity::Save(ZSaveGame* game)
{
    *game << m_amount;
}

void GameEntity::Load(ZLoadGame* game)
{
    *game >> m_amount;
}

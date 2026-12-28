#include "fuzzystate.h"
#include "zhitman2.h"
#include "engine/enginedata/loadgame.h"
#include "engine/enginedata/savegame.h"
#include "engine/system/sysinterface.h"
#include "engine/zstdlib/consolecommand.h"

FuzzyState::FuzzyState()
{
    values[Sneaking] = 0.0f;
    pickingLock = 0.0f;
    values[DraggingBody] = 0.0f;
    values[ChangingClothes] = 0.0f;
    unknown_0018 = 0.0f;
    trespassLevel = trespassLimit = trespassRate = 0.0f;
    values[Trespassing] = level = extra = 0.0f;
    values[Walking] = 0.0f;
    values[Running] = 0.0f;
    plot = 0.0f;
    graph = false;

    plotCommand = new CConsoleCommandVar("fuzzyplot", "display fuzzy values for hitman", &plot);
    g_pSysInterface->RegisterCommand(plotCommand);
    graphCommand = new CConsoleCommandBool("fuzzygraph", "display fuzzy values for hitman as graphics", &graph);
    g_pSysInterface->RegisterCommand(graphCommand);
}

FuzzyState::~FuzzyState()
{
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(plotCommand);
    delete plotCommand;
    if (g_pSysInterface)
        g_pSysInterface->UnregisterCommand(graphCommand);
    delete graphCommand;
}

// Re-evaluation of the nested bounds preserves the original x87 comparisons.
#define Minimum(a, b) ((a) < (b) ? (a) : (b))
#define Maximum(a, b) ((a) > (b) ? (a) : (b))

static inline void UpdateChannel(float& value, int active, float dt, float rise, float fall)
{
    if (active)
        value = Minimum(1.0f, value + dt * rise);
    else
        value = Maximum(0.0f, value - dt * fall);
}

void FuzzyState::Update(ZHITMAN2* player)
{
    float dt = g_pSysInterface->m_frameDelta;
    UpdateChannel(values[Walking], player->IsWalking(), dt, 0.5f, 0.5f);
    UpdateChannel(values[Running], player->IsRunning(), dt, 0.3f, 0.3f);
    UpdateChannel(values[Sneaking], player->IsSneaking(), dt, 0.5f, 0.3f);
    UpdateChannel(values[ChangingClothes], player->IsChangingClothes(), dt, 0.5f, 0.3f);
    UpdateChannel(values[DraggingBody], player->IsDraggingBody(), dt, 0.5f, 0.3f);
    UpdateChannel(pickingLock, player->IsPickingLock(), dt, 0.5f, 0.3f);

    if (trespassLevel > level)
        level = Minimum(Minimum(1.0f, trespassLevel), level + dt * 0.5f);
    else
        level = Maximum(trespassLevel, level - dt * 0.1f);

    if (trespassLimit > values[Trespassing])
        extra = Minimum(1.0f, extra + dt * trespassRate);
    else
        extra = Maximum(0.0f, extra - dt * 0.005f);

    values[Trespassing] = Minimum(1.0f, Maximum(0.0f, level + extra));
}

#undef Minimum
#undef Maximum

void FuzzyState::AdjustTrespassLevel(float amount, float limit, float rate)
{
    trespassLevel += amount;
    trespassLimit += limit;
    trespassRate += rate;
}

bool FuzzyState::Save(ZSaveGame* game)
{
    *game << values[Walking];
    *game << values[Running];
    *game << values[Sneaking];
    *game << values[Trespassing];
    *game << values[ChangingClothes];
    *game << values[DraggingBody];
    *game << unknown_0018;
    *game << pickingLock;
    *game << trespassLevel;
    *game << trespassLimit;
    *game << trespassRate;
    *game << level;
    *game << extra;
    return true;
}

bool FuzzyState::Load(ZLoadGame* game)
{
    *game >> values[Walking];
    *game >> values[Running];
    *game >> values[Sneaking];
    *game >> values[Trespassing];
    *game >> values[ChangingClothes];
    *game >> values[DraggingBody];
    *game >> unknown_0018;
    *game >> pickingLock;
    *game >> trespassLevel;
    *game >> trespassLimit;
    *game >> trespassRate;
    *game >> level;
    *game >> extra;
    return true;
}

#ifndef REH2_HM2_DAMAGE_H
#define REH2_HM2_DAMAGE_H

// PS2 damage.h supplies the constructor signatures. Packed Windows offsets
// and provisional field types follow the MSG_DAMAGE call sites.
#pragma pack(push, 1)
struct ZHM2Damage
{
    // Selector names inferred from the senders and the damage switch.
    enum DamageType
    {
        Unspecified = 0, Projectile, Punch, Sedation, Strangulation,
        Blade, CutThroat, Explosion, ChargeClub, ChargeHit
    };

    ZHM2Damage()
    {
        amount = 0.0f;
        type = Unspecified;
        bodyPart = 0;
        source = 0;
        unknown_002d = 0;
        scale = 1.0f;
        big = false;
        ClearVectors();
    }

    ZHM2Damage(int type, unsigned int source)
    {
        this->type = type;
        this->source = source;
        amount = 0.0f;
        big = false;
        scale = 1.0f;
        unknown_002d = 0;
        bodyPart = 0;
        ClearVectors();
    }

private:
    void ClearVectors()
    {
        position[0] = 0.0f;
        position[1] = 0.0f;
        position[2] = 0.0f;
        direction[0] = 0.0f;
        direction[1] = 0.0f;
        direction[2] = 0.0f;
    }

public:
    int type;
    float amount;
    float position[3];
    float direction[3];
    bool big;
    float scale;
    unsigned int bodyPart;    // Zero lets ZHITMAN2 determine the part from the collision.
    unsigned int source;
    unsigned int unknown_002d;
};

struct ZHM2HitEvent
{
    float position[3];
    float direction[3];
    int damage;
    unsigned int source;
    const char* animation;
    int ammoType;
    int bone;
    int type;
    int big;
};
#pragma pack(pop)

#endif

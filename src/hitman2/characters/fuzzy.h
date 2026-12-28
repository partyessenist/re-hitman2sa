#ifndef REH2_FUZZY_H
#define REH2_FUZZY_H

// SLUS names both constructors. The operator spellings are provisional.
class Fuzzy
{
public:
    Fuzzy(const Fuzzy& other) : value(other.value) {}

    Fuzzy(float v)
    {
        if (v > 1.0f)
            v = 1.0f;
        else if (v < 0.0f)
            v = 0.0f;
        value = v;
    }

    // Raw channel inputs enter the comparison before clamping. The resulting
    // operator bodies fold with their by-value Fuzzy counterparts on Windows.
    Fuzzy operator&(float other) const { return other < value ? other : value; }
    Fuzzy operator&(Fuzzy other) const
    {
        return other.value < value ? other.value : value;
    }

    Fuzzy operator|(float other) const { return other > value ? other : value; }
    Fuzzy operator|(Fuzzy other) const
    {
        return other.value > value ? other.value : value;
    }

    Fuzzy operator!() const
    {
        return Fuzzy(1.0f - value);
    }

    bool operator>(float v) const { return value > v; }
    bool operator>(double v) const { return value > v; }
    bool operator<(double v) const { return value < v; }
    bool operator==(float v) const { return value == v; }
    bool operator!=(float v) const { return value != v; }
    operator float() const { return value; }

    float value;
};

#endif

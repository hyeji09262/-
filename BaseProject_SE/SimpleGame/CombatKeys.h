#pragma once

namespace CombatKeys
{
constexpr char Attack = 'j';
constexpr char Burst = 'k';
constexpr char Starfall = 'l';
constexpr char HealthPotion = 'u';
constexpr char ManaPotion = 'i';
constexpr char Transform = 't';
constexpr char Retry = 'e';
constexpr char ReturnToTown = 'm';
} // namespace CombatKeys

namespace PlayerForm
{
constexpr float TransformEffectDuration = .9f;

inline bool& Transformed()
{
    static bool transformed = true;
    return transformed;
}

inline float& TransformEffectRemaining()
{
    static float remaining = 0.f;
    return remaining;
}

inline void Toggle()
{
    Transformed() = !Transformed();
    TransformEffectRemaining() = TransformEffectDuration;
}

inline void UpdateEffect(float dt)
{
    float& remaining = TransformEffectRemaining();
    remaining = remaining > dt ? remaining - dt : 0.f;
}
} // namespace PlayerForm

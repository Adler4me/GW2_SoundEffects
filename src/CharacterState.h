#pragma once

#include <cstdint>

struct CharacterState
{
    bool IsAlive = false;
    bool IsDowned = false;
    bool IsInCombat = false;
    bool IsSwimming = false;
    bool IsUnderwater = false;
    bool IsGliding = false;
    bool IsFlying = false;
    
    void Update();
};

struct PreviousState
{
    bool Alive = false;
    bool Downed = false;
    bool Combat = false;
    bool Swimming = false;
    bool Underwater = false;
    bool Gliding = false;
    bool Flying = false;
};
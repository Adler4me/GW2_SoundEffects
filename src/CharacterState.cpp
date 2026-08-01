#include "CharacterState.h"
#include "Globals.h"

void CharacterState::Update()
{
    if (!RTAPIData)
        return;

    auto state = static_cast<uint32_t>(RTAPIData->CharacterState);

    IsAlive = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsAlive);

    IsDowned = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsDowned);

    IsInCombat = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsInCombat);

	IsSwimming = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsSwimming);

	IsUnderwater = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsUnderwater);

	IsGliding = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsGliding);

	IsFlying = state & static_cast<uint32_t>(RTAPI::ECharacterState::IsFlying);
}